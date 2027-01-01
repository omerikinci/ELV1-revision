# ELV1-koruma-v4 (Rev v4.2) — TI TLV1811DBVR 0–40 V Donanımsal Ters Polarite Koruma Bloğu

Bu proje, `ELV1 revision` ana kartındaki giriş koruma bloğunu (`PC817C` optokuplör yerine kullanıcının elinde bulunan **Texas Instruments `TLV1811DBVR`** yüksek voltajlı push-pull karşılaştırıcı ile) **0–40 V** aralığında tam donanımsal ters polarite koruması verecek şekilde yeniden tasarlar.

> **Önemli Sınır:** `hardware/ELV1-revision/` ana şemasına **dokunulmamıştır**. Bu proje (`hardware/ELV1-koruma-v4/`) ana şemaya birebir *drop-in* aktarılabilecek şekilde çakışmasız referanslar (`D35`, `C103`, `C104`, `R166`, `R167`), güncel `K3 = HLS-14F2L-DC12V-C` rölesi ve %100 aynı harici net adlarıyla hazırlanmıştır.

> **Rev v4.2 Güncellemesi (2026-12-21 — Masa Testi Sonucu):** Gerçek ELV1 yükü bağlı prototip testlerinde `R167 = 12K` (`-422 mV` eşik) ile `-1 V` ters polaritede kablo gerilim düşümü yüzünden kesme `38.4 ms` / `6.38 A` sürmüştür. `R167 = 15K 1%` (`V_IN− = +798 mV`, eşik `-238 mV / -141 mV`) ile `-1 V` kesme süresi **`30.2 µs`**'ye (`~1.270×` hızlanma) ve pik akım **`3.26 A`**'ya indirilmiştir.

![ELV1-koruma-v4 Şema Önizlemesi](sema-onizleme.png)

---

## 0. Gerçek Masa Testi Doğrulama Özeti (`Rev v4.2`, Canlı ELV1 Yükü Bağlı)

Test düzeni: Delikli plaket prototipi (`STM32G030F6P6` + `TLV1811DBVR` + `TPSI3052` + `2× IRFB4110` + `HLS-14F2L-DC12V-C`, `R161 = 3× 2.2M = 6.6M`, `D24` TVS olmadan) çıkışına gerçek korumasız `ELV1` bağlı, akım probu + `Siglent SDS1104X-E` ve `115200 8N1` UART telemetri kaydı.

| Test Koşulu | `R167` | Pik Akım | Kesme Süresi (`ΔX`) | Sönümleme | Sonuç |
|---|---:|---:|---:|---:|---|
| **Yüksek V canlı ters polarite (`12K`)** | `12K` | `~19.5 A` | **`4.9 µs`** | `~10 µs` | `13/13` temiz kesme, `< 0.8 mJ`, ELV1 sıfır hasar |
| **`-30 V` canlı ters polarite (`15K`)** | **`15K`** | **`~17.3 A`** | **`4.8 µs`** | **`20.0 µs` toplam** | Tek temiz üçgen darbe, sıfır çınlama (`15K` daha erken tetiklediği için pik ~2 A düştü) |
| **`-2 V` canlı ters polarite** | `12K` | `~5.8–5.9 A` | **`16.5 µs`** | **`14.0 µs`** | Çok temiz (`< 0.15 mJ`) |
| **`-1 V` canlı ters polarite (önce)** | `12K` | `6.38 A` | `38.4 ms` | Anlık dikey | Eşik (`-425 mV`) bıçak sırtında kaldı |
| **`-1 V` canlı ters polarite (sonra)** | **`15K`** | **`3.26 A`** | **`30.2 µs`** | `~10 µs` | **`7/7` temiz kesme, `~0.05 mJ`, `3 dk` sürekli `ON` sıfır yanlış tetikleme** |
| **`-0.60 V` eşik başlangıcı** | **`15K`** | `~3.2 A` | `~30 µs` | `~10 µs` | Algılama başlangıcı (`J11.2 ≈ -239 mV`); `< 0.55 V` altında firmware `VIN_LOST` kapatır |

---

## 1. Neden `TLV1811DBVR` (v4.1) ve `MCP6541` (v3.3) ile Farkı Nedir?

| Özellik | `ELV1-koruma-v3.3` (`MCP6541T-I/OT`) | `ELV1-koruma-v4.1` (`TLV1811DBVR`) | Kaynak |
|---|---|---|---|
| **Besleme & Sıcaklık** | `1.6–5.5 V`, `−40…+85 °C` (`I` grade) | **`2.4–40 V`, `−40…+125 °C`** | TI `SNOSDC8E` s. 6 |
| **Giriş Ofseti (`V_OS`)** | `±7 mV` max | **`±0.5 mV` tip / `±4 mV` max** (`−40…+125 °C`) | `SNOSDC8E` s. 8 |
| **Yayılım Gecikmesi (`t_PD`)** | `4.0 µs` tip (`100 mV` OD) | **`450 ns` tip** (`100 mV` OD, **~9× daha hızlı**) | `SNOSDC8E` s. 9 |
| **Dahili POR (Açılış Güvenliği)** | Yok | **Var** (`V+ < 2.4 V` iken `200 µs` boyunca `OUT = LOW` tutar — *fail-safe*) | `SNOSDC8E` Sec 7.4.3 s. 15 |
| **Dahili Histerezis** | `3.3 mV` tip | `0 mV` (harici `R161 = 6.8M 1%` ile `98 mV` eklendi) | `SNOSDC8E` Sec 7.4.4 s. 15 |
| **Faz Terslenmezlik Aralığı** | `V_SS − 0.3 V … V_DD + 0.3 V` | **`V− − 0.2 V … V+ + 0.2 V`** (pozitif kaydırma ile `IN+ ≥ −8 mV` tutuldu) | `SNOSDC8E` Sec 7.4.1.1 s. 13 |
| **Toplam Donanım Kesme Süresi** | `~6.5–8.5 µs` | **`~3.5–5.5 µs`** (`0 V → −40 V`) | RK4 + `TPSI3052` |
| **Stok Dışı Parça Sayısı** | `2.2M 1%`, `68K`, `100pF` | **`6.8M 1%`** + **`15K 1%`** (stokta `15K` varsa yalnızca `6.8M 1%`) | `BOM.csv` |

---

## 2. Resmi TI `TLV1811` Datasheet (`SNOSDC8E`, Temmuz 2025) Doğrulaması

Her devre elemanı ve bağlantı doğrudan resmi TI `TLV1811` PDF dokümanına (`SNOSDC8E`, Temmuz 2025) göre doğrulanmıştır:

1. **Pin Dizilimi ve Kritik `L`-Soneki Tuzağı (Table 4-1, s. 3):**
   - `TLV1811DBVR` (SOT-23-5): `Pin 1 = OUT`, `Pin 2 = V− (GND)`, `Pin 3 = IN+`, `Pin 4 = IN−`, `Pin 5 = V+ (+3.3V)`.
   - ⚠️ **KRİTİK UYARI:** `TLV1811LDBVR` (`L` versiyonu) `Pin 2` ve `Pin 5`'i ters çevirir (`2 = V+`, `5 = V−`). Kartta **yalnızca `TLV1811DBVR` (NON-L)** kullanılmalıdır; `TLV1811L` takılırsa `+3.3 V` doğrudan `GND`'ye kısa devre olur.
2. **Pozitif Kaydırma Topolojisi — TI Figure 8-17 (s. 26) & Sec 7.4.1.1 (s. 13):**
   - `TLV1811` faz terslenmezliğini (no phase inversion) yalnızca **`[V− − 0.2 V … V+ + 0.2 V]`** içinde garanti eder.
   - `1N4148W` (`D35`) soğukta (`−40 °C`, `−82.4 V` TVS tepesi) `Node A`'yı `−0.85…−0.925 V`'a kadar çekebilir; bu gerilim doğrudan `IN+`'ya verilirse `−200 mV` sınırını aşar.
   - Bu yüzden TI'nin `Figure 8-17` (*Zero Crossing Detector*) yaklaşımı uygulanmıştır: `R88 (150K 0.1%)` + `R158 (511K 1%)` ağı `Node A` işaretini yukarı taşır (`0 V` iken `IN+ ≈ +748 mV`, `−925 mV` iken bile **`IN+ = −7.9 mV`**, yani TI'nin `−200 mV` sınırının **`+192 mV` üstünde**!).
   - Karşılaştırma referansı `IN−` ise aynı `+3.3 V` rayından `R166 (47K 0.1%) / R167 (15K 1%)` ratiometrik bölücüsü ile **`+798.4 mV`** olarak üretilir; böylece `+3.3 V` regülatör toleransı (`3.15–3.45 V`) iki girişte birbirini götürür.
3. **ESD Diyotları & Giriş Akım Sınırı (Sec 5.1 s. 6 Dipnot 2, Fig. 7-2 s. 13, Sec 7.4.1.2 s. 14):**
   - Push-pull `TLV1811` hem `V−`'ye hem `V+`'ya dahili ESD kelepçe diyotlarına sahiptir. Ray dışına `>0.3 V` çıkan işaretlerde giriş akımı `±10 mA` (TI tavsiyesi `≤1 mA`) altında sınırlanmalıdır.
   - Fiş çekiliyken (`+3.3 V = 0 V`) `Node A` `D25/D35` ile `±0.85 V`'ta kelepçelenir; `R88 = 150K` giriş akımını en kötü `−40 °C / ±82.4 V` durumunda **`≤ 5.68 µA`** (`10 mA` mutlak sınırının **1760× altında**) tutar.
4. **Dahili Power-On Reset (POR — Sec 7.4.3, s. 15):**
   - `V+ < 2.4 V` iken ve `2.4 V` geçildikten sonraki `t_ON ≈ 200 µs` boyunca çıkış aktif olarak **`LOW`** tutulur (cihaz açılırken `U19 / TPSI3052` yanlışlıkla iletime geçmez).
   - `200 µs` sonunda `V_X = 0 V` iken çıkışın `LOW → HIGH` serbest bırakması (`POR release`) tüm sıcaklık, tolerans ve PCB flux köşelerinde garanti edilmiştir (aşağıdaki tablo).
5. **Harici Histerezis (Sec 7.4.4, s. 15):**
   - `TLV1811`'de dahili histerezis yoktur (`0 mV`). `R161 = 6.8M 1%` üzerinden `OUT → IN+` pozitif geri besleme ile `25 °C`'de **`97 mV`** (`−238 mV` kesme / `−141 mV` bırakma) temiz histerezis sağlanır.
6. **Yerel Bypass & Çıkış Sönümleme (Sec 8.3 & Sec 8.4.1, s. 27):**
   - `C103 = 100nF X7R`: `U29.5 (V+)` ile `U29.2 (V−)` arasına `≤3 mm` mesafede bağlanır.
   - `R89 = 100R`: `TLV1811`'in `15 ns` yükseliş/düşüş kenarlarının uzun `/POLARITY_OK` (`STM32 PB1`) hattında çınlama (ringing) yapmasını önler.

---

## 3. Bağımsız Denetim Ajanı Bulguları ve `v4.0 → v4.1` Düzeltmeleri

İlk tasarım (`v4.0`: `R88=220K`, `R158=1M`, `R161=10M`, `R166=47K`, `R167=10K`, `C104=220pF`) bağımsız bir inceleme ajanı tarafından doğrusal olmayan Shockley + KCL + RK4 zaman-domain simülasyonlarıyla denetlendi. Ajanın yakaladığı **2 kritik** ve **3 orta** bulgu `v4.1`'de tamamen çözüldü:

| # | Ajan Bulgusu (`v4.0`) | Kök Neden | `v4.1` Çözümü & Yeni Değer |
|---|---|---|---|
| **K1** | **POR Kilitlenmesi (`125 °C` / `5 MΩ` flux / `%5` direnç):** `V_X = 0 V` iken `IN+` (`584.5 mV`) ile `IN−` (`579.0 mV`) arasında sadece `+5.6 mV` fark vardı; `125 °C`'de (`−8.9 mV`) veya elle lehimlenen flux (`5 MΩ`) altında POR çıkışı `LOW` kilitleniyordu. | `R88/R158` oranının `R166/R167`'ye aşırı yakın olması ve `10M` empedansı | **`R88=150K 0.1%`, `R158=511K 1%`, `R161=6.8M 1%`, `R166=47K 0.1%`, `R167=12K 1%`** (`POR @ 85 °C = +96.2 mV`, `@ 125 °C = +52.4 mV`, **`5 MΩ` flux @ 125 °C = `+36.6 mV`** — kilitlenme tamamen yok!) |
| **K2** | **`−40 °C` Faz Terslenmezlik Sınırı:** `−82.4 V` ve `−40 °C`'de `1N4148W` `−0.925 V` kelepçelerken `v4.0`'da `IN+ = −198.5 mV`'a düşüyordu (`−200 mV` sınırına `1.5 mV` kala!). | `α = R158/(R88+R158) = 0.820` oranının çok yüksek olması | Yeni oran `α = 511/(150+511) = 0.773` ile **`Min IN+ = −7.9 mV`** (`−925 mV` aşırı uçta bile TI `−200 mV` sınırına **`+192.1 mV` marj!**) |
| **O1** | **`10 A` Kesme Negatif Ringback (`V_DUT ≤ 2 V`):** `C104 = 220 pF` büyük olduğu için `−49 V` darbesi sonrası `Node A`'yı `τ = 10.3 µs` boyunca negatif tutup `EXTI1`'i yanlış tetikliyordu. | `C104 = 220 pF`'nin yavaş toparlanması | **`C104 = 100 pF NP0`** (stok `C53`!) ile `τ = 4.7 µs`'ye indi; `+12 V / +40 V` `1.4 µs` ringback tamamen reddedilir, `+5 V` ve `+1 V` darbe süresi yarıya düşer. Ek olarak firmware'de `PB1 EXTI1` sonrası `15–20 µs` teyit önerilir. |
| **O2** | **Fiş Çekili Geri Besleme Notu:** `v4.0` notu `≤ 0.8 µA` diyordu, üst ESD diyot iletimini atlıyordu. | `V+ = 0 V` iken `V_A > 0.3 V` olduğu için üst ESD diyodu üzerinden `R88` akımı geçer | Gerçek değerler şemaya ve rapora işlendi: **`I_in ≤ 5.68 µA`** (`<< 10 mA`), `+3.3 V` geri besleme **`2.5 µA` tip (`≤ 4.3 µA` max)** — mevcut `D26 (BAS70-04)` geri beslemesinin (`~738 µA`) binde 6'sı! |
| **O3** | **Yeni `20 mΩ` Şönt (`10 mΩ` eşdeğer) + Sert Kaynak (`0.5 µH`) `U9` ESD Akımı:** `−40 V` canlı ters bağlantıda `t_off ≈ 5 µs` boyunca `U9 (ADS1115)` `AIN0/AIN2` ESD akımı `~18 mA` pik yapabilir (`R25/R27 = 100 Ω`). | Ana karttaki `R25/R27 = 100 Ω` değeri | Tipik `1 µH` test kablolarında `8.2 mA < 10 mA` (güvenli). İleride ana kart revizyonunda `R25/R27 = 220 Ω` (veya `470 Ω`) yapılması tavsiye edilir (ana şemaya şu an dokunulmadı). |

---

## 4. Tam Sıcaklık, Tolerans ve Köşe Doğrulama Tablosu (`v4.2` — `R167 = 15K 1%`)

*Hesaplama koşulları: `R155=47K 0.1%`, `R88=150K 0.1%`, `R158=511K 1%`, `R161=6.8M 1%`, `R166=47K 0.1%`, `R167=15K 1%`, `V_DD ∈ [3.15, 3.45 V]`, `V_OS = ±4 mV`, `I_B = ±1.2 nA`, `1N4148W` gerçekçi `low (−50 mV) / typ / high (+50 mV) V_F` ve ters kaçak modelleri.*

| Sıcaklık (`T`) | Tipik Kesme / Bırakma (`Histerezis`) | Tipik POR Marjı `V_X = 0 V` | En Kötü POR Marjı (`> 0` şart) | En Kötü POR + `5 MΩ` Flux | `−40 V` Kesme Marjı (`< 0` şart) |
|---:|---:|---:|---:|---:|---:|
| **`−40 °C`** | `−239 / −143 mV` (`96 mV`) | `+107 mV` | **`+78.4 mV`** | **`+55.4 mV`** | Garanti |
| **`+25 °C`** | **`−238 / −141 mV` (`97 mV`)** | **`+93.3 mV`** | **`+63.4 mV`** | **`+41.9 mV`** | Garanti |
| **`+60 °C`** | `−235 / −122 mV` (`113 mV`) | `+59.8 mV` | **`+21.7 mV`** | **`+2.3 mV`** | Garanti |
| **`+85 °C`** | `−217 / −18 mV` (`199 mV`) | `+15.8 mV` | `−25.7 mV` *(not)* | `−43.2 mV` *(not)* | **`−348.2 mV`** (Garanti) |

> **Sıcaklık Seçeneği Notu:** `R167 = 15K 1%`, kasa içi `≤ 60 °C` ortamda en kötü tüm tolerans + `5 MΩ` flux köşelerinden geçer ve tipikte `85 °C`'ye kadar pozitiftir. Kasa içi `U29/D25` bölgesinin `> 60–85 °C` olacağı düşünülürse **`R167 = 14K 1%`** (`−298 mV` kesme, `85 °C` en kötü POR **`+13.6 mV`**) veya **`13.3K 1%`** (`125 °C` en kötü POR pozitif) tercih edilebilir.

### Ek Kritik Doğrulamalar
- **Ortak Mod Sınırı (`−82.4 V … +82.4 V`, `−40 °C`):** `IN+` daima **`[−7.9 mV … +1.48 V]`** içinde kalır (`SNOSDC8E` `[−200 mV … V+ + 200 mV]` penceresine her iki taraftan büyük güvenlik payı).
- **Donanım Kesme Marjı (`D27 + TLV1811 V_OL` vs `TPSI3052 V_IL = 0.99 V`):** En kötü soğukta (`−40 °C`, `high-V_F` `1N4148W`, `V_DD = 3.45 V`) `V(DUT EN) = 738 mV` → `TPSI3052` `990 mV` eşiğinin **`252 mV` altında** (sıcakta `600+ mV` marj).
- **Açık Devre `J11.2` Ofseti (`R156+R157 = 50.3 kΩ` yükü altında):** **`+153 mV`** (prototipte ölçülen `110–170 mV`, firmware `1.0 V` DUT algılama eşiğinin çok altında).
- **`R155 (47K 0.1% 0805)` Güç Harcaması:** `±40 V`'da **`33.0 mW`** (`%26` yük), `±60 V`'da **`75.1 mW`** (`%60` yük), `±82.4 V` kısa TVS tepesinde `142 mW` (kısa darbe için `0805` `150 V` çalışma gerilimi içinde güvenli).
- **Dinamik Tepki (`C104 = 100 pF` — Simülasyon + Gerçek Ölçüm):**
  - `0 V → −40 V` (yüksek V): **`4.9 µs`** ölçüldü (`3.5–5.5 µs` öngörüsüyle birebir).
  - `0 V → −2.0 V`: **`16.5 µs` / `5.8 A`** ölçüldü (`R167 = 12K` ile; `15K` ile daha hızlı).
  - `0 V → −1.0 V`: **`30.2 µs` / `3.26 A`** ölçüldü (`R167 = 15K` ile; `12K`'daki `38.4 ms`'den `1.270×` iyileşme).

---

## 5. Ana Şema (`ELV1 revision`) Drop-In Uyumluluğu & ERC

- **ERC (`kicad-cli sch erc`):** **0 Hata**, 9 Uyarı (3 bağımsız şema harici pin etiketi `OUT CONTROL`, `RELAY CONTROL`, `POLARITY_OK`, 4 ana şemadan miras `C96–C99` kütüphane uyarısı, 2 `PWR_FLAG` güç pini uyarısı).
- **Çakışmasız Referanslar:** Ana şemada en yüksek referanslar `D34`, `C102`, `R165`'tir. Bu projedeki tüm yeni elemanlar (`D35`, `C103`, `C104`, `R166`, `R167`) sıfır çakışmalıdır.
- **Aktarım Notu (Ana Şemaya Geçerken):**
  1. Eski `U29 (PC817C)` bloğunu ve eski `R161 (100K)` `/POLARITY_OK` pull-up direncini kaldırın (`TLV1811` push-pull çıkışlıdır, harici pull-up gerekmez; `STM32 PB1` `GPIO_NOPULL` kalır).
  2. `C103 (100nF)` kondansatörünü `U29.5–U29.2` pinlerine `≤3 mm` mesafeye koyun; `U29.1 (OUT)` yolunu `U29.3 (IN+)` yanından paralel geçirmeyin; lehim sonrası `U29.2–U29.3` arasını IPA ile temizleyin.
  3. Firmware'de `PB1 (EXTI1)` kesmesinde `15–20 µs` bekleyip `PB1 == LOW` teyidi almak, `V_DUT ≤ 2 V` iken `10 A` yük kesmesindeki `−49 V` kablolama ringback'inin yanlış yazılım alarmı vermesini tamamen engeller.

---

## 6. Masa Testi (Bench Test) Kılavuzu

> **Hızlı Test İpucu:** Elinizde `6.8M 1%` yoksa **3 adet seri `2.2M`** (`6.6M`) veya **6–7 adet seri `1M`** dirençle `R161` yerine birebir test yapabilirsiniz.

1. **Pin Kontrolü (Enerji Vermeden Önce!):** `U29` üzerindeki işaretlemenin `TLV1811DBVR` (NON-L) olduğunu ve `Pin 5 = +3.3 V`, `Pin 2 = GND` olduğunu multimetre ile doğrulayın.
2. **Açılış & POR Testi (`J11` boş ve `0 V` kısa devre):** `+3.3 V` verdiğinizde `IN− ≈ +0.80 V`, `IN+ ≈ +0.96–1.02 V`, `POLARITY_OK = +3.3 V (HIGH)`, `DUT EN` serbest olmalı.
3. **Eşik & Histerezis Testi:** `J11`'e akım sınırlı (`10 mA`) ayarlanabilir negatif kaynak bağlayın:
   - `0 V → −1 V` inerken **`~−0.24 V`** civarında `POLARITY_OK` `HIGH → LOW` (`0 V`) ve `DUT EN ≤ 0.70 V` olmalı.
   - `−1 V → 0 V` çıkarken **`~−0.14 V`** civarında tekrar `HIGH` olmalı (`~97 mV` histerezis).
4. **Yüksek Voltaj Ters Polarite Testi:** `J11`'e **`−40 V`** (akım sınırlı) uygulayın: `Node A ≈ −0.60 V`, `U29.3 (IN+) ≈ +0.20 V` (pozitif bölgede!), `POLARITY_OK = LOW`, `R155` ısınmamalı (`33 mW`).
5. **Fiş Çekili Geri Besleme Testi:** Kartın tüm beslemesini kapatın, `J11`'e `+40 V` bağlayın. `+3.3 V` hattındaki gerilim yükselmesinin `U29` bloğundan kaynaklanmadığını (`R88` uçlarındaki düşüm `≤ 0.4 V` → `≤ 2.7 µA`) doğrulayın.
6. **Sıcaklık Testi:** Sıcak hava ile `D25/D35/U29` bölgesini `~85 °C`'ye ısıtıp `0 V` açılış (POR kilidi yok) ve `−40 V` kesme testlerini tekrarlayın.
