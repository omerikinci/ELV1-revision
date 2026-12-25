/*
 * app.c - ELV1-koruma-v4 (TLV1811DBVR) test karti firmware (STM32G030F6P6)
 *
 * Donanim baglantilari:
 *   PA4        -> RELAY_CTRL   (HIGH: role cekili/kapali, LOW: acik)
 *   PA5        -> TPSI_EN      (HIGH: TPSI3052 iletimde, LOW: kesimde)
 *   PA6        <- TLV1811_POL  (ADC1_IN6: ~3300 mV OK, ~0 mV ters polarite)
 *   PA7        <- DUT_VIN      (ADC1_IN7: R156 47k / R157 3.3k bolucu)
 *   PB6 / PB7  <> USART1 TX/RX (CH340, 115200 8N1)
 *
 * Bilgisayar (UART) komutlari (115200 8N1, CR veya LF sonlu):
 *   help | ?       : komut listesi
 *   status | s     : anlik durum ve olcumler
 *   on | start     : guvenli acilis (PA4 role -> bekle -> PA5 TPSI)
 *   off | stop     : guvenli kapanis (PA5 TPSI -> bekle -> PA4 role)
 *   estop | x      : acil durdurma (TPSI hemen 0, 50 ms sonra role 0)
 *   relay 0|1      : PA4 role manuel kontrol
 *   tpsi 0|1       : PA5 TPSI manuel kontrol
 *   stream <ms>    : canli veri akisi (0: kapat, >=100: ms periyot)
 *   delay <ms>     : role <-> TPSI bekleme suresi (varsayilan 1000 ms)
 *   vmax <mv>      : ust voltaj koruma siniri (varsayilan 40500 mV)
 *   vmin <mv>      : alt voltaj kesme esigi (varsayilan 0 = 0-40V serbest)
 *   prot on|off    : yazilimsal koruma ac/kapat (donanimsal TLV1811 hep acik)
 *   clear          : hata sayaclarini sifirla
 */
#include "app.h"
#include "main.h"
#include "stm32g0xx_ll_adc.h"

#include <string.h>

extern ADC_HandleTypeDef  hadc1;
extern UART_HandleTypeDef huart1;

/* ------------------------------------------------------------------------- */
/* Hizli donanim testi: 1 = PA4 role 1 sn ac/kapa + UART heartbeat           */
/*                      0 = tam koruma + PC UART kontrol modu                */
/* ------------------------------------------------------------------------- */
#define RELAY_BLINK_TEST        0u
#define RELAY_TEST_PERIOD_MS    1000u

/* ------------------------------------------------------------------------- */
/* Pin ve ADC kanallari                                                      */
/* ------------------------------------------------------------------------- */
#define RELAY_PORT              RELAY_CTRL_GPIO_Port   /* GPIOA              */
#define RELAY_PIN               RELAY_CTRL_Pin         /* GPIO_PIN_4         */
#define SW_EN_PORT              TPSI_EN_GPIO_Port      /* GPIOA              */
#define SW_EN_PIN               TPSI_EN_Pin            /* GPIO_PIN_5         */

#define ADC_CH_POL              LL_ADC_CHANNEL_6       /* PA6: TLV1811 OUT   */
#define ADC_CH_VIN              LL_ADC_CHANNEL_7       /* PA7: DUT gerilimi  */
#define ADC_CH_VREF             LL_ADC_CHANNEL_VREFINT /* dahili referans    */

/* ------------------------------------------------------------------------- */
/* Varsayilan ayarlar ve sabitler                                            */
/* ------------------------------------------------------------------------- */
#define DEFAULT_STEP_DELAY_MS   1000u   /* role <-> TPSI3052 bekleme         */
#define REVERSE_RELAY_DELAY_MS  50u     /* ters polarite / estop role suresi */

#define DEFAULT_VMIN_MV         0u      /* 0 = dusuk voltajda otomatik kesme kapali */
#define DEFAULT_VMAX_MV         40500u  /* >40.5 V ust sinir korumasi        */
#define VIN_LOST_MS             20u     /* vmin altinda kalma suresi         */
#define VIN_OVER_SAMPLES        5u      /* OVP icin ardisik ornek            */

/* TLV1811 push-pull cikis esikleri (~0 mV ters / ~3300 mV normal)           */
#define POL_REVERSE_MV          1500u   /* bunun alti: ters polarite         */
#define POL_NORMAL_MV           2000u   /* bunun ustu: normal (histerezis)   */
#define POL_REVERSE_SAMPLES     2u      /* 2 ms ardisik LOW -> ters kesin    */
#define POL_NORMAL_MS           300u    /* 300 ms kesintisiz HIGH -> normal  */

#define SAMPLE_PERIOD_MS        1u      /* 1 kHz ornekleme                   */
#define VIN_AVG_SHIFT           2u      /* 4 ornek hareketli ortalama        */
#define VIN_AVG_COUNT           (1u << VIN_AVG_SHIFT)

#define DIV_TOP_OHM             47000u  /* R156: 47K 0.1%                    */
#define DIV_BOT_OHM             3300u   /* R157: 3.3K 0.1%                   */
#define VDDA_DEFAULT_MV         3300u   /* VREFINT okunamazsa yedek          */
#define ADC_TIMEOUT_MS          2u

#define UART_RX_RING_SIZE       64u     /* 2'nin kuvveti                     */
#define UART_RX_RING_MASK       (UART_RX_RING_SIZE - 1u)
#define CLI_LINE_MAX            48u

/* ------------------------------------------------------------------------- */
volatile App_Status_t app_status;

static uint32_t t_state;
static uint32_t t_last_sample;
static uint32_t t_last_stream;
static uint32_t t_vin_present;
static uint32_t t_pol_low;
static uint8_t  pol_low_count;
static uint8_t  vin_over_count;
static uint8_t  estop_relay_pending;

/* Vin 4-ornek ortalama tamponu */
static uint32_t vin_hist[VIN_AVG_COUNT];
static uint8_t  vin_hist_idx;
static uint8_t  vin_hist_ready;

/* UART kesme tabanli RX halka tamponu */
static volatile uint8_t rx_ring[UART_RX_RING_SIZE];
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;
static uint8_t          rx_irq_byte;

/* CLI satir tamponu */
static char    cli_buf[CLI_LINE_MAX];
static uint8_t cli_len;
static uint8_t cli_last_was_cr;

/* ------------------------------------------------------------------------- */
static uint8_t elapsed(uint32_t since, uint32_t ms)
{
  return (uint32_t)(HAL_GetTick() - since) >= ms;
}

static const char *state_name(App_State_t s)
{
  switch (s) {
  case APP_ST_IDLE:      return "IDLE";
  case APP_ST_STARTING:  return "STARTING";
  case APP_ST_ON:        return "ON";
  case APP_ST_STOPPING:  return "STOPPING";
  case APP_ST_MANUAL:    return "MANUAL";
  case APP_ST_REVERSE:   return "REVERSE";
  case APP_ST_ADC_FAULT: return "ADC_FAULT";
  default:               return "UNKNOWN";
  }
}

static const char *event_name(App_Event_t e)
{
  switch (e) {
  case APP_EV_NONE:               return "NONE";
  case APP_EV_STARTED:            return "STARTED";
  case APP_EV_START_REJECTED_REV: return "REJECTED_REVERSE";
  case APP_EV_START_REJECTED_VIN: return "REJECTED_VIN";
  case APP_EV_START_CANCELLED:    return "START_CANCELLED";
  case APP_EV_START_ABORTED_VIN:  return "START_ABORTED_VIN";
  case APP_EV_STOPPED_CMD:        return "STOPPED_CMD";
  case APP_EV_ESTOP:              return "ESTOP";
  case APP_EV_STOPPED_VIN_LOST:   return "VIN_LOST";
  case APP_EV_STOPPED_OVERVOLT:   return "OVERVOLT";
  case APP_EV_REVERSE_POLARITY:   return "REVERSE_POLARITY";
  case APP_EV_POLARITY_RECOVERED: return "POLARITY_OK";
  case APP_EV_MANUAL_CMD:         return "MANUAL_CMD";
  case APP_EV_ADC_ERROR:          return "ADC_ERROR";
  default:                        return "UNKNOWN";
  }
}

/* ------------------------------------------------------------------------- */
/* Hafif UART yardimcilari (stdio/printf yuklemeden dusuk Flash kullanimi)   */
/* ------------------------------------------------------------------------- */
static void uart_start_rx(void)
{
  if (HAL_UART_Receive_IT(&huart1, &rx_irq_byte, 1u) != HAL_OK) {
    __HAL_UART_CLEAR_OREFLAG(&huart1);
    __HAL_UART_CLEAR_FEFLAG(&huart1);
    __HAL_UART_CLEAR_NEFLAG(&huart1);
    __HAL_UART_CLEAR_PEFLAG(&huart1);
    (void)HAL_UART_Receive_IT(&huart1, &rx_irq_byte, 1u);
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1) {
    uint8_t next = (uint8_t)((rx_head + 1u) & UART_RX_RING_MASK);
    if (next != rx_tail) {
      rx_ring[rx_head] = rx_irq_byte;
      rx_head = next;
    } else {
      app_status.uart_errors++;
    }
    (void)HAL_UART_Receive_IT(&huart1, &rx_irq_byte, 1u);
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1) {
    app_status.uart_errors++;
    __HAL_UART_CLEAR_OREFLAG(huart);
    __HAL_UART_CLEAR_FEFLAG(huart);
    __HAL_UART_CLEAR_NEFLAG(huart);
    __HAL_UART_CLEAR_PEFLAG(huart);
    (void)HAL_UART_Receive_IT(huart, &rx_irq_byte, 1u);
  }
}

static void uart_puts(const char *s)
{
  size_t len = strlen(s);
  if (len > 0u) {
    (void)HAL_UART_Transmit(&huart1, (const uint8_t *)s, (uint16_t)len, 250u);
  }
}

static char *append_str(char *dst, char *end, const char *s)
{
  while (*s != '\0' && dst < end) {
    *dst++ = *s++;
  }
  return dst;
}

static char *append_u32(char *dst, char *end, uint32_t v)
{
  char tmp[10];
  uint8_t n = 0u;

  do {
    tmp[n++] = (char)('0' + (v % 10u));
    v /= 10u;
  } while (v != 0u && n < sizeof(tmp));

  while (n > 0u && dst < end) {
    *dst++ = tmp[--n];
  }
  return dst;
}

static char *append_mv_as_v(char *dst, char *end, uint32_t mv)
{
  uint32_t frac = mv % 1000u;

  dst = append_u32(dst, end, mv / 1000u);
  if (dst < end) { *dst++ = '.'; }
  if (dst < end) { *dst++ = (char)('0' + ((frac / 100u) % 10u)); }
  if (dst < end) { *dst++ = (char)('0' + ((frac / 10u) % 10u)); }
  if (dst < end) { *dst++ = (char)('0' + (frac % 10u)); }
  if (dst < end) { *dst++ = 'V'; }
  return dst;
}

static void print_status(const char *tag)
{
  char line[160];
  char *p = line;
  char *end = line + sizeof(line) - 1u;

  p = append_str(p, end, tag);
  p = append_str(p, end, " ST=");
  p = append_str(p, end, state_name(app_status.state));
  p = append_str(p, end, " VIN=");
  p = append_mv_as_v(p, end, app_status.vin_mv);
  p = append_str(p, end, "(PA7=");
  p = append_u32(p, end, app_status.vin_adc_mv);
  p = append_str(p, end, "mV) POL=");
  p = append_mv_as_v(p, end, app_status.pol_mv);
  p = append_str(p, end, app_status.reverse ? "(REV!) PA4_RLY=" : "(OK) PA4_RLY=");
  p = append_u32(p, end, app_status.relay_closed);
  p = append_str(p, end, " PA5_TPSI=");
  p = append_u32(p, end, app_status.switch_on);
  p = append_str(p, end, " VDDA=");
  p = append_mv_as_v(p, end, app_status.vdda_mv);
  p = append_str(p, end, app_status.prot_enabled ? " PROT=ON EV=" : " PROT=OFF EV=");
  p = append_str(p, end, event_name(app_status.last_event));
  p = append_str(p, end, "\r\n");
  *p = '\0';

  (void)HAL_UART_Transmit(&huart1, (const uint8_t *)line, (uint16_t)(p - line), 50u);
}

static void print_cfg(void)
{
  char line[128];
  char *p = line;
  char *end = line + sizeof(line) - 1u;

  p = append_str(p, end, "[CFG] delay=");
  p = append_u32(p, end, app_status.step_delay_ms);
  p = append_str(p, end, "ms vmin=");
  p = append_u32(p, end, app_status.vmin_mv);
  p = append_str(p, end, "mV vmax=");
  p = append_u32(p, end, app_status.vmax_mv);
  p = append_str(p, end, "mV stream=");
  p = append_u32(p, end, app_status.stream_ms);
  p = append_str(p, end, "ms errs(adc=");
  p = append_u32(p, end, app_status.adc_errors);
  p = append_str(p, end, " out=");
  p = append_u32(p, end, app_status.out_errors);
  p = append_str(p, end, " uart=");
  p = append_u32(p, end, app_status.uart_errors);
  p = append_str(p, end, ")\r\n");
  *p = '\0';

  (void)HAL_UART_Transmit(&huart1, (const uint8_t *)line, (uint16_t)(p - line), 50u);
}

static void uart_ok_u32(const char *label, uint32_t val, const char *unit)
{
  char line[64];
  char *p = line;
  char *end = line + sizeof(line) - 1u;

  p = append_str(p, end, "[OK] ");
  p = append_str(p, end, label);
  p = append_u32(p, end, val);
  p = append_str(p, end, unit);
  p = append_str(p, end, "\r\n");
  *p = '\0';

  (void)HAL_UART_Transmit(&huart1, (const uint8_t *)line, (uint16_t)(p - line), 50u);
}

static void report_event(App_Event_t ev)
{
  app_status.last_event = ev;
  print_status("[EV]");
}

static void print_help(void)
{
  uart_puts(
      "\r\n=== ELV1-koruma-v4 (TLV1811 + STM32G030F6) ===\r\n"
      "Pinler: PA4=Role | PA5=TPSI | PA6=TLV1811 | PA7=Vin | PB6/PB7=UART1\r\n"
      "Komutlar:\r\n"
      "  s | status    : anlik durum ve olcumleri yazdir\r\n"
      "  on | start    : guvenli acilis (PA4 role -> bekle -> PA5 TPSI)\r\n"
      "  off | stop    : guvenli kapanis (PA5 TPSI -> bekle -> PA4 role)\r\n"
      "  x | estop     : acil durdurma (TPSI hemen 0, 50ms sonra role 0)\r\n"
      "  relay 1|0     : PA4 role manuel kontrol\r\n"
      "  tpsi 1|0      : PA5 TPSI manuel kontrol\r\n"
      "  stream <ms>   : canli akis (orn: stream 500 | stream 0 kapatir)\r\n"
      "  delay <ms>    : role<->TPSI gecis suresi (0..10000 ms)\r\n"
      "  vmax <mv>     : ust voltaj koruma siniri (mV)\r\n"
      "  vmin <mv>     : alt voltaj kesme esigi (0 = kapali)\r\n"
      "  prot on|off   : yazilimsal koruma (donanimsal TLV1811 hep aktif)\r\n"
      "  clear         : hata sayaclarini sifirla\r\n"
      "  help | ?      : bu yardim\r\n");
}

/* ------------------------------------------------------------------------- */
/* Cikis kontrolu (PA4 = Role, PA5 = TPSI3052)                               */
/* ------------------------------------------------------------------------- */
static void switch_set(uint8_t on, uint8_t bypass_interlock)
{
  GPIO_PinState want = on ? GPIO_PIN_SET : GPIO_PIN_RESET;

  /* Guvenlik: prot acikken role kapali degilse TPSI3052 acilmaz. */
  if (on && !bypass_interlock && !app_status.relay_closed) {
    return;
  }
  HAL_GPIO_WritePin(SW_EN_PORT, SW_EN_PIN, want);
  if (HAL_GPIO_ReadPin(SW_EN_PORT, SW_EN_PIN) != want) {
    app_status.out_errors++;
  }
  app_status.switch_on = (HAL_GPIO_ReadPin(SW_EN_PORT, SW_EN_PIN) == GPIO_PIN_SET);
}

static void relay_set(uint8_t closed)
{
  GPIO_PinState want = closed ? GPIO_PIN_SET : GPIO_PIN_RESET;

  /* Guvenlik: TPSI3052 acikken role acilmaz; once TPSI3052 kapatilir. */
  if (!closed && app_status.switch_on) {
    switch_set(0u, 1u);
  }
  HAL_GPIO_WritePin(RELAY_PORT, RELAY_PIN, want);
  if (HAL_GPIO_ReadPin(RELAY_PORT, RELAY_PIN) != want) {
    app_status.out_errors++;
  }
  app_status.relay_closed = (HAL_GPIO_ReadPin(RELAY_PORT, RELAY_PIN) == GPIO_PIN_SET);
}

static void enter_state(App_State_t s)
{
  app_status.state = s;
  t_state = HAL_GetTick();
}

static void begin_stop(App_Event_t why)
{
  estop_relay_pending = 0u;
  switch_set(0u, 1u);
  enter_state(APP_ST_STOPPING);
  report_event(why);
}

static void trigger_estop(App_Event_t why)
{
  switch_set(0u, 1u);
  if (app_status.relay_closed) {
    estop_relay_pending = 1u;
    enter_state(APP_ST_STOPPING);
  } else {
    estop_relay_pending = 0u;
    relay_set(0u);
    enter_state(APP_ST_IDLE);
  }
  report_event(why);
}

/* ------------------------------------------------------------------------- */
/* ADC (LL ile tek kanal kalibrasyonlu okuma: VREFINT, PA6, PA7)             */
/* ------------------------------------------------------------------------- */
static int adc_setup(void)
{
  uint32_t t0;

  if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) {
    return -1;
  }
  HAL_Delay(1);

  LL_ADC_REG_SetSequencerConfigurable(ADC1, LL_ADC_REG_SEQ_FIXED);

  LL_ADC_SetSamplingTimeCommonChannels(ADC1, LL_ADC_SAMPLINGTIME_COMMON_1,
                                       LL_ADC_SAMPLINGTIME_160CYCLES_5);
  LL_ADC_SetChannelSamplingTime(ADC1, ADC_CH_POL,  LL_ADC_SAMPLINGTIME_COMMON_1);
  LL_ADC_SetChannelSamplingTime(ADC1, ADC_CH_VIN,  LL_ADC_SAMPLINGTIME_COMMON_1);
  LL_ADC_SetChannelSamplingTime(ADC1, ADC_CH_VREF, LL_ADC_SAMPLINGTIME_COMMON_1);

  LL_ADC_SetCommonPathInternalCh(__LL_ADC_COMMON_INSTANCE(ADC1),
                                 LL_ADC_PATH_INTERNAL_VREFINT);
  HAL_Delay(1);

  LL_ADC_ClearFlag_ADRDY(ADC1);
  LL_ADC_Enable(ADC1);
  t0 = HAL_GetTick();
  while (!LL_ADC_IsActiveFlag_ADRDY(ADC1)) {
    if (elapsed(t0, 10u)) {
      return -1;
    }
  }
  return 0;
}

static int adc_read(uint32_t channel, uint16_t *raw)
{
  uint32_t t0;

  LL_ADC_ClearFlag_CCRDY(ADC1);
  LL_ADC_REG_SetSequencerChannels(ADC1, channel);
  t0 = HAL_GetTick();
  while (!LL_ADC_IsActiveFlag_CCRDY(ADC1)) {
    if (elapsed(t0, ADC_TIMEOUT_MS)) {
      return -1;
    }
  }
  LL_ADC_ClearFlag_CCRDY(ADC1);

  LL_ADC_ClearFlag_EOC(ADC1);
  LL_ADC_ClearFlag_EOS(ADC1);
  LL_ADC_ClearFlag_OVR(ADC1);
  LL_ADC_REG_StartConversion(ADC1);
  t0 = HAL_GetTick();
  while (!LL_ADC_IsActiveFlag_EOC(ADC1)) {
    if (elapsed(t0, ADC_TIMEOUT_MS)) {
      return -1;
    }
  }
  *raw = LL_ADC_REG_ReadConversionData12(ADC1);
  return 0;
}

static int sample_inputs(void)
{
  uint16_t raw_vref, raw_vin, raw_pol;
  uint32_t vdda, vin_adc_mv, vin_inst_mv, sum = 0u;
  uint8_t i;

  if (adc_read(ADC_CH_VREF, &raw_vref) != 0 ||
      adc_read(ADC_CH_VIN,  &raw_vin)  != 0 ||
      adc_read(ADC_CH_POL,  &raw_pol)  != 0) {
    return -1;
  }

  vdda = (raw_vref != 0u)
           ? __LL_ADC_CALC_VREFANALOG_VOLTAGE(raw_vref, LL_ADC_RESOLUTION_12B)
           : VDDA_DEFAULT_MV;
  vin_adc_mv  = __LL_ADC_CALC_DATA_TO_VOLTAGE(vdda, raw_vin, LL_ADC_RESOLUTION_12B);
  vin_inst_mv = (vin_adc_mv * (DIV_TOP_OHM + DIV_BOT_OHM) + (DIV_BOT_OHM / 2u)) / DIV_BOT_OHM;

  if (!vin_hist_ready) {
    for (i = 0u; i < VIN_AVG_COUNT; i++) {
      vin_hist[i] = vin_inst_mv;
    }
    vin_hist_ready = 1u;
  } else {
    vin_hist[vin_hist_idx] = vin_inst_mv;
    vin_hist_idx = (uint8_t)((vin_hist_idx + 1u) & (VIN_AVG_COUNT - 1u));
  }
  for (i = 0u; i < VIN_AVG_COUNT; i++) {
    sum += vin_hist[i];
  }

  app_status.vdda_mv    = vdda;
  app_status.vin_adc_mv = vin_adc_mv;
  app_status.vin_mv     = sum >> VIN_AVG_SHIFT;
  app_status.pol_mv     = __LL_ADC_CALC_DATA_TO_VOLTAGE(vdda, raw_pol, LL_ADC_RESOLUTION_12B);
  return 0;
}

/* ------------------------------------------------------------------------- */
/* UART CLI komut isleyici                                                   */
/* ------------------------------------------------------------------------- */
static uint8_t parse_u32(const char *s, uint32_t *out)
{
  uint32_t v = 0u;
  uint8_t digits = 0u;

  if (s == NULL) {
    return 0u;
  }
  while (*s == ' ' || *s == '\t') {
    s++;
  }
  while (*s >= '0' && *s <= '9') {
    uint32_t d = (uint32_t)(*s - '0');
    if (v > (0xFFFFFFFFu - d) / 10u) {
      return 0u;
    }
    v = v * 10u + d;
    digits = 1u;
    s++;
  }
  while (*s == ' ' || *s == '\t') {
    s++;
  }
  if (!digits || *s != '\0') {
    return 0u;
  }
  *out = v;
  return 1u;
}

static void handle_command(char *line)
{
  char *cmd;
  char *arg;
  char *p;
  uint32_t val;

  while (*line == ' ' || *line == '\t') {
    line++;
  }
  p = line + strlen(line);
  while (p > line && (p[-1] == ' ' || p[-1] == '\t')) {
    *--p = '\0';
  }
  if (*line == '\0') {
    return;
  }

  for (p = line; *p != '\0'; p++) {
    if (*p >= 'A' && *p <= 'Z') {
      *p = (char)(*p + ('a' - 'A'));
    }
  }

  cmd = line;
  arg = strchr(line, ' ');
  if (arg != NULL) {
    *arg++ = '\0';
    while (*arg == ' ' || *arg == '\t') {
      arg++;
    }
    if (*arg == '\0') {
      arg = NULL;
    }
  }

  if (strcmp(cmd, "help") == 0 || strcmp(cmd, "?") == 0) {
    print_help();
    return;
  }

  if (strcmp(cmd, "status") == 0 || strcmp(cmd, "s") == 0) {
    print_status("[ST]");
    print_cfg();
    return;
  }

  if (app_status.state == APP_ST_ADC_FAULT) {
    uart_puts("[ERR] ADC_FAULT aktif; cikislar kilitli.\r\n");
    return;
  }

  if (strcmp(cmd, "x") == 0 || strcmp(cmd, "estop") == 0) {
    trigger_estop(APP_EV_ESTOP);
    return;
  }

  if (strcmp(cmd, "on") == 0 || strcmp(cmd, "start") == 0) {
    if (app_status.prot_enabled && (app_status.reverse || app_status.state == APP_ST_REVERSE)) {
      report_event(APP_EV_START_REJECTED_REV);
      uart_puts("[ERR] Ters polarite aktif, baslatma reddedildi.\r\n");
      return;
    }
    if (app_status.prot_enabled &&
        (app_status.vin_mv < app_status.vmin_mv || app_status.vin_mv > app_status.vmax_mv)) {
      report_event(APP_EV_START_REJECTED_VIN);
      uart_puts("[ERR] Vin guvenli aralik disinda.\r\n");
      return;
    }
    if (app_status.state == APP_ST_ON) {
      uart_puts("[OK] Zaten ON durumunda.\r\n");
      return;
    }
    estop_relay_pending = 0u;
    relay_set(1u);
    if (app_status.step_delay_ms == 0u) {
      switch_set(1u, 0u);
      if (app_status.switch_on) {
        enter_state(APP_ST_ON);
        report_event(APP_EV_STARTED);
      } else {
        relay_set(0u);
        enter_state(APP_ST_IDLE);
      }
    } else {
      enter_state(APP_ST_STARTING);
      uart_ok_u32("PA4 Role=1, PA5 TPSI gecikme=", app_status.step_delay_ms, " ms");
    }
    return;
  }

  if (strcmp(cmd, "off") == 0 || strcmp(cmd, "stop") == 0) {
    if (app_status.state == APP_ST_STARTING) {
      relay_set(0u);
      enter_state(APP_ST_IDLE);
      report_event(APP_EV_START_CANCELLED);
    } else if (app_status.switch_on) {
      begin_stop(APP_EV_STOPPED_CMD);
    } else if (app_status.relay_closed) {
      relay_set(0u);
      enter_state(APP_ST_IDLE);
      report_event(APP_EV_STOPPED_CMD);
    } else {
      enter_state(APP_ST_IDLE);
      uart_puts("[OK] Cikislar zaten kapali.\r\n");
    }
    return;
  }

  if (strcmp(cmd, "relay") == 0) {
    if (arg == NULL || !parse_u32(arg, &val) || val > 1u) {
      uart_puts("[ERR] Kullanim: relay 1 | relay 0\r\n");
      return;
    }
    if (val == 1u && app_status.prot_enabled && app_status.reverse) {
      report_event(APP_EV_START_REJECTED_REV);
      uart_puts("[ERR] Ters polarite aktif (once prot off veya polariteyi duzelt).\r\n");
      return;
    }
    if (val == 0u && app_status.switch_on) {
      uart_puts("[WARN] TPSI acikti, guvenlik icin once PA5=0 yapildi.\r\n");
      switch_set(0u, 1u);
    }
    relay_set((uint8_t)val);
    enter_state((app_status.relay_closed || app_status.switch_on) ? APP_ST_MANUAL : APP_ST_IDLE);
    report_event(APP_EV_MANUAL_CMD);
    return;
  }

  if (strcmp(cmd, "tpsi") == 0) {
    if (arg == NULL || !parse_u32(arg, &val) || val > 1u) {
      uart_puts("[ERR] Kullanim: tpsi 1 | tpsi 0\r\n");
      return;
    }
    if (val == 1u && app_status.prot_enabled) {
      if (app_status.reverse) {
        report_event(APP_EV_START_REJECTED_REV);
        uart_puts("[ERR] Ters polarite aktif; PA5 acilmadi.\r\n");
        return;
      }
      if (!app_status.relay_closed) {
        uart_puts("[ERR] Guvenlik: once 'relay 1' ile roleyi kapat (veya 'prot off').\r\n");
        return;
      }
    }
    switch_set((uint8_t)val, app_status.prot_enabled ? 0u : 1u);
    enter_state((app_status.relay_closed || app_status.switch_on) ? APP_ST_MANUAL : APP_ST_IDLE);
    report_event(APP_EV_MANUAL_CMD);
    return;
  }

  if (strcmp(cmd, "stream") == 0) {
    if (arg == NULL || !parse_u32(arg, &val) || (val != 0u && (val < 100u || val > 60000u))) {
      uart_puts("[ERR] Kullanim: stream 0 (kapali) veya stream 100..60000 (ms)\r\n");
      return;
    }
    app_status.stream_ms = val;
    t_last_stream = HAL_GetTick();
    uart_ok_u32("stream=", val, " ms");
    return;
  }

  if (strcmp(cmd, "delay") == 0) {
    if (arg == NULL || !parse_u32(arg, &val) || val > 10000u) {
      uart_puts("[ERR] Kullanim: delay 0..10000 (ms)\r\n");
      return;
    }
    app_status.step_delay_ms = val;
    uart_ok_u32("delay=", val, " ms");
    return;
  }

  if (strcmp(cmd, "vmax") == 0) {
    if (arg == NULL || !parse_u32(arg, &val) || val < 1000u || val > 60000u) {
      uart_puts("[ERR] Kullanim: vmax 1000..60000 (mV)\r\n");
      return;
    }
    app_status.vmax_mv = val;
    uart_ok_u32("vmax=", val, " mV");
    return;
  }

  if (strcmp(cmd, "vmin") == 0) {
    if (arg == NULL || !parse_u32(arg, &val) || val > 40000u) {
      uart_puts("[ERR] Kullanim: vmin 0..40000 (mV, 0=kapali)\r\n");
      return;
    }
    app_status.vmin_mv = val;
    uart_ok_u32("vmin=", val, " mV");
    return;
  }

  if (strcmp(cmd, "prot") == 0) {
    if (arg != NULL && (strcmp(arg, "on") == 0 || strcmp(arg, "1") == 0)) {
      app_status.prot_enabled = 1u;
      uart_puts("[OK] Yazilimsal koruma: ON\r\n");
    } else if (arg != NULL && (strcmp(arg, "off") == 0 || strcmp(arg, "0") == 0)) {
      app_status.prot_enabled = 0u;
      if (app_status.state == APP_ST_REVERSE) {
        enter_state(APP_ST_IDLE);
      }
      uart_puts("[WARN] Yazilimsal koruma: OFF (donanimsal TLV1811 hala aktif!)\r\n");
    } else {
      uart_puts("[ERR] Kullanim: prot on | prot off\r\n");
    }
    return;
  }

  if (strcmp(cmd, "clear") == 0) {
    app_status.adc_errors  = 0u;
    app_status.out_errors  = 0u;
    app_status.uart_errors = 0u;
    app_status.last_event  = APP_EV_NONE;
    uart_puts("[OK] Hata sayaclari sifirlandi.\r\n");
    return;
  }

  uart_puts("[ERR] Bilinmeyen komut ('help' yazin)\r\n");
}

static void cli_poll(void)
{
  if (huart1.RxState == HAL_UART_STATE_READY) {
    uart_start_rx();
  }

  while (rx_tail != rx_head) {
    uint8_t ch = rx_ring[rx_tail];
    rx_tail = (uint8_t)((rx_tail + 1u) & UART_RX_RING_MASK);

    if (ch == '\n' && cli_last_was_cr) {
      cli_last_was_cr = 0u;
      continue;
    }
    cli_last_was_cr = (ch == '\r') ? 1u : 0u;

    if (ch == '\r' || ch == '\n') {
      uart_puts("\r\n");
      cli_buf[cli_len] = '\0';
      cli_len = 0u;
      handle_command(cli_buf);
    } else if (ch == '\b' || ch == 0x7Fu) {
      if (cli_len > 0u) {
        cli_len--;
        uart_puts("\b \b");
      }
    } else if (ch >= 0x20u && ch <= 0x7Eu) {
      if (cli_len < (CLI_LINE_MAX - 1u)) {
        cli_buf[cli_len++] = (char)ch;
        (void)HAL_UART_Transmit(&huart1, &ch, 1u, 10u);
      }
    }
  }
}

/* ------------------------------------------------------------------------- */
void App_Init(void)
{
  /* Guvenli baslangic: once TPSI3052 kapali, sonra role acik. */
  app_status.relay_closed  = 0u;
  app_status.switch_on     = 0u;
  switch_set(0u, 1u);
  relay_set(0u);

  if (RELAY_BLINK_TEST) {
    t_state = HAL_GetTick();
    uart_puts("\r\n[TEST] PA4 Role ac-kapa testi basladi (1 sn periyot)\r\n");
    return;
  }

  app_status.last_event    = APP_EV_NONE;
  app_status.prot_enabled  = 1u;
  app_status.step_delay_ms = DEFAULT_STEP_DELAY_MS;
  app_status.vmin_mv       = DEFAULT_VMIN_MV;
  app_status.vmax_mv       = DEFAULT_VMAX_MV;
  app_status.stream_ms     = 1000u;
  app_status.adc_errors    = 0u;
  app_status.out_errors    = 0u;
  app_status.uart_errors   = 0u;

  rx_head             = 0u;
  rx_tail             = 0u;
  cli_len             = 0u;
  cli_last_was_cr     = 0u;
  vin_hist_idx        = 0u;
  vin_hist_ready      = 0u;
  pol_low_count       = 0u;
  vin_over_count      = 0u;
  estop_relay_pending = 0u;

  t_last_sample = HAL_GetTick();
  t_last_stream = t_last_sample;
  t_vin_present = t_last_sample;
  t_pol_low     = t_last_sample;

  uart_start_rx();

  if (adc_setup() != 0) {
    enter_state(APP_ST_ADC_FAULT);
    report_event(APP_EV_ADC_ERROR);
    return;
  }

  (void)sample_inputs();
  enter_state(APP_ST_IDLE);

  print_help();
  print_status("[BOOT]");
}

void App_Loop(void)
{
  uint32_t now = HAL_GetTick();
  uint8_t  pol_normal, vin_lost, vin_over;
  uint8_t  prev_reverse;

  if (RELAY_BLINK_TEST) {
    if (elapsed(t_state, RELAY_TEST_PERIOD_MS)) {
      t_state = now;
      switch_set(0u, 1u);
      relay_set(app_status.relay_closed ? 0u : 1u);
      uart_puts(app_status.relay_closed
                    ? "[TEST] PA4_RELAY=1 (KAPALI/CEKILI)\r\n"
                    : "[TEST] PA4_RELAY=0 (ACIK)\r\n");
    }
    return;
  }

  cli_poll();

  if (app_status.state == APP_ST_ADC_FAULT) {
    switch_set(0u, 1u);
    relay_set(0u);
    return;
  }

  if ((uint32_t)(now - t_last_sample) < SAMPLE_PERIOD_MS) {
    return;
  }
  t_last_sample = now;

  /* --- Olcum --- */
  if (sample_inputs() != 0) {
    app_status.adc_errors++;
    if (app_status.state == APP_ST_ON || app_status.state == APP_ST_MANUAL) {
      begin_stop(APP_EV_ADC_ERROR);
    } else if (app_status.state == APP_ST_STARTING) {
      relay_set(0u);
      enter_state(APP_ST_IDLE);
      report_event(APP_EV_ADC_ERROR);
    } else if (app_status.state == APP_ST_STOPPING &&
               elapsed(t_state, estop_relay_pending ? REVERSE_RELAY_DELAY_MS : app_status.step_delay_ms)) {
      estop_relay_pending = 0u;
      relay_set(0u);
      enter_state(APP_ST_IDLE);
    }
    return;
  }

  /* --- TLV1811 ters polarite degerlendirmesi (PA6) --- */
  prev_reverse = app_status.reverse;
  if (app_status.pol_mv < POL_REVERSE_MV) {
    if (pol_low_count < 255u) {
      pol_low_count++;
    }
  } else {
    pol_low_count = 0u;
  }
  app_status.reverse = (pol_low_count >= POL_REVERSE_SAMPLES) ? 1u : 0u;

  if (app_status.pol_mv < POL_NORMAL_MV) {
    t_pol_low = now;
  }
  pol_normal = elapsed(t_pol_low, POL_NORMAL_MS);

  /* --- DUT gerilim kontrolleri (PA7) --- */
  if (app_status.vmin_mv == 0u || app_status.vin_mv >= app_status.vmin_mv) {
    t_vin_present = now;
  }
  vin_lost = (app_status.vmin_mv > 0u) && elapsed(t_vin_present, VIN_LOST_MS);

  if (app_status.vin_mv > app_status.vmax_mv) {
    if (vin_over_count < 255u) {
      vin_over_count++;
    }
  } else {
    vin_over_count = 0u;
  }
  vin_over = (vin_over_count >= VIN_OVER_SAMPLES);

  /* --- Ters polarite her durumdan once gelir (prot aciksa) --- */
  if (app_status.prot_enabled && app_status.reverse && app_status.state != APP_ST_REVERSE) {
    switch_set(0u, 1u);
    estop_relay_pending = 0u;
    enter_state(APP_ST_REVERSE);
    report_event(APP_EV_REVERSE_POLARITY);
  } else if (!app_status.prot_enabled && app_status.reverse != prev_reverse) {
    report_event(app_status.reverse ? APP_EV_REVERSE_POLARITY : APP_EV_POLARITY_RECOVERED);
  }

  /* --- Durum makinesi --- */
  switch (app_status.state) {
  case APP_ST_IDLE:
    break;

  case APP_ST_STARTING:
    if (app_status.prot_enabled &&
        (app_status.vin_mv < app_status.vmin_mv || app_status.vin_mv > app_status.vmax_mv)) {
      relay_set(0u);
      enter_state(APP_ST_IDLE);
      report_event(APP_EV_START_ABORTED_VIN);
    } else if (elapsed(t_state, app_status.step_delay_ms)) {
      switch_set(1u, 0u);
      if (app_status.switch_on) {
        enter_state(APP_ST_ON);
        report_event(APP_EV_STARTED);
      } else {
        relay_set(0u);
        enter_state(APP_ST_IDLE);
      }
    }
    break;

  case APP_ST_ON:
    if (app_status.prot_enabled) {
      if (vin_lost) {
        begin_stop(APP_EV_STOPPED_VIN_LOST);
      } else if (vin_over) {
        begin_stop(APP_EV_STOPPED_OVERVOLT);
      }
    }
    break;

  case APP_ST_MANUAL:
    if (app_status.prot_enabled && vin_over) {
      begin_stop(APP_EV_STOPPED_OVERVOLT);
    }
    break;

  case APP_ST_STOPPING:
    if (app_status.switch_on) {
      switch_set(0u, 1u);
    }
    if (elapsed(t_state, estop_relay_pending ? REVERSE_RELAY_DELAY_MS : app_status.step_delay_ms)) {
      estop_relay_pending = 0u;
      relay_set(0u);
      enter_state(APP_ST_IDLE);
      print_status("[ST]");
    }
    break;

  case APP_ST_REVERSE:
    if (app_status.switch_on) {
      switch_set(0u, 1u);
    }
    if (app_status.relay_closed && elapsed(t_state, REVERSE_RELAY_DELAY_MS)) {
      relay_set(0u);
    }
    if (!app_status.relay_closed && !app_status.switch_on && pol_normal) {
      enter_state(APP_ST_IDLE);
      report_event(APP_EV_POLARITY_RECOVERED);
    }
    break;

  default:
    switch_set(0u, 1u);
    relay_set(0u);
    enter_state(APP_ST_IDLE);
    break;
  }

  /* --- Periyodik canli telemetri akisi --- */
  if (app_status.stream_ms >= 100u && elapsed(t_last_stream, app_status.stream_ms)) {
    t_last_stream = now;
    print_status("[DATA]");
  }
}
