/*
 * app.h - ELV1-koruma-v4 (TLV1811DBVR) test karti firmware (STM32G030F6P6)
 *
 * Pinler:
 *   PA4        -> RELAY_CTRL  (GPIO_Output, HIGH = role kapali/cekili)
 *   PA5        -> TPSI_EN     (GPIO_Output, HIGH = TPSI3052 aktif/iletimde)
 *   PA6        <- TLV1811_POL (ADC1_IN6, ~3.3V = polarite OK, ~0V = ters)
 *   PA7        <- DUT_VIN     (ADC1_IN7, 47k / 3.3k bolucu, 0-40V DUT girisi)
 *   PB6 / PB7  <> USART1 TX/RX (CH340 -> PC, 115200 8N1)
 *
 * main.c icinde kullanim (USER CODE bloklari):
 *   USER CODE BEGIN Includes : #include "app.h"
 *   USER CODE BEGIN 2        : App_Init();
 *   USER CODE BEGIN 3        : App_Loop();
 */
#ifndef APP_H
#define APP_H

#include <stdint.h>

typedef enum {
  APP_ST_IDLE = 0,     /* role acik, TPSI3052 kapali, komut bekleniyor        */
  APP_ST_STARTING,     /* role kapatildi, bekleme sonrasi TPSI3052 acilacak   */
  APP_ST_ON,           /* role kapali, TPSI3052 acik: iletim var              */
  APP_ST_STOPPING,     /* TPSI3052 kapatildi, bekleme sonrasi role acilacak   */
  APP_ST_MANUAL,       /* PC'den manuel pin kontrolu aktif                    */
  APP_ST_REVERSE,      /* ters polarite: TPSI3052 kapali, role acik           */
  APP_ST_ADC_FAULT     /* ADC baslatilamadi: cikislar kilitli kapali          */
} App_State_t;

typedef enum {
  APP_EV_NONE = 0,
  APP_EV_STARTED,               /* iletim basladi (PC komutu)                 */
  APP_EV_START_REJECTED_REV,    /* ters polarite varken baslatma reddedildi   */
  APP_EV_START_REJECTED_VIN,    /* gerilim guvenli aralikta degil             */
  APP_EV_START_CANCELLED,       /* baslatma sirasinda durduruldu              */
  APP_EV_START_ABORTED_VIN,     /* baslatma sirasinda gerilim araliktan cikti */
  APP_EV_STOPPED_CMD,           /* PC komutuyla guvenli kapatildi             */
  APP_EV_ESTOP,                 /* PC acil durdurma komutu                    */
  APP_EV_STOPPED_VIN_LOST,      /* iletimde gerilim alt esigin altina dustu   */
  APP_EV_STOPPED_OVERVOLT,      /* iletimde gerilim ust siniri asti           */
  APP_EV_REVERSE_POLARITY,      /* TLV1811 ters polarite algiladi             */
  APP_EV_POLARITY_RECOVERED,    /* TLV1811 normale dondu                      */
  APP_EV_MANUAL_CMD,            /* manuel cikis komutu uygulandi              */
  APP_EV_ADC_ERROR              /* ADC okuma / baslatma hatasi                */
} App_Event_t;

/* Debug > Live Expressions penceresine "app_status" yazarak izlenebilir. */
typedef struct {
  App_State_t state;
  App_Event_t last_event;
  uint32_t vin_mv;          /* DUT giris gerilimi (bolucu ile, mV)            */
  uint32_t vin_adc_mv;      /* PA7 ham pin gerilimi (mV)                      */
  uint32_t pol_mv;          /* PA6 TLV1811 cikis gerilimi (mV)                */
  uint32_t vdda_mv;         /* VREFINT ile olculen MCU beslemesi (mV)         */
  uint8_t  reverse;         /* 1: TLV1811 ters polarite algilaniyor           */
  uint8_t  relay_closed;    /* 1: PA4 HIGH (role cekili/kapali)               */
  uint8_t  switch_on;       /* 1: PA5 HIGH (TPSI3052 EN aktif)                */
  uint8_t  prot_enabled;    /* 1: yazilimsal ters polarite & OVP aktif        */
  uint32_t step_delay_ms;   /* role <-> TPSI3052 gecis suresi (ms)            */
  uint32_t vmin_mv;         /* alt voltaj kesme esigi (0 = kapali, 0-40V)     */
  uint32_t vmax_mv;         /* ust voltaj koruma esigi (mV)                   */
  uint32_t stream_ms;       /* UART periyodik akis suresi (0 = kapali)        */
  uint32_t adc_errors;      /* ADC zaman asimi sayaci                         */
  uint32_t out_errors;      /* cikis geri-okuma uyusmazlik sayaci             */
  uint32_t uart_errors;     /* UART RX hata sayaci                            */
} App_Status_t;

extern volatile App_Status_t app_status;

void App_Init(void);
void App_Loop(void);

#endif /* APP_H */
