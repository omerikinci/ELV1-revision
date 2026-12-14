# ELV1 revision — açık sorunlar

Son güncelleme: 2026-12-10. Koruma bloğu incelemesinden (Gemini 4 Neon + Claude) kalanlar ve daha eski açık maddeler.
Çözülen maddeyi bu listeden silip altta "Kapananlar" bölümüne taşı.
Şu an şemaya odaklanılıyor. PCB daha sonra baştan çizilecek; PCB maddeleri o zamana kadar bekler.

## 1. Satın alma / teyit

- Tam liste: [SATIN-ALMA-LISTESI.md](SATIN-ALMA-LISTESI.md). Eksikler, BOM eldeki parça listesiyle karşılaştırılarak bulundu.
- **R151 11K:** TPSI3052 datasheet'i %1 istiyor. Eldeki R98 "11K" toleranssız kayıtlı; poşet veya faturadan %1 olduğunu teyit et.
- Diğer koruma dirençlerinde tolerans önemli değil (%5 da çalışır). Şemada sadece bölücüler %0,1 işaretli: R103/R104, R118/R119, R156/R157, R160.
- 5.1K R136 değerinin kendisi kullanıcı kararıyla ertelendi. Gücü 0,5 W'a çıkarıldı.
- **PC817C:** 0,1 mA'deki düşük CTR ilk kartta ölçülecek. Kart tek seferde üretilecek, ayrı bir prototip yok.

- **Şönt 0,02 Ω'a indi, akım ayar ölçeği 2,5 kat büyüdü (karar bekliyor):** U4 şönt gerilimini V_set'e eşitler, yani I_kanal = V_set / R_şönt. R2 22K / R4 2,2K ile DAC tam skalası ~300 mV: eskiden 6 A/kanal, şimdi **~15 A/kanal (toplam ~30 A)**. DAC hatası ya da yanlış kod 10 A sınırının çok üstüne çıkarabilir, ayar çözünürlüğü de 1,5 → 3,7 mA/LSB olur.
  - **R4 → 820R %1:** ~119 mV, 5,9 A/kanal (eski ölçeğe en yakın). Stokta yok.
  - **R4 → 1K** (stokta 14 adet var): ~143 mV, 7,2 A/kanal (toplam 14,3 A).
  - Hangisi seçilirse firmware rehberindeki "Akım setpoint'i" bölümü yeni orana göre düzeltilecek.

## 2. PCB'ye geçince

- **F5 footprint:** `Fuse:Fuse_Littelfuse-NANO2-451_453` (476 datasheet ped yerleşimiyle aynı: 1,96 × 3,15 mm ped, merkezler ±2,455 mm). 10 A'de payı az (%25 düşüm ile 11,25 A; 60 °C'de ~10,7 A), pedlere geniş bakır ver.
- **U27/U28 footprint:** `libraries/footprints/TO220horizontalTabDownNoScrewHole.pretty/Untitled.kicad_mod` düzeltildi.
  - Tab altına custom ped eklendi (pad 2, F.Cu / F.Mask / F.Paste). 3,5 mm vida deliği çevresinde 2,25 mm boşluk var.
  - Tekrarlanan pad 1/3 silindi.
  - Footprint tipi through_hole yapıldı.
  - Eski PCB'deki kopyalar (ör. U10) eski hâliyle kalıyor; PCB baştan çizilince yeniden yüklenmeli.
- **Montaj:** orta bacak (drain) kesilir, drain akımı tab pedinden geçer. Büyük tab için sıcak hava veya ön ısıtma gerekir.
- **U27/U28 bakırı:** 10 A'de MOSFET başına ~0,4–0,5 W (sıcak R(on) ~4,5–5 mΩ). Kasa içi 150 W yük soğutucusu yüzünden 40–50 °C olabilir; her tab pedine iki katmanda geniş bakır ve ısıl via ver. U28 tab'ı K3 COM, U27 tab'ı VCC LINE netinde; iki bakır alanı ayrı.
- **GND bölgeleri:** şemada tek GND kalacak. 10 A dönüş yolu (J11, şöntler, D24) MCU, ADC ve buck'ların GND bakırının içinden geçmesin; bölgeler tek noktadan veya kesintisiz GND katmanıyla birleşsin. Mümkünse 4 katman.
- **K3 bobin halkası:** K3 bobini, D23, D8 ve Q8 aynı yerde, halka kısa ve dar.
- **USB izolasyon bölgesi:** USB_GND tarafı (U15, U12, Y1, C39/C41/C42/C44/C58, R50/R52, C101, U30'un 1–4 numaralı ayakları) ayrı bölgede. Kart GND'si ile arasında, U30'un altı dahil, bakır yok; boşluk en az 2 mm. U30'un iki ayak sırası arası (~4 mm) bariyerin kendisi.
- **TVS yerleşimi:** D31 (SMBJ24A) şemada U6 girişindeki /20V rayında çizili ama PCB'de F1/C3'ün hemen yanına konacak. D32 (SMBJ5.0A) AP2112 (U3) girişine, D33 (SMBJ15A) +12V buck (U17) çıkışına yakın.

## 3. İsteğe bağlı iyileştirmeler

- R88/R155 (4,7K) 1206'ya geçebilir. −40 V'ta her biri 77 mW harcıyor; biri kısa devre olursa diğeri 0,31 W'a çıkar.
- Opto ters algılamada kör bölge (~−1,5 … −2/−3 V) tasarım gereği kabul edildi. Firmware bunu negatif şönt akımıyla yakalar.
- D27 1N4148W kalacak. Schottky'nin sıcaktaki sızıntısı R150 220K üzerinden EN'i yanlışlıkla "1" yapabilir.

## 3b. Test kartında yapılacaklar / sonuçlar

- **10 A dayanım (08.12.2026, delikli plaket, IRFB4110 çifti + HF115F):** 82 dk kesintisiz, ısıl denge ~20–30 dk. Gerilim kaybı koruması iki gerçek kaynak kesintisinde doğru kapattı. Akım ölçümünde Pico TA018 kullanıldı (DC ±%2 + 20 mA; sıfır histerezisi için çeneyi aç-kapa yapıp sıfırla).
- **10 A dayanım 2 (09.12.2026, aynı kart):** 77,6 dk kesintisiz, gerçek akım ~10,5 A (eski ELV1 ayarı hedefin ~%5 üstünde). Prob sıfırı test boyunca sabitti; yükün kendi kayması 78 dk'da −0,13 A (−%1,3). Butonla 10,25 A altında kapatma temiz: akım tek örnekte (<0,33 s) sıfıra indi, tepe yok. Gerilim kaybı: düşük akımda (≤~1,3 A) kablo çekildi, kart MOSFET'leri kendisi kapattı. Kapanma süresi bu örnekleme hızıyla ölçülemedi.
- **Yapılmadı: yüksek gerilimde akım altında kesme.** ~40 V ve 3–3,5 A'de butonla kapat, kart girişindeki sıçramayı skopta tek seferlik tetiklemeyle yakala, D24 (SMBJ51CA, VBR en az ~56,7 V) ve MOSFET sınırıyla karşılaştır.
- **Yapılmadı: sıcak iletim kayıpları.** 10 A dengede her MOSFET'in Vds'i (40–65 mV beklenir), röle kontak gerilimi ve tab sıcaklığı. U27/U28 bakır alanı bu değerlerle boyutlanacak.
- **İlk açılışta: USB izolasyonu.** Kart kapalıyken USB_GND ile GND arası (C101 uçları arasında değil; ör. U30 pin 4 ile pin 5) direnç > 10 MΩ olmalı. PC bağlıyken ve değilken USART1 haberleşmesi; PC bağlı değilken PB7 high.
- **Yapılmadı: röle sıralaması skopla.** Açılışta önce röle sonra akım; kapanışta önce akım sonra röle (K3 hiç akım altında anahtarlanmamalı).
- İsteğe bağlı: 10 A'de 200–500 açma-kapama döngüsü (firmware test modu gerekir).

## 4. Eski açık maddeler (koruma bloğu dışı)

- Firmware rehberinin koruma dışı bölümleri (fan, arayüz, bellek, USB izolasyonu) bu turda netliste karşı yeniden kontrol edilmedi.

## Kapananlar (2026-12-10)

- **ESP32 footprint** `MODULE_ESP32-C3_SUPERMINI_TH`: 16 delik 0,84 → 1,0 mm, ped 1,348 → 1,7 mm. Hem kütüphane dosyası hem PCB'deki U1 kopyası değişti; ped yerleri aynı. DRC sayısı değişmedi (813 / 307 bağlanmamış, önceki hâliyle aynı).
- **Fan TACH seri diyotları** kullanıcı tarafından eklendi: D28 (FAN1, katot J2.1, anot R76/R79) ve D34 (FAN2, katot J3.1, anot R75/R74), 1N4148W. Fan kapalıyken 12 V PB4/PB5'e ulaşmaz; TACH "0" seviyesi ~0,6 V.
- **D1** Description: SK56-HT, "DIODE SCHOTTKY 5A 60V DO214AB (SMC)".
- **U7/U8** TO-247 Edge Castellated footprint: kullanıcı kontrol etti, sorun yok.
- **SRV05-4 VP** (pin 5) bilerek boşta kalacak.
- **Mekanik rehber:** BNC bölümü J6/J11/F5/K3'e göre güncellendi; R136 Viking 0,75 W, panel BNC adayı KLS1-BNC015.
- **USB-B ayrı konnektör:** J6 FRONT PANEL 2 (JST PUD 2×8). J6.1 USB_VBUS, J6.3 D−, J6.5 D+, J6.7 USB_GND. J4.8/J4.9 yine GND. BNC hatları da J6'da (J6.2 gövde, J6.4 merkez).

## Kapananlar (2026-12-09)

USB-B UART izolasyonu (29.11 kararı şemaya eklendi):
- **U30 ADuM1201** dijital izolatör (SOIC-8). 10.12'de 2× 6N137S + Q9 + 5 direnç yerine konuldu; kart sadeleşti. Çip CJMCU-1201 modülünden sökülecek.
- Taraf 1 (pin 1–4): VDD1 = USB_VBUS, GND1 = USB_GND. Taraf 2 (pin 5–8): VDD2 = +3,3 V, GND2 = GND. GND1 ile GND2 çipin içinde de ayrı.
- CH340G artık USB_VBUS'tan (5 V) çalışıyor; V3 yalnızca C58 100 nF ile USB_GND'ye. C41/C44/C39/C42, SRV05-4 GND'si USB tarafına geçti.
- PC → MCU: CH340G TXD → U30 VIB (3) → VOB (6) → R58 100R → PB7.
- MCU → PC: PB6 → R59 100R → U30 VIA (7) → VOA (2) → CH340G RXD.
- Çıkışlar push-pull, pull-up gerekmez. Bypass: C101 (taraf 1), C102 (taraf 2).
- J4 değişmedi (10.12'de geri alındı): pin 8 ve 9 kart GND'si. USB_VBUS / USB_GND için ayrı konnektör eklenecek.
- PWR_FLAG: USB_VBUS, USB_GND ve CH340G V3. ERC 17 → 17 (yeni ihlal yok). Çizim betiği: `.redraw/usb_isolation.py`.

Röle ve besleme incelemesinden (test kartında AMS1117 arızası sonrası, Gemini 4 Neon + Claude):
- K3 söndürme (D23 1N4148W + D8 MMSZ6V8) doğru yönde ve yeterli: Q8 drain tepesi ~20 V (sınır 30 V), D8 tepe ~0,24 W. Test kartı arızası büyük olasılıkla tek kaynak + AMS1117'nin 15 V mutlak sınırıydı; final kartta röle 12 V'u ayrı buck'tan geliyor.
- **D31 SMBJ24A-E3/52** /20V–GND (TPS54302 mutlak sınır 30 V, pay ~6 V idi).
- **D32 SMBJ5.0A-E3/52** +5V–GND (U6 arızasında 24 V'un AP2112'ye ve 3,3 V hattına geçmesini sınırlar).
- **D33 SMBJ15A-HT** +12V–GND.
- **R43** 100R → 1K (Q8 gate-drain kısa devresinde PB8 akımı ~18 mA → ~6 mA).
- **C100** 10 µF 50 V X5R, C16'nın yanına ikinci kondansatör.
- **SWD:** R164 10K SWDIO (PA13) pull-up, R165 10K SWCLK (PA14) pull-down.
- **Kondansatör gerilimleri:** C20/C49 100nF 50V X7R, C8 1uF 25V X7R, C10 100nF 25V X7R, C23/C24 22uF 16V X5R, C15 100uF 16V.
- +3,3V hattına TVS konmadı: uygun TVS'ler STM32'nin 4 V sınırının üstünde kırılıyor; korumayı D32 sağlıyor.

## Kapananlar (2026-12-05)

- **D28** kaldırıldı. POLARITY_OK, R89 100R üzerinden doğrudan opto kollektörüne bağlı; düşük seviye ~0,15 V.
- **R162 1K** PA3'e seri eklendi. C40 artık PA3 tarafında; BAS70-04 clamp LOAD VOLTAGE IN tarafında kaldı.
- **R105** 100R → 1K (ADS1115 AIN0, −40 V ters bağlantıda giriş akımını sınırlar).
- **R151** → "11K 1%".
- **R136** → "5.1K 0.5W".
- **C62** kaldırıldı (LOAD VOLTAGE IN'de tek 10nF C40).
- **K3** HF115F pin sırası datasheet'ten doğrulandı.
- **Güç kesintisinde güvenli kapanma:**
  - C82 100 nF → 10 nF (PA4 algılama gecikmesi ~1 ms → ~0,1 ms).
  - C3 100 µF → 470 µF 50 V (algılamadan sonra ~5–11 ms süre).
  - Firmware rehberine şunlar eklendi:
    - bölüm 6'ya güç kesintisi sırası (PA4 AWD2);
    - BOR notu;
    - mekanik rehbere C3 notu.
  - R163 1K boşaltma direnci +3,3 V–GND arasına eklendi. Kart kapalıyken J11'de DUT varsa D26 üzerinden gelen geri beslemede 3,3 V hattı 40 V'ta ~0,6 V'ta, 57 V'ta ~0,9 V'ta kalır; MCU çalışmaya başlamaz. Normal çalışmada maliyeti 3,3 mA (11 mW).
  - "STM32 her zaman enerjili + kapatma butonu" fikri güvenlik için gerekmedi (şebeke kesintisini çözmüyor). İleride kolaylık olarak değerlendirilebilir.
- **F5** → Littelfuse 0476015.MRSN (15 A, 125 VDC, 300 A DC kesme), footprint `Fuse:Fuse_Littelfuse-NANO2-451_453`. Özdisan'da daha ucuz uygun parça yok (stokta ≥58 VDC + DC kesme değerli 13–20 A tek seçenek 0476015).
- **Firmware rehberi** güncel şemaya göre yeniden yazıldı. Rehberde artık şunlar var:
  - Bölüm 1'de J11 / F5 / K3 / U27-U28 / U19 / U29 yapısı.
  - Bölüm 3'te Adım 0–3 kontrolleri.
  - U21 kanalları ve PGA: ±4,096 V; ±2,048 V 31 V'ta doyuyordu.
  - PA3 analog watchdog.
  - Gerilim kaybında Evet/Hayır (ESC) ayarı.
  - Negatif şönt akımı kesmesi.
  - Kalibrasyon ve prototip testleri.
