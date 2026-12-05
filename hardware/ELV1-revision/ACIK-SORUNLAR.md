# ELV1 revision — açık sorunlar

Son güncelleme: 2026-12-05. Koruma bloğu incelemesinden (Gemini 4 Neon + Claude) kalanlar ve daha eski açık maddeler.
Çözülen maddeyi bu listeden silip altta "Kapananlar" bölümüne taşı.
Şu an şemaya odaklanılıyor. PCB daha sonra baştan çizilecek; PCB maddeleri o zamana kadar bekler.

## 1. Satın alma / teyit

- Tam liste: [SATIN-ALMA-LISTESI.md](SATIN-ALMA-LISTESI.md). Eksikler, BOM eldeki parça listesiyle karşılaştırılarak bulundu.
- **R151 11K:** TPSI3052 datasheet'i %1 istiyor. Eldeki R98 "11K" toleranssız kayıtlı; poşet veya faturadan %1 olduğunu teyit et.
- Diğer koruma dirençlerinde tolerans önemli değil (%5 da çalışır). Şemada sadece bölücüler %0,1 işaretli: R103/R104, R118/R119, R156/R157, R160.
- 5.1K R136 değerinin kendisi kullanıcı kararıyla ertelendi. Gücü 0,5 W'a çıkarıldı.
- **PC817C:** 0,1 mA'deki düşük CTR ilk kartta ölçülecek. Kart tek seferde üretilecek, ayrı bir prototip yok.

## 2. PCB'ye geçince

- **F5 footprint:** `Fuse:Fuse_Littelfuse-NANO2-451_453` (476 datasheet ped yerleşimiyle aynı: 1,96 × 3,15 mm ped, merkezler ±2,455 mm). 10 A'de payı az (%25 düşüm ile 11,25 A; 60 °C'de ~10,7 A), pedlere geniş bakır ver.
- **U27/U28 footprint:** `libraries/footprints/TO220horizontalTabDownNoScrewHole.pretty/Untitled.kicad_mod` düzeltildi.
  - Tab altına custom ped eklendi (pad 2, F.Cu / F.Mask / F.Paste). 3,5 mm vida deliği çevresinde 2,25 mm boşluk var.
  - Tekrarlanan pad 1/3 silindi.
  - Footprint tipi through_hole yapıldı.
  - Eski PCB'deki kopyalar (ör. U10) eski hâliyle kalıyor; PCB baştan çizilince yeniden yüklenmeli.
- **Montaj:** orta bacak (drain) kesilir, drain akımı tab pedinden geçer. Büyük tab için sıcak hava veya ön ısıtma gerekir.

## 3. İsteğe bağlı iyileştirmeler

- R88/R155 (4,7K) 1206'ya geçebilir. −40 V'ta her biri 77 mW harcıyor; biri kısa devre olursa diğeri 0,31 W'a çıkar.
- Opto ters algılamada kör bölge (~−1,5 … −2/−3 V) tasarım gereği kabul edildi. Firmware bunu negatif şönt akımıyla yakalar.
- D27 1N4148W kalacak. Schottky'nin sıcaktaki sızıntısı R150 220K üzerinden EN'i yanlışlıkla "1" yapabilir.

## 4. Eski açık maddeler (koruma bloğu dışı)

- ESP32 footprint: delik 1,0 mm, ped 1,7 mm olmalı.
- Kondansatör gerilim değerleri: C20/C49 50 V, C8/C10 25 V, C23/C24 16 V, C15.
- C16'nın yanına ikinci 10 µF.
- D1 Description alanı.
- Fan TACH hatlarına seri diyot.
- TO-247 Edge Castellated footprint kontrolü (U7/U8) — kullanıcı bakacak.
- SWD: SWDIO 10K pull-up, SWCLK 10K pull-down (dahili pull kullanılmayacak kuralı).
- 6N137 izolasyonu — kullanıcı kararıyla ertelendi.
- Firmware rehberinin koruma dışı bölümleri (fan, arayüz, bellek, 6N137) bu turda netliste karşı yeniden kontrol edilmedi.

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
