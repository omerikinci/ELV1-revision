# ELV1 revision — satın alma listesi

Tarih: 2026-12-05, 2026-12-09'da güncellendi (TVS'ler, SWD dirençleri, kondansatör gerilimleri, USB-B UART izolasyonu); 2026-12-10'da 6N137 yerine ADuM1201.

- Kart tek seferde üretilecek, prototip yok. Bu yüzden ucuz pasiflerden yedek alınması önerilir; yedek önerisi "Önerilen" sütununda.
- **Adetler nasıl çıkarıldı:**
  - Şema netlistinden alınan BOM, `hardware/ELV1-koruma-v2/girdi/stok-elde-olan-parcalar.txt` dosyasındaki eldeki parçalarla karşılaştırıldı.
  - Bu dosya güncel değilse adetler yanlış çıkar; almadan önce bir kez kontrol et.
- Öncelik Özdisan. Bağlantısı verilen parçaların stoğu 05.12.2026'da görüldü; bağlantısı olmayanlar standart pasif, herhangi bir üreticiden alınabilir.

## Alınacaklar

| # | Parça | Özellik | Kılıf | Gerekli | Elde | Eksik | Önerilen | Kullanıldığı yer / not |
|---|---|---|---|---|---|---|---|---|
| 1 | **Sigorta F5** | Littelfuse **0476015.MRSN**, 15 A, 125 VDC, 300 A DC kesme, hızlı, seramik | 2410 SMD (NANO2 451/453 ped yerleşimi) | 1 | 0 | 1 | 2 | DUT girişi. Özdisan: https://www.ozdisan.com/p/sigortalar-849/littelfuse-0476015-mrsn-668909 (145,45 TRY). Aynı fiyattaki 0476015.MR da olur. |
| 2 | **Optokuplör U29** | Sharp PC817C (PC817X3NSZ9F), CTR %200–400 | DIP-4 | 1 | 0 | 1 | 2 | Ters polarite algılama. Özdisan: https://www.ozdisan.com/p/transistor-ve-fotovoltaik-cikisli-optokuplorler-189/sharp-pc817c-pc817x3nsz9f-34836 |
| 3 | **TVS D24** | SMBJ51CA (Hottech SMBJ51CA-HT), çift yönlü, 600 W | SMB | 1 | 0 | 1 | 2 | DUT X düğümü. Özdisan'da SMBJ51CA ara (stoğu bu turda kontrol edilmedi). |
| 4 | **Schottky D1** | SK56 (Hottech SK56-HT), 5 A 60 V | SMC | 1 | 0 | 1 | 2 | J1 yardımcı besleme ters polarite. |
| 5 | **Elektrolitik C3** | 470 µF **50 V**, 105 °C | Radyal Ø10 veya Ø12,5 mm, **5 mm bacak aralığı** | 1 | 0 | 1 | 1 | /20V, güç kesintisinde kapatma süresi. Yükseklik ≤ 25 mm. |
| 6 | **Direnç R136** | 5,1 kΩ **≥ 0,5 W**: Viking **PWR06FTEQ5101A** (0,75 W, %1, AEC-Q200) | 1206 | 1 | 0 | 1 | 5 | BNC çıkışı. Eldeki normal 5,1K 1206 0,25 W, yetersiz (40 V'ta kısa devrede 0,31 W). Özdisan stok 1.420, en az 5 adet (10.12.2026): https://www.ozdisan.com/p/smt-smd-ve-cip-direncler-194/viking-pwr06fteq5101a-1566803 . Yedek: Royalohm HP06W2F5101T5E (0,5 W, stok 140, en az 10). |
| 7 | **Direnç** | 47 kΩ **%0,1** | 0805 | 4 | 3 | 1 | 2 | R103/R118/R156/R160 bölücüler ve ön test. |
| 8 | **Direnç** | 1 kΩ %1 | 0805 | 20 | 14 | 6 | 10 | Yeni: R105, R162 (ADC seri), R163 (3,3 V boşaltma), R43 (100R → 1K, röle gate). |
| 9 | **Direnç** | 220 kΩ %1 | 0805 | 3 | 2 | 1 | 5 | R150 (TPSI3052 EN pull-down). |
| 10 | **Kondansatör** | 10 nF X7R ≥ 25 V | 0805 | 2 | 0 | 2 | 10 | C40 (PA3), C82 (PA4). |
| 11 | **Kondansatör** | 10 µF **50 V** X5R/X7R | 1206 | 3 | 0 | 3 | 5 | C16/C45/C100 (/20V). Eldeki 10 µF 0805'ler 50 V değil. |
| 12 | **Kondansatör** | 22 µF **25 V** X5R | 1206 | 2 | 0 | 2 | 4 | C51/C52 (+12 V). |
| 13 | **Diyot** | 1N4148W (ör. Diodes 1N4148W-7-F) | SOD-123 | 6 | 1 | 5 | 10 | D23, D25, D27, D28, D29, D34 (D28/D34 fan TACH). Özdisan: https://www.ozdisan.com/p/dogrultucu-diyotlar-389/diodes-1n4148w-7-f-609850 |
| 14 | **Diyot** | SS14, 1 A 40 V Schottky | SMA | 7 | 6 | 1 | 3 | — |
| 15 | **TVS D31** | Vishay **SMBJ24A-E3/52**, tek yönlü, 600 W, IR 1 µA | SMB | 1 | 0 | 1 | 2 | /20V, buck girişleri (TPS54302 mutlak sınır 30 V). Özdisan stok 3.777 (08.12.2026). LRS-50-24'ü 24,0 V'ta tut; VBR en az 26,7 V. |
| 16 | **TVS D32** | Vishay **SMBJ5.0A-E3/52**, tek yönlü, 600 W | SMB | 1 | 0 | 1 | 2 | +5V, AP2112 ve 3,3 V hattını U6 arızasına karşı korur. Özdisan stok 6.292 (08.12.2026). Hottech SMBJ5.0A-HT stokta yok. 5 V'ta ~800 µA sızıntı normal. |
| 17 | **TVS D33** | Hottech **SMBJ15A-HT**, tek yönlü, 600 W | SMB | 1 | 0 | 1 | 2 | +12V (röle, fan, op-amp). Özdisan stok 9.194 (08.12.2026). Alternatif Panjit P6SMBJ15AS. |
| 18 | **Direnç** | 10 kΩ %1 | 0805 | 20 | 18 | 2 | 10 | Yeni: R164 (SWDIO pull-up), R165 (SWCLK pull-down). |
| 19 | **Dijital izolatör U30** | Analog Devices **ADuM1201** (ARZ veya BRZ), 2 kanal (1 ileri / 1 geri), 2500 Vrms, 2,7–5,5 V her iki taraf | SOIC-8 dar (`Package_SO:SOIC-8_3.9x4.9mm_P1.27mm`) | 1 | 0 | 1 | 2 | USB-B UART izolasyonu. CJMCU-1201 modülünden sökülecek (Motorobit, ~156 TL, stok 10+). Takmadan önce masada dene; ucuz modüllerde orijinal olmayan çip olabilir. |

Not: 4,7 kΩ için BOM 10 adet istiyor, elde 8 normal + 1 adet %1 + 1 adet %0,1 var; toplam 10 yeterli, alım gerekmez. Yedek istersen 5 adet ekle. 100 nF için BOM 25, elde 27; alım gerekmez.

## Teyit edilecekler (alım gerekmeyebilir)

| Parça | Ne teyit edilecek | Değilse |
|---|---|---|
| R151 11 kΩ (eldeki R98 "11K") | %1 tolerans (TPSI3052 datasheet şartı). Poşet etiketi veya fatura. | 11 kΩ %1 0805 al (1 gerekli, 3 öner). |
| Eldeki 100 kΩ 0805 (8 adet) | R161 dahil tüm 100K'lara yetiyor; ek alım yok. | — |
| Eldeki 100 nF X7R 0805 | C20/C49 için **50 V** olmalı (/20V hattı). Poşet etiketi. | 100 nF 50 V X7R 0805 al (2 gerekli, 5 öner). |
| Eldeki 1 µF X7R ve 100 nF X7R 0805 | C8/C10 için **≥ 25 V** olmalı (+12V hattı). | 1 µF 25 V X7R ve 100 nF 25 V X7R 0805 al (1'er gerekli, 3'er öner). |
| Eldeki 22 µF 0805 (4 adet) | C23/C24 için **≥ 16 V X5R** olmalı (+5V buck çıkışı). 0805 22 µF'ların çoğu 6,3/10 V. | 22 µF 16 V X5R 0805 al (2 gerekli, 4 öner). |
| Eldeki 100 µF elektrolitik (C15) | **≥ 16 V** olmalı (+5V). | 100 µF 16 V, Ø6,3 mm, 2,5 mm bacak aralığı al. |

## Artık kullanılmayan eldeki parçalar

- 100 µF 50 V CP_Elec_8x10 (eski C3)
- 10A10 (eski D1)
- 15 A 5x20 cam sigorta ve Keystone 3512 klips (eski F2)
- TLP222A, MCP6541, 74LVC1G08, BAT54S (eski koruma devresi)
- %0,1 dirençler: 100K, 150K, 10K, 1K, 100R
- 1,5 M; 270R
