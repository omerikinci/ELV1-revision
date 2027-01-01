# ELV1-koruma-v2 — DUT Koruma, Anahtarlama ve Ölçüm Katı Tasarım Raporu

**Tarih:** 02.12.2026  
**Kapsam:** `J6` (DUT XT60 girişi) ile yük MOSFET'lerinin drain hattı (`/VCC LINE`, `U7/U8 IRFP260N`) arasındaki koruma, fiziksel/elektronik anahtarlama ve gerilim ölçüm katı.  
**Hedef:** Mevcut ~62 parçalık (netlistte 65, IC dekuplajlarıyla 69 parça) bloğu ve ~38–43 parçalık önceki sadeleştirme önerisini daha da ileri götürerek, tüm güvenlik ve elektriksel gereksinimleri koruyup **37 parça** ile daha yüksek koruma kalitesi (gerçek ±60 V ön ölçüm dayanımı, çift yönlü TVS, düşük sızıntılı `BAS70-04` clamp, hızlı canlı ters polarite algılama) sağlamak.

---

## 1. Blok Şeması (Metin)

```text
                                     +12V
                                      │
                             ┌────────┴────────┐
                             │                 │
                           K1.A2             D4 (+, Anot)
                        HF115F 12V        MMSZ6V8-HT (6,8 V)
                             │                 │
                           K1.A1 ──┬── D5(A→K) ┘ (1N4148W)
                             │     │
                        PB8 ─┼─► Q3.G (IRLML6344)  [R21 10k → GND]
                   (/RELAY)  │   Q3.S → GND
                             │
                             ▼ (mekanik kontak)

J6.2 (/DUT +) ──┬──────────► K1.1 (NO) ──── K1.2 [Net-(U22-D)]
[J6.1 = GND]    │                              │
                │                              ├──► D20 (SMBJ36CA, çift yönlü 36V TVS) → GND
                │                              │
                │                              ├──► U22 (IRFB4110) D──S ──┬── S──D U10 (IRFB4110) ──► F2 (15A) ──► /VCC LINE (U7/U8 D)
                │                              │         G                │        G                                      │
                │                              │        R126              │       R99                                     │
                │                              │        22Ω               │       22Ω                                     ▼
                │                              │         └───────┬────────┼────────┘                                 R103 (47k 0,1%)
                │                              │                 │        │                                               │
                │                              │            /DUT GATE  /DUT SWITCH                                   /VLINE DIV ──► U21.AIN1
                │                              │              DRIVE      SOURCE                                      R104 (3,3k) ∥ C75 (22nF)
                │                              │                 │        │                                               │
                │                              │            ┌────┴────────┴────┐                                         GND
                │                              │            │  R118 100k (G-S) │
                │                              │            │                  │
                │                              │   U5 (TPSI3052, 3 kV izole)   │
                │                              │   • VDDH─[C88 1µF]─VDDM─[C89 4,7µF]─VSSS
                │                              │   • VDDP=+3.3V [C90 10µF→GND], VSSP=GND
                │                              │   • PXFR─[R98 11k]→GND (%40 duty)
                │                              │   • EN ◄── PB12 (/OUT CONTROL) [R96 100k→GND]
                │                              │
                │                              ├──► R54 (47k 0,1%) ──► /LOAD VOLTAGE ──► U21.AIN0 ve STM32 PA3
                │                              │                         ├── R55 (3,3k 0,1%) → GND
                │                              │                         ├── C40 (100nF) → GND
                │                              │                         └── D17 (BAS70-04: A→GND, K→+3.3V)
                │                              │
                │                              └──► U24.2 (PC817C LED K) ◄── U24.1 (LED A) ◄── D21 (1N4148W K←A) ◄── R87 (10k) ◄── GND
                │                                   U24.4 (Kolektör) ──► /POLARITY_OK (STM32 PB1, EXTI1, dahili pull-up)
                │                                   U24.3 (Emiter)   ──► GND
                │
                └──► K1 ÖNCESİ ÖN ÖLÇÜM (±60 V doğrudan pasif ağ, TLP222A yok):
                     ├── R48 (100k 0,1%) → GND  [boş J6 ofset sabitleme, ±60V'ta 36 mW]
                     └── R130 (150k 0,1%) ─ R121 (150k 0,1%) [= 300 kΩ] ──► /DUT PRE SENSE ──► U21.AIN2
                                                                              ├── R131 (10k 0,1%) → /ADS2 VDD
                                                                              ├── R132 (4,7k 0,1%) → GND
                                                                              └── C77 (22nF) → GND

+3.3V ──► FB5 (600Ω@100MHz) ──► /ADS2 VDD ──► U21 (ADS1115, 0x49: ADDR=/ADS2 VDD, AIN3=GND, ALERT/RDY=NC)
                                  └── C81 (100nF) → GND      [SCL/SDA → I2C2]
```

---

## 2. Gereksinim Karşılama Özeti ve Düğüm Koruma Sınırları

| Gereksinim | v2 Çözümü | Durum |
|---|---|---|
| DUT 1–30 V (1 V zorunlu, 0 V hedef) | `TPSI3052` + sırt sırta `IRFB4110` izole 15 V gate sürüşü sağlar; DUT geriliminden tamamen bağımsız, 0 V'ta bile tam iletim (`RDS(on)` toplam ≤ 9 mΩ). | **Karşılandı** |
| 10 A sürekli, 150–160 W | 2× `IRFB4110` (10 A'da toplam ≤ 90 mV düşüm, 0,90 W toplam kayıp @25 °C / ~1,35 W @100 °C), `K1` 16 A kontak, `F2` 15 A sigorta. | **Karşılandı** |
| ±60 V yanlış bağlantı (K1 açıkken hasarsız) | `K1` açıkken `/DUT +` yalnızca `K1.1`, `R48` (100 kΩ, 36 mW) ve `R130+R121` (300 kΩ, 6 mW/direnç) görür. Enerjiliyken `V_AIN2 = +0,41 V .. +1,68 V` (negatife inmez, PGA ±2,048 V'ta doymadan tam ±60 V ölçer!). Enerjisizken `AIN2` ESD akımı ≤ 42 µA (limit 10 mA'in %0,4'ü). `TLP222A`'nın 60 V sıfır-marjlı sınırı ve `R129` 22 kΩ 164 mW aşırı ısınması tamamen ortadan kalktı. | **Karşılandı** |
| Ters polarite (bağlanmadan önce + canlı ters takma) | K1 açıkken `AIN2` −60 V..+60 V aralığını 5,93 mV/LSB ile okuyup K1'in çekilmesini engeller. K1 kapalıyken canlı ters takmada `U24` (`PC817C`) + `D21` (`1N4148W`) + `R87` (`10 kΩ`) ≤ −2,7 V altında ~5–12 µs içinde `PB1 EXTI1` düşen kenar kesmesi üretir; ISR `PB12=LOW` ile `U10/U22`'yi toplam ~10–15 µs'de kapatır. | **Karşılandı** *(−2,7 V..0 V arası düşük gerilimli canlı ters takmada optokuplör eşiği altındadır; bu aralıkta `AIN2` + şönt ölçümü firmware tarafından kapatır — Bölüm 6'ya bkz.)* |
| Kısa devre olmuş yük MOSFET'inde çift yönlü 10 A kesme | `U22`/`U10` ortak source sırt sırta `IRFB4110` (`VDSS = 100 V`), `TPSI3052` ile `tHL_VDRV ≤ 3 µs`'de her iki yönde keser. | **Karşılandı** |
| Fiziksel ayırma (`K1` HF115F) | `K1` (12 V bobin) + `Q3` (`IRLML6344`) + `D4`/`D5` hızlı bırakma zener-diyot devresi korunur. | **Karşılandı** |
| `LOAD VOLTAGE` (K1 sonrası) | `R54`/`R55` (47k/3,3k %0,1) + `D17` (`BAS70-04`, sıcakta düşük sızıntı) + `C40` (100 nF) → `U21.AIN0` ve `STM32 PA3`. | **Karşılandı** |
| Yol kontrolü (`K1 → anahtar → F2`) | `AIN0` (`K1` sonrası) ile `AIN1` (`VLINE DIV`, `F2` sonrası) karşılaştırılır; `AIN3` (`F2 IN DIV`) gereksinim kararıyla kaldırıldı. | **Karşılandı** |
| Yardımcı besleme kaybı / reset güvenli kapalı | `R21` (10 kΩ) `Q3.G`'yi, `R96` (100 kΩ) `U5.EN`'yi, `R118` (100 kΩ) + `TPSI3052` aktif keep-off devresi `U10/U22` gate'lerini LOW'da tutar. `VDDP` kaybında `TPSI3052` ≤ 300 µs (tipik) zaman aşımıyla `VDRV`'yi LOW'a çeker; +12 V kaybında `K1` mekanik olarak bırakır. | **Karşılandı** |
| Parça sayısı hedefi (< 62; öneri ~38–43 altı) | **37 parça** (yeni `D20` TVS ve `C90` CVDDP dahil; mevcut netlist tabanında 65 → 35, şema dekuplajlarıyla 69 → 37). | **Karşılandı** |

### K1 Kapalıyken Korunacak Düğümler ve Sınırlar
`GEREKSINIMLER.md` gereği, K1 açıkken vs. kapalıyken hangi düğümlerin ne kadar gerilime dayanacağı aşağıda ayrı belirtilmiştir:
- **K1 açıkken (yanlış bağlantı modu — ±60 V sürekli dayanım):**
  - Gerilim gören düğümler: `/DUT +` (`K1.1`, `R48`, `R130`), `Net-(R121-Pad1)` (`R130–R121` arası), `/DUT PRE SENSE` (`R121`, `R131`, `R132`, `C77`, `U21.AIN2`).
  - `K1.2` (`Net-(U22-D)`) ve sonrasındaki tüm devre (`D20`, `U22`, `U10`, `U24`, `D21`, `R87`, `R54`, `D17`, `F2`, `U7/U8`) fiziksel olarak izoledir (0 V).
  - *(Not: `J5` BNC kolundaki `R136 = 5,1 kΩ 1206` kapsam dışıdır ancak `J6.2`'ye doğrudan bağlıdır; mekanik rehber bölüm 8'e göre BNC merkezi kısa devre edilirse `R136` ~36 V'ta 0,25 W sınırına ulaşır, açık devre BNC'de akım akmaz.)*
- **K1 kapalıyken (çalışma modu 1–30 V; canlı hata geçişleri):**
  - `Net-(U22-D)`: `D20` (`SMBJ36CA`, `VRWM = 36 V`, `VBR = 40,0–44,2 V`, `VC ≤ 58,1 V @ 10,4 A`) normal 1–30 V çalışmada iletime geçmez (sızıntı ≤ 1 µA). 10 A–30 A anahtarlama kesiminde kablo endüktansının oluşturduğu geçici sıçramaları `< 58 V`'ta bastırarak `U22` (`100 V`), `D21` (`75 V`) ve `R54` hattını korur.
  - **Önemli sınır:** K1 kapalıyken `±45..60 V` gibi sürekli yüksek akımlı (akü benzeri) bir kaynak canlı bağlanırsa `D20` (`SMBJ36CA`) 40–44 V üstünde kırılıma girer; 600 W (10/1000 µs) darbe sınıfındaki bu TVS, K1 açılana kadar geçen ~8 ms'de akım sınırsız bir 60 V kaynak altında termal hasar görebilir (kısa devre modunda bozulursa kaynak akımını çeker). Bu durum K1 kapalıyken çalışma aralığı (1–30 V) dışındadır; K1 kapalıyken 60 V sürekli dayanım istenirse Bölüm 9'daki alternatif TVS önerisine (`SMBJ48CA` veya `SMCJ36CA`) bakınız.
  - `/LOAD VOLTAGE`: `R54` (47 kΩ 0805) +60 V'ta 67,7 mW, −60 V'ta 75,6 mW harcar (< 125 mW). `D17` (`BAS70-04`) düğümü `[−0,41 V .. +3,60 V]` aralığında tutar; akım ≤ 1,27 mA (`BAS70-04` limiti 70 mA).
  - `U24`/`D21`/`R87` canlı ters polarite kolu: `D21` (`1N4148W`, `VRRM = 75 V`) normal polaritede +60 V'a kadar tam koruma sağlar. Canlı −30 V'ta `R87` (10 kΩ 0805) 79,2 mW (< 125 mW sürekli), `IF = 2,81 mA` (< 50 mA). Canlı −60 V'ta `R87` 338 mW harcar; ancak `PB1 EXTI1` → `PB8=LOW` ile K1 ≤ 8 ms içinde açıldığından darbe enerjisi 2,7 mJ ile sınırlıdır.
  - `/VCC LINE` (`U7/U8`, `R103/R104`): `U10/U22` kapalıyken `U22` ileri yönde, `U10` ters yönde 100 V'a kadar bloke eder; canlı ters polaritede `U10/U22` ~10–15 µs içinde keserek `U7/U8` gövde diyotlarını ve `F2` (15 A) sigortasını kurtarır. MCU kilitlenmesi + canlı ters takma çift arızasında `F2` son çaredir.

---

## 3. Datasheet Doğrulama Kaynakları

Aşağıdaki değerler resmi PDF datasheet'lerinden veya üretici veri özetlerinden doğrulanmıştır. Doğrudan PDF'ine erişilemeyen parçalar ve varsayımlar açıkça etiketlenmiştir.

| Parça | Kaynak ve Erişim Durumu | Doğrulanan Kritik Parametreler (Sayfa / Tablo) |
|---|---|---|
| **TPSI3052DWZR** (TI) | Resmi PDF doğrudan okundu (`SLVSGS3B`, Ağu 2023) | `VDDP` 3,0–5,5 V, `CVDDP` 0,22–20 µF, `CDIV1` 0,004–15 µF, `CDIV2` 0,012–40 µF (s.4, Sec 6.3); `VVDDH` 13,9–16,2 V, `VVDDH_UV_F` max 10,9 V, `IQ_VDDH` 45 µA, `RDSON_VDRV` 2,5 Ω / 1,7 Ω (s.7, Sec 6.9); `IVDRV_PEAK` 1,5 A / 3 A, `VIH_EN` 0,7×VDDP (s.8); `tLH_VDRV` 4,5 µs max, `tHL_VDRV` 3 µs max (s.10, Sec 6.10); `tHL_VDRV_PD` 300 µs tip. (s.11); aktif keep-off `< 2 V` (s.17, Sec 8.3.3); `RPXFR = 11 kΩ` → %40 duty (s.20, Table 8-1); `CDIV2 ≥ 3×CDIV1` (s.26, Eq. 1–2). |
| **ADS1115IDGS** (TI) | Resmi PDF doğrudan okundu (`SBAS444E`, Ara 2024) | `AINx` abs max `GND−0,3 V .. VDD+0,3 V`, sürekli giriş akımı `±10 mA` (s.4, Sec 5.1); `Z_in` diff 4,9 MΩ / CM 6 MΩ @ ±2,048 V (s.5, Sec 5.5); `IVDD` max 300 µA (s.6); giriş koruma akım sınırlama direnci (s.29, Sec 9.1.3); kullanılmayan `AIN3` → GND, `ALERT/RDY` → boş bırakılabilir (s.29, Sec 9.1.4); `VDD` en az 0,1 µF dekuplaj (s.37, Sec 10.2, Fig. 10-1). |
| **STM32G071CBT6** (ST) | Resmi PDF doğrudan okundu (`DS12232 Rev 5`) | Pin 13 `PA2`, Pin 14 `PA3`, Pin 20 `PB1`, Pin 24 `PB12`, Pin 47 `PB8` (s.44–45, Table 12); `IINJ(PIN)` `FT_a` için −5 mA (s.56, Table 19); `VIL` max `0,3×VDD` (0,99 V @3,3 V), `VIH` min `0,7×VDD` (2,31 V), `RPU` 25–55 kΩ (tip 40 kΩ), `CIO` 5 pF (s.81, Table 51). |
| **BAS70-04** (Diodes Inc.) | Resmi PDF doğrudan okundu (`DS11007 Rev. 28-2`) | `VRRM = 70 V`, `IFM = 70 mA`, `PD = 200 mW` (s.2, Max Ratings); `VF` max 410 mV @ 1 mA / 1000 mV @ 15 mA, `IR` max **100 nA** @ 50 V, 25 °C (s.2, Elec. Char.); SOT-23 pin 1=A, pin 2=K, pin 3=COM (s.1). |
| **BAT54S** (Diodes Inc.) | Resmi PDF doğrudan okundu (`DS11005 Rev. 35-2`) | `VRRM = 30 V`, `IR` max 2,0 µA @ 25 V, 25 °C (s.2); yüksek sıcaklıkta (100 °C) ST/benzeri datasheet'lerde 100 µA'e ulaşan sızıntı (web özeti — bu nedenle v2'de kaldırıldı). |
| **MMSZ6V8** (Onsemi MMSZ5235B ref.) | Resmi PDF doğrudan okundu (`MMSZ5221BT1/D Rev. 17`) | `PD = 500 mW` (s.1, Max Ratings); 6,8 V ±5% (`6,46–7,14 V` @ `IZT = 20 mA`, s.3). *(Not: Stoktaki `MMSZ6V8-HT` Hottech varyantının kendi PDF'ine doğrudan erişilemedi; SOD-123 500 mW ve %5 tolerans standarttır, `IZT` 5 mA veya 20 mA olabilir — **üreticiye özel değer doğrulanmadı**.)* |
| **1N4148W** (Diodes Inc.) | `1N4148WS` (`DS30097`) PDF doğrudan okundu; `1N4148W` (SOD-123) web özetinden doğrulandı | `VRRM = 75 V` (`VRM = 100 V`), `IO = 150 mA`, `IFM = 300 mA`, `IFSM = 1 A @ 1 s`, `trr ≈ 4 ns` (`DS30097` s.2; SOD-123 `1N4148W` güç sınırı 400–500 mW, web özeti). |
| **IRFB4110PBF** (Infineon) | Resmi PDF'e curl erişimi engellendi; web datasheet özetinden doğrulandı | `VDSS = 100 V`, `RDS(on)` 3,7 mΩ tip / 4,5 mΩ max @ `VGS = 10 V`, `ID = 120 A` (kılıf), `Qg` 150 nC tip / 210 nC max @ `VGS = 10 V`, `VGS(th)` 2,0–4,0 V. *(VGS=15 V'taki ~285 nC değeri 10 V değerinden doğrusal ölçek tahmini — **doğrulanmadı**.)* |
| **IRFP260NPBF** (Infineon) | Web datasheet özetinden doğrulandı (arayüz/kapsam dışı) | `VDSS = 200 V`, `RDS(on)` max 40 mΩ, `ID = 50 A` @25 °C, `PD = 300 W`. |
| **IRLML6344TRPBF** (Infineon) | Web datasheet özetinden doğrulandı | `VDSS = 30 V`, `VGS = ±12 V`, `ID = 5 A` @25 °C, `RDS(on)` ≤ 29 mΩ @4,5 V / ≤ 37 mΩ @2,5 V, `VGS(th)` 0,5–1,1 V. |
| **HF115F/012-1ZS3** (Hongfa) | Web datasheet özetinden doğrulandı | 12 VDC bobin, `R_bobin = 360 Ω ±10%` (~400 mW, 33,3 mA), çekme ≤ 8,4 V, bırakma ≥ 1,2 V, kontak 16 A (24 VDC / 250 VAC dirençsel), çekme süresi ≤ 15 ms, bırakma süresi ≤ 8 ms. *(Bobin endüktansı datasheet'te verilmez — **doğrulanmadı**.)* |
| **TLP222A** (Toshiba) | Web datasheet özetinden doğrulandı (v2'de **kaldırıldı**) | `VOFF = 60 V` (abs max — ±60 V hedefinde %0 marj!), `RON` 1–2 Ω, `IFT` max 3 mA, `VF` 1,15–1,3 V, `tON` 0,8 ms tip / 2 ms max. |
| **PC817C / PC817X3NSZ9F** (Sharp) | Web datasheet özetinden doğrulandı (Özdisan'da stokta) | Rank C `CTR = 200%–400%` @ `IF = 5 mA, VCE = 5 V`, `IF_max = 50 mA`, `VR_max = 6 V`, `VF = 1,2 V` tip / `1,4 V` max, `VCEO = 80 V`, `tr = 4 µs` / `tf = 3 µs` tip (`RL = 100 Ω`), `Viso = 5 kVrms`. *(0,1 mA düşük akımdaki CTR düşümü için muhafazakâr %100 varsayımı yapılmıştır — **prototipte doğrulanacak**.)* |
| **SMBJ36CA** (Hottech/Littelfuse/Vishay) | Web datasheet özetinden doğrulandı (Özdisan'da stokta) | Çift yönlü 600 W (10/1000 µs) DO-214AA/SMB, `VRWM = 36,0 V`, `VBR = 40,0–44,2 V` @ 1 mA, `VC_max = 58,1 V` @ `IPP = 10,4 A`, `IR ≤ 1 µA` @ 36 V. |

---

## 4. Parça Bazında Görev, Değer ve Mühendislik Hesapları (37 Parça)

### A. Röle ve Bobin Sürücü (5 parça)
- **`K1` (`HF115F/012-1ZS3`, STOK):** Fiziksel ayırma rölesi. 12 V bobin, `360 Ω ±10%` (`324–396 Ω`). Nominal bobin akımı `12 V / 360 Ω = 33,3 mA` (en kötü −%10 direnç ve 12,6 V'ta `38,9 mA`), güç `400 mW`. Normalde akımsız açılır/kapanır; acil durumda son çaredir. Pin 3 (`NC`) boş bırakılır.
- **`Q3` (`IRLML6344TRPBF`, STOK):** Low-side bobin anahtarı. `VGS = 3,3 V` iken `RDS(on) < 37 mΩ`, `38,9 mA` akımda düşüm `< 1,5 mV`, güç `< 0,06 mW`. `PB8` doğrudan `Q3.G`'yi sürer (non-PWM, <1 Hz statik sürüş; `PB8` `OSPEEDR = LOW` ile ~50 Ω çıkış empedansı yeterli sönüm sağlar; mevcut `R20` 100 Ω kaldırıldı).
- **`R21` (`10K`, 0805, STOK):** `Q3.G–GND` pull-down. MCU reset / açılışta `PB8` Hi-Z iken `Q3`'ü kesin kapalı ve `K1`'i açık tutar. `PB8 = 3,3 V` iken kayıp `0,33 mA` (`1,1 mW`).
- **`D5` (`1N4148W`, SOD-123, STOK) + `D4` (`MMSZ6V8-HT`, SOD-123, STOK):** Hızlı bırakma (flyback + Zener) bastırma ağı. `Q3` kapandığında endüktif akım `K1.A1 → D5(A→K) → D4(K→A, 6,8 V Zener kırılımı) → +12V` yolundan akar:
  - En kötü durumda `Q3` drain tepe gerilimi (`+12V` +%5 = `12,6 V`, `D5 VF = 0,8 V`, `D4 VZ_max = 7,14 V`):
    `V_D(peak) = 12,6 + 0,8 + 7,14 = 20,54 V` (`IRLML6344 VDSS = 30 V` altında **9,46 V güvenli marj**).
  - `D4` tepe gücü: `7,14 V × 37 mA = 264 mW` (< 500 mW sürekli güç sınırı; üstelik yalnızca < 4 ms darbe).
  - Saf diyot yerine 6,8 V Zener kullanımı bobin boşalma gerilimini ~10 kat artırarak `K1` kontak bırakma süresini datasheet'in `≤ 8 ms` değerine yakın tutar ve DC ark aşınmasını azaltır.

### B. Seri Çift Yönlü Elektronik Anahtar ve İzole Sürücü (11 parça)
- **`U22`, `U10` (`IRFB4110PBF`, 2× STOK):** Ortak source (`/DUT SWITCH SOURCE`) sırt sırta bağlı N-kanal güç MOSFET'leri.
  - Bloklama: Kapalıyken `U22` ileri (+100 V'a kadar), `U10` ters (−100 V'a kadar) bloke eder; ±60 V hedefinde %40 gerilim payı vardır.
  - İletim @ 10 A sürekli: `RDS(on)_max = 4,5 mΩ` @25 °C → toplam `9,0 mΩ` → toplam gerilim düşümü **`90 mV`**, toplam kayıp **`0,90 W`** (MOSFET başı **`0,45 W`**). `TJ = 100 °C` sıcak durumda (~1,5× artış, `6,75 mΩ`) MOSFET başı `0,68 W` (toplam `1,35 W`, düşüm `135 mV`). 1 V DUT'ta bile kayıp < 0,14 V.
- **`U5` (`TPSI3052DWZR`, SOIC-8, STOK):** 3 kVrms izoleli, entegre 15 V sekonder beslemeli anahtar sürücüsü (3-kablo modu, `VDDP = +3.3V`). DUT geriliminden tamamen bağımsızdır (0 V'ta tam 15 V `VGS` üretir).
  - Kesme süresi: `tHL_VDRV ≤ 3,0 µs` (`EN` düşen kenardan `VDRV` %10'a).
  - Besleme kaybı koruması: `VDDP` düştüğünde zaman aşımıyla `tHL_VDRV_PD ≈ 300 µs` içinde `VDRV` LOW olur ve entegre aktif keep-off devresi `VDRV`'yi `< 2 V` altında tutar.
- **`C88` (`1uF 25V X7R`, 0805, STOK) ve `C89` (`4.7uF 25V X7R`, 1206, STOK):** `CDIV1` (`VDDH–VDDM`) ve `CDIV2` (`VDDM–VSSS`).
  - Oran: `n = C89 / C88 = 4,7 ≥ 3,0` (TPSI3052 Eq. 2 gereksinimi karşılanır).
  - Seri eşdeğer: `C_ser = (1 × 4,7) / 5,7 = 0,825 µF`. DC bias sonrası %50 düşüş varsayımıyla (`C_ser_eff ≈ 0,412 µF`) iki `IRFB4110` için `VGS = 15 V` toplam gate yükü `Q_tot ≈ 570 nC` (varsayım: `10 V` 210 nC max'tan ölçekli):
    `ΔV_VDDH ≈ 570 nC / 0,412 µF = 1,38 V`. `VDDH_min = 13,9 V` iken açılış anında `12,52 V`'a iner ve `VVDDH_UV_F_max = 10,9 V` üzerinde güvenli pay bırakır.
- **`C90` (`10uF X7R`, 0805, STOK):** `U5.VDDP–GND` dekuplaj kondansatörü (`CVDDP`, TPSI3052 Sec 6.3 aralığı `0,22–20 µF`, Sec 6.9 test koşulu `10 µF`).
- **`R98` (`11K`, 0805, STOK):** `U5.PXFR–GND` güç aktarım ayar direnci. Table 8-1 uyarınca %40 duty cycle seçer (`VDDP = 3,3 V` için yeterli şarj hızı ve ~1+ mA sekonder akım kapasitesi; 13,3% seçilseydi `R118` + `IQ` akımı marjı daralırdı).
- **`R99`, `R126` (`22R`, 2× 0805, STOK):** `U10` ve `U22` ayrı gate seri dirençleri. 1,5 A / 3 A sürücüyle iki paralel gate arasında VHF salınımını önler. Tepe açma akımı MOSFET başı `~15 V / (2×2,5 + 22) ≈ 0,55 A`, açma/kapama süresi `~0,5–1 µs` (statik anahtarlama için ideal).
- **`R118` (`100K`, 0805, STOK):** `/DUT GATE DRIVE` (`VDRV`) ile `/DUT SWITCH SOURCE` (`VSSS`) arasına tek ortak gate-source pull-down direnci (`R99` ve `R126` 22 Ω üzerinden her iki MOSFET gate'ini 100,022 kΩ ile source'a çeker; eski `R127` kaldırıldı).
  - `VDDH` üzerindeki statik yük: `15 V / 100 kΩ = 150 µA` + `IQ_VDDH = 45 µA` = **`195 µA`** (eski iki 100 kΩ paraleldeki `345 µA`'den %43 daha düşük yük!).
- **`R96` (`100K`, 0805, STOK):** `U5.EN–GND` pull-down. `PB12` (`/OUT CONTROL`) `U11` AND kapısı kaldırıldığı için doğrudan `U5.EN`'ye bağlanır; `R96`, MCU reset ve `VDDP` yükselişi sırasında `EN < VIL_EN` (`< 0,99 V`) koşulunu (TPSI3052 Fig. 8-7) garanti eder.

### C. Sigorta ve Geçici Aşırı Gerilim Koruması (2 parça)
- **`F2` (`15A FUSE`, STOK):** `U10.D` ile `/VCC LINE` arasında son çare akım koruması.
- **`D20` (`SMBJ36CA`, DO-214AA/SMB, YENİ — ÖZDİSAN):** `K1` sonrasında (`Net-(U22-D)` – `GND`) çift yönlü 600 W TVS diyot.
  - `K1` açıkken `±60 V` yanlış bağlantıdan tamamen izoledir (0 V).
  - `K1` kapalıyken normal `1–30 V` aralığında iletime geçmez (`VRWM = 36 V`, %20 pay, `IR ≤ 1 µA`).
  - `10 A`–`30 A` yük/kısa devre akımı `U10/U22` tarafından ~1–3 µs'de kesildiğinde DUT kablo endüktansının (`~2 µH`, `0,1–0,9 mJ`) oluşturacağı endüktif gerilim sıçramasını çift yönlü olarak `< 58,1 V`'ta bastırarak `U22` (`100 V`), `D21` (`75 V`) ve `R54` hattını korur.

### D. K1 Öncesi Ön Ölçüm — `DUT PRE SENSE` / `U21.AIN2` (6 parça, TLP222A'sız ±60 V Tam Dayanım)
- **Topoloji:** `J6.2 (/DUT +)` → `R48 (100K %0,1)` GND'ye; ayrıca `R130 (150K %0,1) + R121 (150K %0,1) = 300 kΩ` seri → `/DUT PRE SENSE` düğümünde `R131 (10K %0,1)` `/ADS2 VDD`'ye, `R132 (4,7K %0,1)` ve `C77 (22nF)` GND'ye → `U21.AIN2`.
- **Transfer fonksiyonu (`V_ADS2_VDD = 3,300 V`):**
  - Thevenin eşdeğeri: `R_th = 300k ∥ 10k ∥ 4,7k = 3,1636 kΩ`
  - Kazanç: `k = R_th / 300 kΩ = 0,010545 V/V`
  - Ofset (`V_DUT = 0 V`): `V_AIN2(0 V) = 3,300 × (3,1636 / 10) = 1,0440 V`
  - `V_AIN2 = 0,31636 × V_ADS2_VDD + 0,010545 × V_DUT`
  - Önemli noktalar (`PGA ±2,048 V`, `62,5 µV/LSB` → **`5,93 mV/LSB`** DUT çözünürlüğü):
    - `V_DUT = −60 V` → **`+0,4113 V`** (kesinlikle pozitif, `GND − 0,3 V` sınırından 0,71 V uzakta!)
    - `V_DUT = −30 V` → `+0,7276 V`
    - `V_DUT =  −1 V` → `+1,0334 V`
    - `V_DUT =   0 V` → `+1,0440 V`
    - `V_DUT =  +1 V` → `+1,0545 V`
    - `V_DUT = +30 V` → `+1,3603 V`
    - `V_DUT = +60 V` → **`+1,6767 V`** (`±2,048 V` PGA içinde, doymadan tam ±60 V okunur!)
- **Boş giriş (`J6` açık devre) davranışı:** `R48 = 100 kΩ` sayesinde açık uçta seri direnç `300k + 100k = 400 kΩ` olur → `V_AIN2(açık) = 1,0467 V` → görünen `V_DUT = +0,262 V` (`1,0 V` minimum DUT eşiğinden `0,74 V` aşağıda, yanlış DUT algılaması olmaz; açık `J6.2` uç gerilimi `+0,26 V` / `2,6 µA` zararsızdır).
- **±60 V'ta direnç güçleri (0805 sınırı 125 mW):**
  - `R48` (100 kΩ): `60² / 100k = 36,0 mW` (%28,8 yüklenme; 30 V'ta `9,0 mW`). Eski `R129` (22 kΩ, 164 mW) sorunu tamamen çözüldü!
  - `R130` ve `R121` (her biri 150 kΩ): direnç başına **`6,08 mW`** (en kötü −60 V'ta; %4,9 yüklenme; iki seri 0805 ile 300 V çalışma gerilimi payı).
- **Kart enerjisizken (`+3.3V = 0 V`) ±60 V dayanımı:**
  - `300 kΩ` üzerinden toplam akım `≤ 198,3 µA`. `ADS1115` dahili ESD diyodu ~0,5 V'ta kelepçe yaptığında `106,4 µA` `R132` (4,7 kΩ) üzerinden GND'ye, `50,0 µA` `R131` (10 kΩ) üzerinden `/ADS2 VDD`'ye akar; **`U21.AIN2` pinine giren akım yalnızca `42,0 µA` (`0,042 mA`)** olur (`ADS1115` Sec 5.1 & Sec 9.1.3 sürekli giriş akımı sınırı `±10 mA`'in **238 kat altında**!).
  - Kart kapalıyken `J6`'da bırakılan 12 V aküden çekilen akım: `12 V / (100k ∥ 300k) = 160 µA` (ihmal edilebilir; 2000 mAh akü için > 1,4 yıl).
- **RC filtresi (`C77 = 22nF`):** `R_th = 3,164 kΩ` ile `f_c = 2,29 kHz`, `τ = 69,6 µs`, `5τ = 348 µs` (`R107` 100 Ω gereksiz, kaldırıldı).

### E. Canlı Ters Polarite Algılayıcı — `K1.2 → PB1 EXTI1` (3 parça)
- **`U24` (`PC817C / PC817X3NSZ9F`, DIP-4, YENİ — ÖZDİSAN):** `K1` kapalıyken canlı ters polarite algılama optokuplörü (CTR %200–400).
  - Bağlantı: `GND → R87 (10k) → D21 (1N4148W, A→K) → U24.1 (LED A) → U24.2 (LED K) → Net-(U22-D) [K1.2]`. Çıkış: `U24.4 (C) → /POLARITY_OK (STM32 PB1)`, `U24.3 (E) → GND`.
  - `PB1` pull-up'ı: STM32G071 `PB1` dahili pull-up direnci (`RPU = 25–55 kΩ`, tipik `40 kΩ`, DS12232 Table 51 s.81) kullanılır (harici pull-up direnci gerektirmez; opsiyonel EMI notu Bölüm 8'de).
- **`D21` (`1N4148W`, SOD-123, STOK değeri / +1 ek adet):** `VRRM = 75 V` seri ters gerilim koruma diyodu. Normal polaritede (`+30 V` çalışma, `+60 V` arıza) `U24` LED'inin `VR_max = 6 V` sınırını korur (eski ELV1 hatası önlenir). `1N4148W` silisyum diyotun ters sızıntısı (`≤ 25 nA`) GaAs LED'inkinden düşük olduğu için ters gerilimin neredeyse tamamı `D21` üzerinde düşer.
- **`R87` (`10K %0,1`, 0805, STOK — eski U14'ten serbest kaldı):** LED akım sınırlama direnci.
  - Normal polarite (`0 V .. +30 V`): `IF = 0`, `U24` kapalı, `PB1 = HIGH` (`+3,3 V`). **0 V'ta yanlış tetikleme olmaz!**
  - Canlı ters polarite tetikleme eşiği (`VIL_max = 0,99 V`, en kötü `RPU_min = 25 kΩ` → `IC_req = 92 µA`):
    - Düşük akımda muhafazakâr `CTR = %100` varsayımıyla: `V_trig = −(1,75 + 0,092×10) = −2,67 V` (`RPU = 40 kΩ` tipik ile **`−2,33 V`**; `CTR = %200` ile **`−2,04 V`**).
  - Canlı `−12 V` ters takmada: `IF = (12 − 1,85) / 10k = 1,02 mA` → `IC ≥ 2,0 mA` (20× aşırı sürüm!) → `PB1` düşüşü **`~4–8 µs`** → EXTI1 ISR `PB12=LOW` (< 1 µs) → `TPSI3052` kesme (`≤ 3 µs`) → **toplam `U10/U22` kesme süresi ~10–15 µs**!
  - Güç hesabı: `−30 V` sürekli durumda bile `IF = 2,81 mA` (< 50 mA), `P(R87) = 79,2 mW` (< 125 mW 0805 sürekli sınır!). `−60 V` canlı arızada `IF = 5,81 mA`, `P = 338 mW` yalnızca K1 açılana kadar (≤ 8 ms → `2,7 mJ` darbe).

### F. Ana Gerilim Ölçümü — `LOAD VOLTAGE` / `U21.AIN0` + `STM32 PA3` (4 parça)
- **`R54` (`47K %0,1`, STOK) ve `R55` (`3.3K %0,1`, STOK):** Bölücü oranı `k = 3,3 / 50,3 = 0,065606` (mevcut firmware ölçeğiyle birebir aynı). `30,0 V`'ta `1,968 V`, `±2,048 V` PGA doyumu `31,22 V`, çözünürlük `0,953 mV/LSB`.
  - K1 kapalıyken ±60 V arızasında `R54` gücü: `+60 V`'ta `67,7 mW`, `−60 V`'ta `75,6 mW` (< 125 mW).
- **`D17` (`BAS70-04`, SOT-23-3, STOK — eski U14'ten taşındı):** Sıcakta aşırı sızıntı yapan `D2` (`BAT54S`, 100 °C'de ~100 µA → 308 mV / 4,7 V okuma hatası!) yerine `BAS70-04` (`IR ≤ 100 nA @ 50 V, 25 °C`; 85 °C tahmini ~0,25 µA → `< 0,8 mV` düğüm / `< 12 mV` DUT hatası). Pin 1 (`A`) → `GND`, Pin 2 (`K`) → `+3.3V`, Pin 3 (`COM`) → `/LOAD VOLTAGE`.
- **`C40` (`100nF X7R`, 0805, STOK):** Hem `U21.AIN0` hem `STM32 PA3` için tek ortak RC filtresi (`R_th = 3,084 kΩ` → `f_c = 516 Hz`, `τ = 308 µs`, `5τ = 1,54 ms`). `100 nF` kondansatör, `PA3` SAR örnekleme kapasitöründen (~5 pF) 20.000× büyük olduğundan `AIN0` okumasını bozmaz; eski `R119`, `R105`, `C74` kaldırıldı.

### G. Yol Kontrolü — `VLINE DIV` / `U21.AIN1` (3 parça)
- **`R103` (`47K %0,1`, STOK), `R104` (`3.3K %0,1`, STOK), `C75` (`22nF X7R`, STOK):** `/VCC LINE` (`F2` sonrası) gerilim bölücüsü ve filtresi (`k = 0,065606`, `f_c = 2,35 kHz`, `τ = 67,8 µs`). `R106` (100 Ω) `R_th = 3,084 kΩ` yanında gereksiz olduğu için kaldırıldı.

### H. `U21` ADS1115 #2 ve Analog Besleme (3 parça)
- **`U21` (`ADS1115IDGS`, TSSOP-10, STOK):** `ADDR` = `/ADS2 VDD` (I2C adresi `0x49`). Kullanılmayan `AIN3` (pin 7) `GND`'ye bağlanır, `ALERT/RDY` (pin 2) boş bırakılır (`ADS1115` Sec 9.1.4 s.29'a tam uyumlu; `R109` 10 kΩ kaldırıldı).
- **`FB5` (`600R 100MHz`, 0603, STOK) + `C81` (`100nF X7R`, 0805, STOK):** `+3.3V` → `/ADS2 VDD` filtresi. `U23` LED akımı (7,8 mA) artık bu hattan çekilmediği için toplam `/ADS2 VDD` yükü yalnızca `~0,53 mA` (`U21` ≤ 0,30 mA + `R131` 0,23 mA) sabit DC'dir; `ADS1115` Fig. 10-1 (s.37) gereği tek `100 nF` yeterli olup eski `C79` (10 µF) kaldırıldı.

---

## 5. Mevcut Blokla Parça-Parça Karşılaştırma Tablosu

*Sayım notu:* `mevcut-koruma-blogu-netlist.txt` dosyasında arayüz/kapsam dışı 4 parça (`J6`, `R136`, `U7`, `U8`) hariç **65 parça** yer alır; ayrıca mevcut şemada bu bloğun IC'lerine ait 4 dekuplaj kondansatörü (`C85`, `C86`, `C87`, `C90`) bulunur (toplam **69 parça**; `GEREKSINIMLER.md` ~62 parça olarak özetler). Aşağıdaki tablo tüm parçaları birebir eşleştirir.

| Alt Blok | Mevcut Parçalar | Mevcut Adet | v2 Parçalar | v2 Adet | Fark |
|---|---|---|---|---|---|
| **Röle & Sürücü** | K1, Q3, R20, R21, D4, D5 | 6 | K1, Q3, R21, D4, D5 | **5** | −1 (`R20` kaldırıldı) |
| **Seri Anahtar & Sürücü** | U5, U10, U22, R98, R99, R126, R118, R127, C88, C89, R92, R96, R97 *(+C87, C90)* | 13 *(15)* | U5, U10, U22, R98, R99, R126, R118, R96, C88, C89, C90 | **11** | −4 (`R127`, `R92`, `R97`, `C87` kaldırıldı) |
| **Polarite Komparatör + AND** | U14, U11, D17, R48, R87–R91, R93–R95, R120–R124 *(+C85, C86)* | 17 *(19)* | — *(aşağıda 3 parçalık opto ile karşılandı; `D17`, `R48`, `R87`, `R121` yeniden kullanıldı)* | **0** | −19 |
| **Canlı Ters Polarite Opto** | — | 0 | U24 (`PC817C`), D21 (`1N4148W`), R87 (`10K 0.1%`) | **3** | +3 *(2 yeni/ek tip)* |
| **K1 Öncesi Ön Ölçüm (AIN2)** | U23, R128, R129, R130, R131, R132, R107, C77 | 8 | R48 (`100K 0.1%`), R130, R121 (`150K 0.1%`), R131, R132, C77 | **6** | −2 (`U23`, `R128`, `R107` gitti; `R121` eklendi; `R129→R48`) |
| **Sigorta & TVS** | F2 | 1 | F2, D20 (`SMBJ36CA`) | **2** | +1 *(yeni TVS koruması)* |
| **LOAD VOLTAGE (AIN0+PA3)** | R54, R55, R119, D2, C40, R105, C74 | 7 | R54, R55, D17 (`BAS70-04`), C40 | **4** | −3 (`R119`, `R105`, `C74` gitti; `D2→D17`) |
| **F2 IN DIV (AIN3)** | R133, R134, R108, C78 | 4 | — (`AIN3 → GND`) | **0** | −4 |
| **VLINE DIV (AIN1)** | R103, R104, R106, C75 | 4 | R103, R104, C75 | **3** | −1 (`R106` kaldırıldı) |
| **ADS1115 #2 & Besleme** | U21, FB5, C79, C81, R109 | 5 | U21, FB5, C81 | **3** | −2 (`C79`, `R109` kaldırıldı) |
| **TOPLAM** | **65 netlist / 69 şema (~62 özet)** | **65 (69)** | **Tümü dahil (C90 + yeni D20 TVS dahil)** | **37** | **−28 (−32) / −%43 (−%46)** |

---

## 6. Kaldırılan Her İşlev / Parça İçin Ne Kaybedildiği

| Kaldırılan Parça / İşlev | Ne Kaybedildi? | Risk / Kabul Edilebilirlik Değerlendirmesi |
|---|---|---|
| **`U14` + `U11` donanım polarite kilidi (~19 parça)** | K1 kapalıyken canlı ters takmada MCU'dan tamamen bağımsız (donanımsal AND kapısı) kesme kalktı; yerine `U24` → `PB1 EXTI1` firmware kesmesi geldi. Ayrıca `U24` optokuplör `V_LED + V_D` nedeniyle ~0 V..−2,7 V arası çok düşük gerilimli canlı ters takmada tetiklenmez. | `GEREKSINIMLER.md` firmware kesmesini açıkça kabul eder. MCU kilitli + canlı ters takma çift arızasında `F2` son çaredir. −2,7 V..0 V aralığında akım düşük olup `AIN2` + şönt ölçümü kapatır. Ayrıca eski `MCP6541 → 74LVC1G08` yavaş kenar (`Δt/Δv`) ihlali tamamen yok edildi. |
| **`U23` (`TLP222A`) + `R128` (enerjisizken ön ölçüm ayırma)** | Kart kapalıyken `J6`'ya bırakılan bir DUT/aküden `75 kΩ` (`100k ∥ 300k`) üzerinden küçük bir sızıntı akımı akar (12 V'ta `160 µA`, 30 V'ta `400 µA`). Enerjisizken ±60 V uygulandığında `U21.AIN2` dahili ESD diyodundan `42 µA` akar. | `42 µA`, `ADS1115`'in `10 mA` sürekli sınırının %0,4'üdür (tamamen güvenli). Buna karşılık `TLP222A`'nın 60 V sıfır-marjlı bloklama riski ve `ADS2 VDD` ofset kayma hatası giderildi. |
| **`AIN3` (`F2 IN DIV`: `R133, R134, R108, C78`)** | Açılış yol testinde `AIN0 ≈ V_DUT` ama `AIN1 ≈ 0 V` olduğunda arızanın `U10/U22` açık kalması mı yoksa `F2` sigortasının atması mı olduğu yazılımla ayırt edilemez. | `GEREKSINIMLER.md` kararıyla kabul edildi; iki durumda da yük başlatılmaz ve kullanıcıya "Koruma yolu / F2 sigorta açık" uyarısı verilir. |
| **`R97` (`DUT SENSE` → `PA2`)** | `U5.EN` komutunun `PA2`'den donanımsal geri okuması kalktı. | `U11` kalktığı için `PB12` doğrudan `U5.EN`'yi sürer; fiziksel iletim zaten `AIN1` ve şöntlerle doğrulanır. `PA2` boşa çıkar. |
| **`R127` (2. 100 kΩ G-S pull-down)** | `U22` gate'i kendi ayrı 100 kΩ direnci yerine `R126` (22 Ω) + `R118` (100 kΩ) üzerinden `VSSS`'ye çekilir (`R126` açık devre olursa `U22` gate'i yüzer). | Tek PCB lehim hatası senaryosu dışında fonksiyonel kayıp yoktur; ayrıca `VDDH` statik yükü %43 azalır. |
| **`R20` (`Q3` gate 100 Ω), `R92` (`U5.EN` 100 Ω)** | MCU GPIO çıkışında seri akım sınırlama direnci kalktı (`Q3` veya `U5` içten kısa devre olursa GPIO pin koruması azalır). | `Q3` statik 33 mA, `U5.EN` yüksek empedans CMOS giriş (60 V dayanımlı) olduğundan normal çalışmada kayıp yoktur. |
| **`R119`, `R105`, `C74`, `R106`, `R107` (ikincil 100 Ω + 22 nF)** | `AIN0` ile `PA3` arasındaki ikincil 100 Ω/22 nF izolasyon katı ve diğer bölücülerdeki 100 Ω seri dirençler kalktı. | Bölücülerin kendi `R_th ≈ 3,1 kΩ` empedansı zaten akım sınırlama ve RC filtreleme sağlar; `C40 = 100 nF` ortak kondansatör `PA3` SAR darbesini tamamen yutar. |
| **`C79` (10 µF), `R109` (`ALERT/RDY` 10 kΩ), `C87` (100 nF)** | `/ADS2 VDD` bulk kapasitansı 10,1 µF'tan 0,1 µF'a düştü; `U21.ALERT/RDY` pull-up'ı kalktı; `U5.VDDP` tek `10 µF` ile dekuple edilir. | `TLP222A` kalktığı için `/ADS2 VDD` yükü 0,53 mA sabit DC'dir (`ADS1115` Fig. 10-1 uyumlu); `ALERT/RDY` kullanılmıyor (`ADS1115` Sec 9.1.4 uyumlu). |
| **Harici `PB1` pull-up direnci** | `U24` kolektörü harici 22 kΩ yerine STM32G071 `PB1` dahili pull-up'ı (`25–55 kΩ`) ile çekilir; reset anında GPIO init edilene kadar `PB1` yüzer ve EMI empedansı ~2× yüksektir. | Reset anında `K1` ve `U5` donanımsal pull-down ile kapalıdır; firmware `K1`'i çekmeden önce `PB1` pull-up'ını etkinleştirir ve `HIGH` olduğunu doğrular. |

---

## 7. Firmware Değişiklik Gereksinimleri (Pin Atamaları ve Akış)

### Pin ve Çevre Birimi Güncellemeleri
- **`PA2` (Pin 13, eski `DUT SENSE`):** Kullanılmıyor — serbest bırakılabilir (`Analog` modda bırak, güç tasarrufu).
- **`PB1` (Pin 20, `/POLARITY_OK`, `EXTI1`):** **ZORUNLU DEĞİŞİKLİK:** `GPIO_NOPULL` yerine **`GPIO_PULLUP`** etkinleştirilmeli! Tetikleme aynı kalır: **düşen kenar (`FALLING`) = canlı ters polarite arızası**.
- **`PB8` (Pin 47, `/RELAY CONTROL`):** Çıkış hızını **`GPIO_SPEED_FREQ_LOW`** yap (`R20` olmadığı için yumuşak kenar). Reset/init: `LOW`.
- **`PB12` (Pin 24, `/OUT CONTROL`):** Doğrudan `U5.EN`'yi sürer. Reset/init: `LOW`.
- **`PA3` (Pin 14, `/LOAD VOLTAGE`):** Değişmez (`k = 0,065606`).
- **`U21` ADS1115 (`0x49`):**
  - `AIN0` (`LOAD VOLTAGE`): Değişmez (`k = 0,065606`, `0,953 mV/LSB`).
  - `AIN1` (`VLINE DIV`): Değişmez (`k = 0,065606`, `0,953 mV/LSB`).
  - `AIN2` (`DUT PRE SENSE`): **ZORUNLU ÖLÇEK DEĞİŞİKLİĞİ:**
    - Eski: `V_AIN2 = 0,31305 × VDD + 0,02087 × V_DUT`
    - **Yeni:** `V_AIN2 = 0,31636 × VDD + 0,010545 × V_DUT` (`0 V ≈ 1,044 V`, `+30 V ≈ 1,360 V`, `−30 V ≈ 0,728 V`, `±60 V ≈ 0,411–1,677 V`, `5,93 mV/LSB`, boş `J6 ≈ +0,26 V`).
    - Boş giriş ve geçerli DUT eşiği: `V_DUT < +0,70 V` ise "DUT yok / çok düşük", `V_DUT < −0,20 V` ise "Ters polarite", `V_DUT > +30,5 V` ise "Aşırı gerilim" olarak sınıflandır; yalnızca `1,0 V ≤ V_DUT ≤ 30,0 V` iken `K1`'e izin ver.
  - `AIN3`: **Kaldırıldı** (`GND`'ye bağlı; tarama döngüsünden çıkar → ADS1115 tarama hızı %25 artar!).

### Açılış / Durdurma / Arıza Sırası Değişiklikleri
1. **Açılış (Init):**
   - `PB12 = LOW`, `PB8 = LOW`, `PC6 = HIGH`, `PA15 = LOW` ayarla.
   - `PB1`'i **`GPIO_MODE_IT_FALLING` + `GPIO_PULLUP`** olarak yapılandır; ≥ 100 µs bekle ve `PB1 == HIGH` olduğunu doğrula (`LOW` ise optokuplör/hat arızası kilitle).
   - `U5` (`TPSI3052`) sekonder `C88/C89` şarjı için güç geldikten sonra ≥ 10 ms bekle (3-kablo modunda `VDDP` varken otomatik şarj olur).
2. **Yük Başlatma:**
   - `K1` açıkken `U21.AIN2` ile yeni formülle `V_DUT` oku (`TLP222A` açma beklemesi artık gerekmez!). `1,0–30,0 V` ve yardımcı besleme sağlam ise kullanıcı komutuyla `PB8 = HIGH` (`K1` çek).
   - Kontak oturma süresi (~20 ms) sonrası `AIN0` (`LOAD VOLTAGE`) ile `V_DUT`'un `K1` arkasına geçtiğini ve `PB1 == HIGH` olduğunu doğrula.
   - `PC6 = HIGH`, `DAC = 0` iken `PB12 = HIGH` yap (`DUT SENSE` okuma adımı kaldırıldı). `TPSI3052` yerleşme süresi (~1 ms yeterli; prototipte ölç) bekle.
   - **Yol kontrolü (güncellendi):** `AIN1` (`VLINE DIV`) ile `AIN0` (`LOAD VOLTAGE`) değerlerini karşılaştır (`|V_AIN0 − V_AIN1| < eşik` ve `V_AIN1 > 0,8 V`). `AIN1 ≈ 0 V` kalıyorsa `PB12 = LOW`, `PB8 = LOW` yap ve **"Koruma anahtarı veya F2 sigorta yolu açık"** hatası bildir.
   - Yol doğrulandıysa `PC6 = LOW` yap ve akımı sıfırdan rampala.
3. **Canlı Ters Polarite Arızası (`EXTI1_IRQHandler` — en yüksek NVIC önceliği!):**
   - `PB1` düşen kenar kesmesi geldiğinde **ISR içinde doğrudan register yazımıyla (HAL/I2C beklemeden!)**:
     1. `PB12 = LOW` (`U10/U22`'yi ~3 µs'de kapat),
     2. `PC6 = HIGH` (DAC setpoint'i kelepçele),
     3. Arıza bayrağını kilitle ve `PB8 = LOW` (`K1`'i hemen bırak) uygula; ana döngüde alarm ve ekranda ters polarite uyarısı göster.
   - Ayrıca normal döngüde `AIN2 < −0,3 V` veya negatif şönt akımı tespit edilirse aynı acil kapatma tetiklenir (`−2,7 V..0 V` düşük gerilimli canlı ters takma güvencesi).
4. **Normal Durdurma:** Değişmez (`PC6 = HIGH`, `DAC = 0` → şöntler ≈ 0 A doğrula → `PB12 = LOW` → `PB8 = LOW`).

---

## 8. Yeni Parçalar (Özdisan) ve Ayrı Tasarım Önerileri

### Yeni / Ek Parça Listesi (Özdisan Doğrulaması — 02.12.2026)
1. **`U24` — Sharp `PC817C` (`PC817X3NSZ9F`, DIP-4):**
   - Bağlantı: https://www.ozdisan.com/p/transistor-ve-fotovoltaik-cikisli-optokuplorler-189/sharp-pc817c-pc817x3nsz9f-34836
   - Stok durumu: **45.432 adet stokta** (doğrulandı). *(Not: Lite-On `LTV-817S-TA1-B` ve `-C` Özdisan'da 0 stok göründüğü için yüksek CTR'li Sharp `PC817C` seçildi. SMD istenirse alternatif: Toshiba `TLP185(GB-TPL,SE(T)` — **21.552 adet stokta**, https://www.ozdisan.com/p/transistor-ve-fotovoltaik-cikisli-optokuplorler-189/toshiba-tlp185gb-tpl-set-489618).*
2. **`D20` — Hottech `SMBJ36CA-HT` (DO-214AA / SMB, 600 W 36 V çift yönlü TVS):**
   - Bağlantı: https://www.ozdisan.com/p/TVS-Diodes-386/hottech-smbj36ca-ht-503699
   - Stok durumu: **~10.500 adet stokta** (doğrulandı). *(Alternatif: Thinking `SMBJ36CA-TKS` — **217 adet stokta**, https://www.ozdisan.com/p/tvs-diyotlar-386/thinking-smbj36ca-tks-639005).*
3. **`D21` — `1N4148W` (SOD-123, ek +1 adet notu):**
   - Stok listesinde `D5` için 1 adet kayıtlıdır; kullanıcıda şerit/yedek yoksa +1 adet gerekir.
   - Bağlantı: https://www.ozdisan.com/p/dogrultucu-diyotlar-389/diodes-1n4148w-7-f-609850 (**Diodes `1N4148W-7-F`, 10.625 adet stokta**; alternatif Panjit `1N4148W_R1_00301`, 230.130 adet stokta: https://www.ozdisan.com/en/p/rectifier-diodes-389/panjit-1n4148w-r1-00301-1579142).

### Ayrı Değerlendirilebilecek Opsiyonel Öneriler *(Gereksinimlerden sapmamak için tasarıma sessizce dahil edilmedi)*
- **Opsiyonel harici `PB1` pull-up (`22 kΩ`):** Yüksek akım anahtarlama gürültüsünde `PB1`'de sahte EXTI görülürse serbest kalan eski `R129` (`22K`) `PB1` ile `+3.3V` arasına lehimlenebilir (+1 parça → 38 parça).
- **K1 kapalıyken daha yüksek TVS dayanımı:** K1 kapalıyken 40–48 V geçişlere daha fazla pay istenirse `SMBJ36CA` yerine `SMBJ48CA` (kelepçe ≤ 77,4 V; `1N4148W` 75 V'a yakın olduğu için dikkat!) veya daha yüksek darbe enerjili `SMCJ36CA` (1500 W) değerlendirilebilir.
- **PCB yerleşiminde `U10`/`U22` footprint kontrolü:** Mevcut projede `U10/U22` footprint'i `TO220horizontalTabDownNoScrewHole:Untitled` olarak kayıtlıdır; v2 şemasında stok eşleşmesi için aynı isim korundu, PCB aşamasında standart `Package_TO_SOT_THT:TO-220-3_Horizontal_TabDown` ile soğutucu/izolasyon pedi doğrulanmalıdır.

---

## 9. Açık Sorular ve Prototip Test Listesi

### Açık Sorular
1. `D21` (`1N4148W`) için kullanıcının elinde `D5` dışında yedek adet var mı, yoksa Özdisan siparişine eklenecek mi?
2. `U24` için THT (`PC817C`, DIP-4) mi yoksa tamamen SMD yerleşim için `TLP185(GB)` (SO-4) mı tercih edilir?
3. `K1` kapalıyken 10 A kesim testinde kablo endüktans sıçramasının `D20` (`SMBJ36CA`) üzerindeki gerçek enerjisi nedir?

### Prototip Doğrulama Test Listesi
- [ ] **K1 açık ±60 V ön ölçüm testi (akım sınırlı kaynakla, 50 mA limit):** `J6`'ya sırasıyla açık devre, 0 V, +1 V, +12 V, +30 V, +60 V, −1 V, −12 V, −30 V, −60 V uygula; `V_AIN2`'nin `+0,41 V .. +1,68 V` aralığında kaldığını, açık devrede `+0,26 V` okunduğunu ve `R48`/`R130`/`R121` sıcaklığının güvenli kaldığını doğrula.
- [ ] **Kart enerjisiz ±60 V testi:** Yardımcı besleme kapalıyken `J6`'ya ±60 V uygula; `+3.3V` ve `/ADS2 VDD` raylarının `< 0,3 V` kaldığını, `U21.AIN2` akımının `< 50 µA` olduğunu doğrula.
- [ ] **0 V ve 1 V anahtarlama testi:** `J6 = 0 V` ve `1,0 V` iken `K1` ve `PB12 = HIGH` yap; `U10/U22` `VGS`'nin ortak source'a göre `+14..15,5 V` olduğunu, `10 A`'da toplam `U22+U10` düşümünün `< 135 mV` olduğunu ölç.
- [ ] **Canlı ters polarite EXTI testi:** Akım sınırlı kaynakla (önce 0,5 A limit!) `K1` kapalıyken `K1.2`'ye −2 V, −3 V, −5 V, −12 V, −30 V uygula; `PB1` tetikleme eşiğini (hedef ~−2,3..−2,7 V), `PB1` düşüşünden `U10/U22 VGS < 2 V` kapanmasına kadar toplam süreyi (hedef `< 20 µs`) ve `D21` üzerindeki ters gerilimi (+30 V/+60 V'ta `U24` LED'inin `< 3 V` ters gerilim gördüğünü) osiloskopla ölç.
- [ ] **Kısa devre yük MOSFET kesme & TVS testi:** `VCC LINE`'ı akım sınırlı (10 A) kısa devreye çekip `PB12 = LOW` ile kes; `Net-(U22-D)` tepe sıçramasının `D20` (`SMBJ36CA`) ile `< 60 V` altında kaldığını doğrula.
- [ ] **`LOAD VOLTAGE` sıcak sızıntı testi:** Kart ısındıktan sonra (`~70–85 °C`) `D17` (`BAS70-04`) varken 1 V, 12 V, 30 V okumalarının referans multimetreyle sapmasını ölç.
- [ ] **Röle bırakma & ani besleme kesilme testi:** `PB8 = LOW` anında `Q3.D` tepe geriliminin `< 22 V` olduğunu ve `K1` kontak bırakma süresini (`≤ 8 ms`), ayrıca ani +24 V besleme kesilmesinde `U10/U22` `VGS` ve `K1` düşüş sırasını osiloskopla kaydet.
- [ ] **Yol kontrolü testi:** `F2` sigortasını çıkararak başlatma dene; `AIN0 ≈ V_DUT`, `AIN1 ≈ 0 V` görüldüğünde yükün açılmadığını ve hata verdiğini doğrula.
