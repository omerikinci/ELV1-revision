# ELV1 revision — satın alma listesi

Tarih: 2026-12-05, 2026-12-09'da güncellendi (TVS'ler, SWD dirençleri, kondansatör gerilimleri, USB-B UART izolasyonu); 2026-12-10'da 6N137 yerine ADuM1201; 2026-12-22'de PC817C yerine TLV1811DBVR (ELV1-koruma-v4.2); 2026-12-25'te TVS'ler çıkarıldı, FAN3 ve panel butonu 2 eklendi; 2026-12-26'da op-amp sıfırlama Q7/Q8 (BSS138N + R112/R113 1K), C72/C73 C0G ve son inceleme düzeltmeleri (R12, C1/C2, buton RC, PA0/PA1/PB6 pull-up).

- Parça numaraları 27.12.2026'daki yeni numaralardır; eskiler için [NUMARA-ESLEME.md](NUMARA-ESLEME.md).
- Kart tek seferde üretilecek, prototip yok. Bu yüzden ucuz pasiflerden yedek alınması önerilir; yedek önerisi "Önerilen" sütununda.
- **Adetler nasıl çıkarıldı:**
  - Şema netlistinden alınan BOM, `hardware/ELV1-koruma-v2/girdi/stok-elde-olan-parcalar.txt` dosyasındaki eldeki parçalarla karşılaştırıldı.
  - Bu dosya güncel değilse adetler yanlış çıkar; almadan önce bir kez kontrol et.
- Öncelik Özdisan. Bağlantısı verilen parçaların stoğu 05.12.2026'da görüldü; bağlantısı olmayanlar standart pasif, herhangi bir üreticiden alınabilir.

## Alınacaklar

| # | Parça | Özellik | Kılıf | Gerekli | Elde | Eksik | Önerilen | Kullanıldığı yer / not |
|---|---|---|---|---|---|---|---|---|
| 1 | **Sigorta F6** | Littelfuse **0476015.MRSN**, 15 A, 125 VDC, 300 A DC kesme, hızlı, seramik | 2410 SMD (NANO2 451/453 ped yerleşimi) | 1 | 0 | 1 | 2 | DUT girişi. Özdisan: https://www.ozdisan.com/p/sigortalar-849/littelfuse-0476015-mrsn-668909 (145,45 TRY). Aynı fiyattaki 0476015.MR da olur. |
| 2 | **Komparatör U16** | TI **TLV1811DBVR** (**NON-L!** 450 ns, dahili POR, −40…+125 °C) | SOT-23-5 | 1 | 1 | 0 | 2 | Ters polarite algılama (v4.2, eski PC817C yerine). Elde 1 yedek var; montaj yedeği için 1–2 adet önerilir. **DİKKAT:** `TLV1811LDBVR` (`L` versiyonu) alınmamalı — V+/V− pinleri terstir. |
| 3 | **TVS D21** | SMBJ51CA (Hottech SMBJ51CA-HT), çift yönlü, 600 W | SMB | 1 | 0 | 1 | 2 | DUT X düğümü. Özdisan'da SMBJ51CA ara (stoğu bu turda kontrol edilmedi). |
| 4 | **Schottky D1** | SK56 (Hottech SK56-HT), 5 A 60 V | SMC | 1 | 0 | 1 | 2 | J1 yardımcı besleme ters polarite. |
| 5 | **Elektrolitik C5** | 470 µF **50 V**, 105 °C | Radyal Ø10 veya Ø12,5 mm, **5 mm bacak aralığı** | 1 | 0 | 1 | 1 | /20V, güç kesintisinde kapatma süresi. Yükseklik ≤ 25 mm. |
| 6 | **Direnç R68** | 5,1 kΩ **≥ 0,5 W**: Viking **PWR06FTEQ5101A** (0,75 W, %1, AEC-Q200) | 1206 | 1 | 0 | 1 | 5 | BNC çıkışı. Eldeki normal 5,1K 1206 0,25 W, yetersiz (40 V'ta kısa devrede 0,31 W). Özdisan stok 1.420, en az 5 adet (10.12.2026): https://www.ozdisan.com/p/smt-smd-ve-cip-direncler-194/viking-pwr06fteq5101a-1566803 . Yedek: Royalohm HP06W2F5101T5E (0,5 W, stok 140, en az 10). |
| 7 | **Direnç** | 47 kΩ **%0,1** | 0805 | 6 | 3 | 3 | 5 | R61/R76/R114/R72 bölücüler + **R82** (HV akım sınırı) + **R99** (TLV1811 IN− referans üst direnci). |
| 8 | **Direnç** | 1 kΩ %1 | 0805 | 28 | 14 | 14 | 20 | Yeni: R36/R53 (buzzer gate, 100R → 1K, 01.01), R107, R10 (ADC seri), R17 (3,3 V boşaltma), R92 (100R → 1K, röle gate), R39 (panel butonu 2 beslemesi), R122 (FAN3 gate seri, 25.12), R112/R113 (Q7/Q8 gate seri), R26/R43 (panel butonu RC filtresi, 26.12). R96 artık 750R (satır 26). |
| 9 | **Direnç** | 220 kΩ %1 | 0805 | 1 | 2 | 0 | 0 | R67 (TPSI3052 EN pull-down). Eldekiler yeter (25.12). |
| 10 | **Kondansatör** | 10 nF X7R ≥ 25 V | 0805 | 2 | 0 | 2 | 10 | C19 (PA3), C48 (PA4). |
| 11 | **Kondansatör C7, C8** | 10 µF **50 V** X5R/X7R | **1210** | 2 | 0 | 2 | 4 | /20V. Yeniden alınacak (28.12). C3 kaldırıldı (29.12), U2 girişinde tek 10 µF yeterli. Yedek: eldeki Samsung CL32A106KLULNNE (10 µF 35 V 1210) de takılabilir. |
| 12 | **Kondansatör** | 22 µF **25 V** X5R | 1206 | 2 | 0 | 2 | 4 | C23/C27 (+12 V). |
| 12a | **Kondansatör C24, C26** | 22 µF **≥ 16 V** X5R (25 V de olur) | 0805 | 2 | 0 | 2 | 5 | +5V buck çıkışı. Yeniden alınacak (28.12). Yedek: eldeki Kyocera AVX 0805ZD226MAT2A (22 µF 10 V) yalnızca burada takılabilir; C23/C27'ye (+12V) takılmaz. |
| 13 | **Diyot** | 1N4148W (ör. Diodes 1N4148W-7-F) | SOD-123 | 7 | 1 | 6 | 10 | D16, D13, D19, D22, D12, D17, **D15** (D15: TLV1811 negatif GND kelepçesi; D22/D17 fan TACH). Özdisan: https://www.ozdisan.com/p/dogrultucu-diyotlar-389/diodes-1n4148w-7-f-609850 |
| 14 | **Diyot** | SS14, 1 A 40 V Schottky | SMA | 6 | 6 | 0 | 2 | D24 (FAN3 flyback) eklendi (25.12). Buzzer diyotları D7/D9 kaldırıldı (01.01, piezo buzzer); eldeki 6 adet yeter, öneri yalnızca yedek. |
| 15 | ~~TVS D31~~ | ~~SMBJ24A-E3/52~~ | SMB | 0 | 0 | 0 | 0 | **Alınmayacak:** 25.12.2026'da şemadan bilerek çıkarıldı (/20V rayında TVS yok). |
| 16 | ~~TVS D32~~ | ~~SMBJ5.0A-E3/52~~ | SMB | 0 | 0 | 0 | 0 | **Alınmayacak:** 25.12.2026'da şemadan bilerek çıkarıldı (+5V rayında TVS yok). |
| 17 | ~~TVS D33~~ | ~~SMBJ15A-HT~~ | SMB | 0 | 0 | 0 | 0 | **Alınmayacak:** 25.12.2026'da şemadan bilerek çıkarıldı (+12V rayında TVS yok). |
| 18 | **Direnç** | 10 kΩ %1 | 0805 | 25 | 18 | 7 | 10 | Yeni: R14 (SWDIO pull-up), R15 (SWCLK pull-down), R41 (panel butonu 2 pull-down), R121 (FAN3 gate pull-down, 25.12), R45 (PA1 /ESP_RX pull-up), R11 (PB6 /TX pull-up), R42 (PA0 /ESP_TX pull-up, 26.12). R12 artık 12K (satır 30). |
| 19 | **Dijital izolatör U9** | Analog Devices **ADuM1201** (ARZ veya BRZ), 2 kanal (1 ileri / 1 geri), 2500 Vrms, 2,7–5,5 V her iki taraf | SOIC-8 dar (`Package_SO:SOIC-8_3.9x4.9mm_P1.27mm`) | 1 | 0 | 1 | 2 | USB-B UART izolasyonu. CJMCU-1201 modülünden sökülecek (Motorobit, ~156 TL, stok 10+). Takmadan önce masada dene; ucuz modüllerde orijinal olmayan çip olabilir. |
| 20 | **Direnç R89** | 6,8 MΩ **%1** (ör. Walsin WR08W6804FGL) | 0805 | 1 | 0 | 1 | 5 | TLV1811 pozitif histerezis (~97 mV). |
| 21 | **Direnç R100** | 15 kΩ **%1** (ör. Royalohm 0805S8F1502T5E; 85 °C worst-case POR istenirse 14 kΩ %1) | 0805 | 1 | 0 | 1 | 5 | TLV1811 IN− ratiometrik referans alt direnci (R99 47K %0,1 ile +798 mV). |
| 22 | **PTC F4, F3** | Fuzetec **FSMD050-24-1206R**, 0,5 A tutma, 1 A açma, 24 V (paralel çift) | 1206 | 2 | var | 0 | 2 | USB-A şarj GND dönüşü (J7.13/15), GND loop koruması (24.12). Elde var (kullanıcı); 2 adet olduğunu teyit et. |
| 23 | **PTC F5** | Fuzetec **FSMD010-1206-R**, 0,1 A tutma, 60 V (F2 ile aynı) | 1206 | 2 | var | 0 | 2 | F2 BNC + **F5** DS18B20 GND dönüşü (J7.16, 24.12). Elde var (kullanıcı); 2 adet olduğunu teyit et. |
| 24 | **N-MOSFET** | IRLML6344TRPBF | SOT-23 | 7 | 6 | 1 | 3 | Q1–Q6, Q9; Q9 FAN3 sürücüsü (25.12). Hepsi `Package_TO_SOT_SMD:SOT-23` (TO-236AB); Q1/Q2 SOT-23-3'ten düzeltildi (26.12). |
| 24b | **N-MOSFET Q7, Q8** | Infineon **BSS138N** (60 V, 0,23 A, IDSS ≤ 0,1 µA @ 25 °C, Vth 0,6–1,4 V) | SOT-23 | 2 | 0 | 2 | 4 | Op-amp integratör sıfırlama (26.12). Karaköy Elektronik stok kodu KE88021, 5,89 TL (KDV dahil), stok 23 (26.12.2026): https://www.karakoyelektronik.com/urun/bss138n-60v-230ma-sot-23-smd-mosfet-transistor |
| 25 | **Konnektör J12** | Connfly **DS1066-2MRW6XB** (PH tipi), 2 pin, yatık | 2,00 mm | 1 | 0 | 1 | 2 | FAN3. https://www.ozdisan.com/p/pcb-konnektorler-310/connfly-ds1066-2mrw6xb-493767 — Eldeki dikey DS1066-2MVW6X bu footprint'e uygun değil; sondaki B (Type B) önemli, Type A'nın gövdesi pinlerin arkasına taşar. Fan kablosu için 2'li PH tipi yuva (JST PHR-2 dengi) ve krimp uçları gerekir. |
| 25b | **Pin başlığı J3** | 2×7, **1,27 mm**, dikey erkek | THT | 1 | ? | 1 | 2 | ESP32 EXTRA PINS. Normal 2,54 mm jumper kablo takılmaz; 2×7 1,27 mm IDC şerit kablo gerekir. |
| 26 | **Direnç R96** | 750 Ω **%1** | 0805 | 1 | 0 | 1 | 5 | DAC setpoint bölücüsü (1K → 750R, 25.12): donanım akım tavanı ~10,9 A. |
| 27 | **Pin başlığı J8** | 2×8, **1,27 mm**, dikey erkek | THT | 1 | ? | 1 | 2 | EXTRA PINS (boş MCU pinleri + I2C). 01.01.2027: 2,54 → 1,27 mm. 2×8 1,27 mm IDC şerit kablo gerekir. |
| 28a | **Dişi soket U8 (ESP32)** | 1×8, 2,54 mm, dikey dişi, 8,5 mm yükseklik | THT | 2 | ? | 2 | 2 | ESP32-C3 SuperMini sökülebilir takılır. Modülün erkek başlıkları (2 × 1×8) modülle gelmiyorsa ayrıca al. |
| 28 | **Kondansatör C72, C73** | 10 nF **C0G/NP0**, ≥ 25 V | 0805 | 2 | 0 | 2 | 5 | Akım döngüsü integratörü (X7R DC bias'ta kapasite kaybeder). |
| 29 | **Konnektör J7** | JST **B16B-PUDSS** (2×8, 2,0 mm, dikey) + karşı yuva **PUDP-16V-S** + **SPUD** krimp uçları | THT | 1 | 0 | 1 | 1 | FRONT PANEL 2 (USB-B, USB-A şarj, BNC, DS18B20). Stok dosyasındaki eski J6 XT60 idi. Krimp ucu tel kesitine göre seç (SPUD-001T-P0.5 / -002T). |
| 30 | **Direnç R12** | 12 kΩ %1 | 0805 | 2 | 1 | 1 | 5 | R12 (SY6280 ISET, 10K → 12K, ~0,57 A, 26.12) + R65 (20V SENSE). Eldeki 12K R65'te. |
| 32 | **Kondansatör C1, C2** | 27 pF **C0G/NP0**, ≥ 50 V | 0805 | 2 | 0 | 2 | 5 | Y1 8 MHz HSE yük kondansatörleri (CL 18 pF; 22 pF → 27 pF, 26.12). Eldeki 22 pF'lar kullanılmıyor. |
| 33 | **Kondansatör** | 100 nF X7R ≥ 25 V | 0805 | 28 | 27 | 1 | 5 | C37/C42 (panel butonu RC filtresi, 26.12) eklendi; toplam 100 nF adedi 26 → 28. |
| 34 | **Buzzer BZ1, BZ2** | Murata **PKMCS0909E4000-R1**, pasif piezo, 9 × 9 × 1,9 mm, ±12,5 V max | SMD | 2 | 0 | 2 | 4 | İki sesli melodi ve uyarı (01.01.2027). Eski 15 mm buzzer yerine; seri direnç gerekmez, paralel R44/R55 1K kalmalı. Özdisan: https://www.ozdisan.com/en/p/buzzers-430/murata-pkmcs0909e4000-r1-466469 |

Not: v4.2'de kullanılan **R86 (150K %0,1)**, **R94 (100R)** ve **C67 (100 nF X7R)** eldeki stokta mevcuttur; **R90 (511K %1)** ve **C55 (100 pF NP0)** için aşağıdaki teyit satırına bak (C67 ile toplam 100 nF 28 adet, elde 27; satır 33). 4,7 kΩ artık R86/R82'de kullanılmıyor (BOM 8 adet, elde 10).

## Teyit edilecekler (alım gerekmeyebilir)

| Parça | Ne teyit edilecek | Değilse |
|---|---|---|
| R70 11 kΩ (stok dosyasında "R98 11K"; bugünkü R98 değil) | %1 tolerans (TPSI3052 datasheet şartı). Poşet etiketi veya fatura. | 11 kΩ %1 0805 al (1 gerekli, 3 öner). |
| Eldeki 100 kΩ 0805 (8 adet) | Şemadaki 5 adet 100K'ya (R19, R9, R22, R64, R74) yetiyor; ek alım yok. | — |
| K1 HLS-14F2L-DC12V-C ve R123/R124 VMS-R020-1.0-U | Alındı mı? Eldeki stok dosyasında yalnızca eski HF115F ve VMS-R100 var. | K1 1 adet, VMS-R020 2 adet al. |
| R93 22 kΩ 0805 (eldeki) | %1 olmalı (DAC setpoint bölücüsü, R96 750R %1 ile). %5 ise donanım akım tavanı en kötü ~11,9 A'e çıkar. Poşet etiketi. | 22 kΩ %1 0805 al (1 gerekli, 3 öner). |
| 511 kΩ (R4, R6, R90) ve 100 pF (C30, C55) | Stok dosyasında 511K 2 adet, 100 pF 1 adet var; şemada 3 ve 2 gerekiyor. R90/C55 için ayrı parça var mı (delikli plaketteki değil)? | 511K %1 0805 1 adet, 100 pF NP0 0805 1 adet al (2'şer öner). |
| Eldeki 100 nF X7R 0805 | C11/C12 için **50 V** olmalı (/20V hattı). Poşet etiketi. | 100 nF 50 V X7R 0805 al (2 gerekli, 5 öner). |
| Eldeki 1 µF X7R ve 100 nF X7R 0805 | C53/C54 için **≥ 25 V** olmalı (+12V hattı). | 1 µF 25 V X7R ve 100 nF 25 V X7R 0805 al (1'er gerekli, 3'er öner). |
| Eldeki 100 µF elektrolitik (C9): JB Capacitors **JCS1V101M063077**, 35 V, **SMD** 6,3×7,7 mm (10 adet) | +5V için uygun (29.12). Şemada footprint `CP_Elec_6.3x7.7` olmalı (eskisi delikli CP_Radial). | — |

## Artık kullanılmayan eldeki parçalar

- 100 µF 50 V CP_Elec_8x10 (eski C3)
- 10A10 (eski D1)
- 15 A 5x20 cam sigorta ve Keystone 3512 klips (eski F2)
- TLP222A, MCP6541, 74LVC1G08, BAT54S (eski koruma devresi)
- %0,1 dirençler: 100K, 10K, 1K, 100R (150K %0,1 artık R86'da kullanılıyor)
- 1,5 M; 270R
