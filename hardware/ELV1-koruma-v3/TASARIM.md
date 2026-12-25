# ELV1-koruma-v3.3 — `ELV1 revision` ile Birebir Uyumlu 0–40 V Koruma Bloğu

**Tarih:** 14.12.2026  
**Proje Klasörü:** `hardware/ELV1-koruma-v3/` (`hardware/ELV1-revision/` ana şemasına dokunulmadan hazırlandı)  
**Şema:** `ELV1-koruma-v3.kicad_sch` (ERC: **0 hata**, `ELV1 revision` ile **0 referans/kılıf/net çakışması**)

---

## 1. `ELV1 revision` Birebir Aktarım (Drop-In) Uyumluluk Kontrolü

Ana şemadaki (`ELV1 revision.kicad_sch`, 14.12.2026) tüm mevcut parça referansları (`D1–D34`, `C1–C102`, `R1–R165`, `U1–U30`) ve tüm net isimleri taranarak tam çakışmasız eşleşme sağlandı:

| Durum | Referanslar | Açıklama |
|---|---|---|
| **Ana şemadan silinecek eski opto parçaları** | `U29 (PC817C)`, `D25`, `R155`, `R88`, `R158`, `R161` | Aynı referanslar yeni komparatör bloğunda yeniden kullanılır (`D27` ve `R89` aynen kalır). |
| **Yeni eklenen çakışmasız referanslar** | **`D35`** (`1N4148W`), **`C103`** (`100nF X7R`), **`C104`** (`100pF NP0`) | Ana şemada `D30–D34` dolu olduğu için negatif kelepçe diyodu **`D35`** olarak atandı (`C103/C104` zaten boş). |
| **Değer / Kılıf uyumu** | `R155 = 68K`, `R158 = 2.2M`, `R161 = 2.2M`, `R88 = 10K` | `ELV1 revision` kuralına uygun olarak gereksiz `%1` etiketleri kaldırıldı (`%5` dirençler tam uyumlu); tüm kılıflar (`R_0805`, `C_0805`, `D_SOD-123`, `SOT-23-5`) ana şema ile birebir aynı. |
| **Net / Etiket uyumu (14/14 birebir)** | `+12V`, `+3.3V`, `GND`, `DUT +`, `DUT EN`, `DUT GATE DRIVE`, `DUT SWITCH SOURCE`, `LOAD VOLTAGE IN`, `MOS BACK READ`, `OUT CONTROL`, `POLARITY_OK`, `RELAY BACK READ`, `RELAY CONTROL`, `VCC LINE` | Ana şemaya kopyala-yapıştır aktarımda hiçbir net adı veya firmware pini değişmez. |
| **Şema yerleşim alanı** | `ELV1 revision` koordinatında `x = 593…695`, `y = 153…220` | Ana şemada `K3/F5/D24` altındaki bu alan tamamen boştur (en yakın komşu `C79` `x = 738`'dedir). |

---

## 2. Şema Özeti ve Netlist Bağlantısı

```text
K3.1 / F5.2 (Düğüm X)
   │
 [R155 = 68K]      (test düzeneği: 47K + 22K seri = 69K)
   │
   ├──────────────┬──────────────┬──────────────┬──────────────┬──[R88 = 10K]──► U29.3 (VIN+)
   │              │              │              │              │                 MCP6541T-I/OT (stok)
 [D25 1N4148W]  [D35 1N4148W]  [C104 100pF] [R158 2.2M]    [R161 2.2M]          U29.4 (VIN-) ──► GND
  A→düğüm        K→düğüm          → GND       → +3.3V       ← U29.1 (OUT)       U29.5 (VDD)  ──► +3.3V (+ C103 100nF)
  K→GND          A→GND                       (test: 2x1M)  (test: 2x1M)         U29.2 (VSS)  ──► GND
 (+40V→+0.55V)  (-40V→-0.55V)                                                   U29.1 (OUT)  ──┬──► D27 (1N4148W K→A) ──► DUT EN
                                                                                               └──► R89 (100R) ──► POLARITY_OK (PB1)
```

---

## 3. Doğrulanmış Mühendislik Değerleri (`MCP6541 DS20001696K`)

- **Kesme / Bırakma eşiği:** **`−204 mV` / `−102 mV`** (`102 mV` histerezis; `%5` dirençlerle `−184…−226 mV`).
- **Ortam sıcaklığı sınırı:** `MCP6541T-I/OT` için `−40 °C … +85 °C`. `85 °C` en kötü düşük-`V_F` diyotla açılış `VIN+(0 V, LOW) = +35,0 mV` (`10,25 mV` sınırının `3,4×` üstü; fanlı `60 °C`'de `+64,3 mV`, `6,3×` pay).
- **Boş giriş (`J11` açık, `R156+R157 = 50,3 kΩ`):** `J11.2`'de `+136 mV` (`1,0 V` DUT eşiğinden 7 kat aşağıda; firmware ekranda `< 0,25 V` iken `0,00 V` maskeleyebilir).
- **`R155 = 68 kΩ` (0805, 125 mW):** `±40 V`'ta `23,5 mW` (`0,59 mA`), `±60 V`'ta `52,9 mW` (`0,88 mA`), `±82 V` TVS tepesinde `98,9 mW` (`1,21 mA < 2 mA`).
- **`R88 = 10 kΩ`:** `−40 V / −82 V` ters gerilimde `D35` yüksek `V_F`'li çıksa bile `U29` dahili ESD diyodu akımını `≤ 18 µA` ile sınırlar.
- **Donanımsal kesme gerilimi (`DUT EN`):** `25 °C`'de `0,51 V`, `−20 °C`'de `0,71 V`, `−40 °C`'de `0,75 V` (`TPSI3052 V_IL = 0,99 V` altında).
- **Gerçek donanım kesme süresi (`MCP6541 Fig. 2-30`, `V_CM = 0 V` → `t_PHL ≈ 5,8 µs` tip, `8 µs` max):**
  - `−40 V`: **`8,3–12,5 µs`** | `−3,7 V`: **`8,9–13,1 µs`** | `−0,5 V`: **`12,4–16,6 µs`**.
- **Fiş çekiliyken (`+3,3 V = 0 V`) geri besleme:** `D25/D35` tüm `±40…82 V` akımını `GND`'ye attığı için bu bloktan `+3,3 V` rayına geri besleme **`0 µA`** (`R158` üzerinden `0,24 µA`). *(Not: `MCP6541` `Difference Input Voltage = |VDD − VSS|` formal mutlak sınır notu gereği fiş çekiliyken uzun süre akü bağlı bırakılmaması iyi uygulamadır.)*
- **Ana kart `20 mΩ` şönt + `R4 = 1K` uyumu:** `20 mΩ` şöntler (`VMS-R020-1.0-U`, toplam `10 mΩ`) ile canlı `−40 V` ters takmada şönt uçlarındaki darbe gerilimi `−2,1…−2,5 V` (`~209–248 A`, `~10–12,5 µs`) düzeyinde kalır; `U9 (ADS1115 #1)` üzerindeki stres yarıdan fazla azalmıştır.

---

## 4. Test Düzeneği Kurulum Rehberi (Eldeki `1 MΩ` Dirençlerle)

| Konum | Final PCB (`v3.3`) | Test Seçeneği A *(Önerilen)* | Test Seçeneği B *(`100K` ile)* |
|---|---|---|---|
| **`R155`** | `68K` | **`47K + 22K` seri (`69 kΩ`)** | **`100K`** |
| **`R158`** | `2.2M` | **`2× 1M` seri (`2,0 MΩ`)** | **`3× 1M` seri (`3,0 MΩ`)** |
| **`R161`** | `2.2M` | **`2× 1M` seri (`2,0 MΩ`)** | **`3× 1M` seri (`3,0 MΩ`)** |
| **`R88`** | `10K` | **`10K`** | **`10K`** |
| **`C104`** | `100pF NP0` | **`100pF`** *(veya `22pF`)* | **`100pF`** *(veya `22pF`)* |
| **`D25, D35`** | `2× 1N4148W` | **`2× 1N4148` / `1N4148W`** | **`2× 1N4148` / `1N4148W`** |
| **Beklenen Eşik** | `−204 / −102 mV` | **`−228 / −114 mV`** | **`−220 / −110 mV`** |

1. **Çip üst kodu:** Eldeki `MCP6541T-I/OT` (SOT-23-5) üstünde **`ABNN`** (veya `GTNN`) yazdığını kontrol et (`AGNN`/`ATNN` olan `1R`/`1U` pinleri farklıdır).
2. **Alkol temizliği:** `R158/R161/U29` bacaklarını IPA ile temizle.
3. **Testler:** `0 V → −0,5 V → 0 V` eşik & histerezis, `−0,5 V / −1,2 V / −3,7 V / −40 V / +40 V` doğrulaması, fiş çekili `±40 V` geri besleme ölçümü, `10 A` kesme ringback (skop) ve canlı `−12 V` kesme hızı (skop).
