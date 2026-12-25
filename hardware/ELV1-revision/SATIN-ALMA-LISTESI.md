# ELV1 revision — satın alma listesi

Tarih: 2026-12-05, 2026-12-09'da güncellendi (TVS'ler, SWD dirençleri, kondansatör gerilimleri, USB-B UART izolasyonu); 2026-12-10'da 6N137 yerine ADuM1201; 2026-12-22'de PC817C yerine TLV1811DBVR (ELV1-koruma-v4.2); 2026-12-25'te TVS'ler çıkarıldı, FAN3 ve panel butonu 2 eklendi.

- Kart tek seferde üretilecek, prototip yok. Bu yüzden ucuz pasiflerden yedek alınması önerilir; yedek önerisi "Önerilen" sütununda.
- **Adetler nasıl çıkarıldı:**
  - Şema netlistinden alınan BOM, `hardware/ELV1-koruma-v2/girdi/stok-elde-olan-parcalar.txt` dosyasındaki eldeki parçalarla karşılaştırıldı.
  - Bu dosya güncel değilse adetler yanlış çıkar; almadan önce bir kez kontrol et.
- Öncelik Özdisan. Bağlantısı verilen parçaların stoğu 05.12.2026'da görüldü; bağlantısı olmayanlar standart pasif, herhangi bir üreticiden alınabilir.

## Alınacaklar

| # | Parça | Özellik | Kılıf | Gerekli | Elde | Eksik | Önerilen | Kullanıldığı yer / not |
|---|---|---|---|---|---|---|---|---|
| 1 | **Sigorta F5** | Littelfuse **0476015.MRSN**, 15 A, 125 VDC, 300 A DC kesme, hızlı, seramik | 2410 SMD (NANO2 451/453 ped yerleşimi) | 1 | 0 | 1 | 2 | DUT girişi. Özdisan: https://www.ozdisan.com/p/sigortalar-849/littelfuse-0476015-mrsn-668909 (145,45 TRY). Aynı fiyattaki 0476015.MR da olur. |
| 2 | **Komparatör U29** | TI **TLV1811DBVR** (**NON-L!** 450 ns, dahili POR, −40…+125 °C) | SOT-23-5 | 1 | 1 | 0 | 2 | Ters polarite algılama (v4.2, eski PC817C yerine). Elde 1 yedek var; montaj yedeği için 1–2 adet önerilir. **DİKKAT:** `TLV1811LDBVR` (`L` versiyonu) alınmamalı — V+/V− pinleri terstir. |
| 3 | **TVS D24** | SMBJ51CA (Hottech SMBJ51CA-HT), çift yönlü, 600 W | SMB | 1 | 0 | 1 | 2 | DUT X düğümü. Özdisan'da SMBJ51CA ara (stoğu bu turda kontrol edilmedi). |
| 4 | **Schottky D1** | SK56 (Hottech SK56-HT), 5 A 60 V | SMC | 1 | 0 | 1 | 2 | J1 yardımcı besleme ters polarite. |
| 5 | **Elektrolitik C3** | 470 µF **50 V**, 105 °C | Radyal Ø10 veya Ø12,5 mm, **5 mm bacak aralığı** | 1 | 0 | 1 | 1 | /20V, güç kesintisinde kapatma süresi. Yükseklik ≤ 25 mm. |
| 6 | **Direnç R136** | 5,1 kΩ **≥ 0,5 W**: Viking **PWR06FTEQ5101A** (0,75 W, %1, AEC-Q200) | 1206 | 1 | 0 | 1 | 5 | BNC çıkışı. Eldeki normal 5,1K 1206 0,25 W, yetersiz (40 V'ta kısa devrede 0,31 W). Özdisan stok 1.420, en az 5 adet (10.12.2026): https://www.ozdisan.com/p/smt-smd-ve-cip-direncler-194/viking-pwr06fteq5101a-1566803 . Yedek: Royalohm HP06W2F5101T5E (0,5 W, stok 140, en az 10). |
| 7 | **Direnç** | 47 kΩ **%0,1** | 0805 | 6 | 3 | 3 | 5 | R103/R118/R156/R160 bölücüler + **R155** (HV akım sınırı) + **R166** (TLV1811 IN− referans üst direnci). |
| 8 | **Direnç** | 1 kΩ %1 | 0805 | 23 | 14 | 9 | 12 | Yeni: R105, R162 (ADC seri), R163 (3,3 V boşaltma), R43 (100R → 1K, röle gate), R4 (2,2K → 1K, akım ayar bölücüsü, 14.12), R44 (panel butonu 2 beslemesi), R90 (FAN3 gate seri, 25.12). |
| 9 | **Direnç** | 220 kΩ %1 | 0805 | 1 | 2 | 0 | 0 | R150 (TPSI3052 EN pull-down). Eldekiler yeter (25.12). |
| 10 | **Kondansatör** | 10 nF X7R ≥ 25 V | 0805 | 2 | 0 | 2 | 10 | C40 (PA3), C82 (PA4). |
| 11 | **Kondansatör** | 10 µF **50 V** X5R/X7R | 1206 | 3 | 0 | 3 | 5 | C16/C45/C100 (/20V). Eldeki 10 µF 0805'ler 50 V değil. |
| 12 | **Kondansatör** | 22 µF **25 V** X5R | 1206 | 2 | 0 | 2 | 4 | C51/C52 (+12 V). |
| 13 | **Diyot** | 1N4148W (ör. Diodes 1N4148W-7-F) | SOD-123 | 7 | 1 | 6 | 10 | D23, D25, D27, D28, D29, D34, **D35** (D35: TLV1811 negatif GND kelepçesi; D28/D34 fan TACH). Özdisan: https://www.ozdisan.com/p/dogrultucu-diyotlar-389/diodes-1n4148w-7-f-609850 |
| 14 | **Diyot** | SS14, 1 A 40 V Schottky | SMA | 8 | 6 | 2 | 4 | D17 (FAN3 flyback) eklendi (25.12). |
| 15 | ~~TVS D31~~ | ~~SMBJ24A-E3/52~~ | SMB | 0 | 0 | 0 | 0 | **Alınmayacak:** 25.12.2026'da şemadan bilerek çıkarıldı (/20V rayında TVS yok). |
| 16 | ~~TVS D32~~ | ~~SMBJ5.0A-E3/52~~ | SMB | 0 | 0 | 0 | 0 | **Alınmayacak:** 25.12.2026'da şemadan bilerek çıkarıldı (+5V rayında TVS yok). |
| 17 | ~~TVS D33~~ | ~~SMBJ15A-HT~~ | SMB | 0 | 0 | 0 | 0 | **Alınmayacak:** 25.12.2026'da şemadan bilerek çıkarıldı (+12V rayında TVS yok). |
| 18 | **Direnç** | 10 kΩ %1 | 0805 | 23 | 18 | 5 | 10 | Yeni: R164 (SWDIO pull-up), R165 (SWCLK pull-down), R60 (6,8K → 10K, SY6280 akım sınırı, 24.12), R38 (panel butonu 2 pull-down), R87 (FAN3 gate pull-down, 25.12). |
| 19 | **Dijital izolatör U30** | Analog Devices **ADuM1201** (ARZ veya BRZ), 2 kanal (1 ileri / 1 geri), 2500 Vrms, 2,7–5,5 V her iki taraf | SOIC-8 dar (`Package_SO:SOIC-8_3.9x4.9mm_P1.27mm`) | 1 | 0 | 1 | 2 | USB-B UART izolasyonu. CJMCU-1201 modülünden sökülecek (Motorobit, ~156 TL, stok 10+). Takmadan önce masada dene; ucuz modüllerde orijinal olmayan çip olabilir. |
| 20 | **Direnç R161** | 6,8 MΩ **%1** (ör. Walsin WR08W6804FGL) | 0805 | 1 | 0 | 1 | 5 | TLV1811 pozitif histerezis (~97 mV). |
| 21 | **Direnç R167** | 15 kΩ **%1** (ör. Royalohm 0805S8F1502T5E; 85 °C worst-case POR istenirse 14 kΩ %1) | 0805 | 1 | 0 | 1 | 5 | TLV1811 IN− ratiometrik referans alt direnci (R166 47K %0,1 ile +798 mV). |
| 22 | **PTC F6, F8** | Fuzetec **FSMD050-24-1206R**, 0,5 A tutma, 1 A açma, 24 V (paralel çift) | 1206 | 2 | var | 0 | 2 | USB-A şarj GND dönüşü (J6.13/15), GND loop koruması (24.12). Elde var (kullanıcı); 2 adet olduğunu teyit et. |
| 23 | **PTC F7** | Fuzetec **FSMD010-1206-R**, 0,1 A tutma, 60 V (F3 ile aynı) | 1206 | 2 | var | 0 | 2 | F3 BNC + **F7** DS18B20 GND dönüşü (J6.16, 24.12). Elde var (kullanıcı); 2 adet olduğunu teyit et. |
| 24 | **N-MOSFET Q7** | IRLML6344TRPBF | SOT-23 | 7 | 6 | 1 | 3 | Q1, Q2, Q4–Q8; Q7 FAN3 sürücüsü (25.12). |
| 25 | **Konnektör J5** | Molex PicoBlade **53047-0210**, 2 pin, dikey | 1,25 mm | 1 | 0 | 1 | 2 | FAN3. Fan kablosu için karşı yuva (51021-0200) ve krimp uçları da al. |

Not: v4.2'de kullanılan **R88 (150K %0,1)**, **R158 (511K %1)**, **R89 (100R)**, **C103 (100 nF X7R)** ve **C104 (100 pF NP0)** eldeki stokta mevcuttur (C103 ile toplam 100 nF 26 adet, elde 27). 4,7 kΩ artık R88/R155'te kullanılmıyor (BOM 8 adet, elde 10).

## Teyit edilecekler (alım gerekmeyebilir)

| Parça | Ne teyit edilecek | Değilse |
|---|---|---|
| R151 11 kΩ (eldeki R98 "11K") | %1 tolerans (TPSI3052 datasheet şartı). Poşet etiketi veya fatura. | 11 kΩ %1 0805 al (1 gerekli, 3 öner). |
| Eldeki 100 kΩ 0805 (8 adet) | Şemadaki 5 adet 100K'ya (R23, R62, R66, R112, R153) yetiyor; ek alım yok. | — |
| K3 HLS-14F2L-DC12V-C ve R18/R19 VMS-R020-1.0-U | Alındı mı? Eldeki stok dosyasında yalnızca eski HF115F ve VMS-R100 var. | K3 1 adet, VMS-R020 2 adet al. |
| 511 kΩ (R14, R63, R158) ve 100 pF (C53, C104) | Stok dosyasında 511K 2 adet, 100 pF 1 adet var; şemada 3 ve 2 gerekiyor. R158/C104 için ayrı parça var mı (delikli plaketteki değil)? | 511K %1 0805 1 adet, 100 pF NP0 0805 1 adet al (2'şer öner). |
| Eldeki 100 nF X7R 0805 | C20/C49 için **50 V** olmalı (/20V hattı). Poşet etiketi. | 100 nF 50 V X7R 0805 al (2 gerekli, 5 öner). |
| Eldeki 1 µF X7R ve 100 nF X7R 0805 | C8/C10 için **≥ 25 V** olmalı (+12V hattı). | 1 µF 25 V X7R ve 100 nF 25 V X7R 0805 al (1'er gerekli, 3'er öner). |
| Eldeki 22 µF 0805 (4 adet) | C23/C24 için **≥ 16 V X5R** olmalı (+5V buck çıkışı). 0805 22 µF'ların çoğu 6,3/10 V. | 22 µF 16 V X5R 0805 al (2 gerekli, 4 öner). |
| Eldeki 100 µF elektrolitik (C15) | **≥ 16 V** olmalı (+5V). | 100 µF 16 V, Ø6,3 mm, 2,5 mm bacak aralığı al. |

## Artık kullanılmayan eldeki parçalar

- 100 µF 50 V CP_Elec_8x10 (eski C3)
- 10A10 (eski D1)
- 15 A 5x20 cam sigorta ve Keystone 3512 klips (eski F2)
- TLP222A, MCP6541, 74LVC1G08, BAT54S (eski koruma devresi)
- %0,1 dirençler: 100K, 10K, 1K, 100R (150K %0,1 artık R88'de kullanılıyor)
- 1,5 M; 270R
