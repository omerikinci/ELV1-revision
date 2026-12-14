# ELV1-koruma-v3.2 — 0–40 V Donanımsal Ters Polarite Korumalı Giriş Bloğu

**Tarih:** 10.12.2026  
**Proje Klasörü:** `hardware/ELV1-koruma-v3/` (`hardware/ELV1-revision/` değiştirilmeden korundu)  
**Şema:** `ELV1-koruma-v3.kicad_sch` (ERC: **0 hata**, netlist ve bağımsız Gemini 4 Neon denetimi tamamlandı)

---

## 1. Revizyon Özeti (v3.1 → v3.2 — Bağımsız İnceleme İyileştirmeleri)

1. **Empedans ölçekleme (`150K / 4.7M / 4.7M` → `68K / 2.2M / 2.2M`):**
   - Eşik neredeyse değişmedi (**`−204 mV` kesme / `−102 mV` bırakma**, `102 mV` histerezis).
   - `85 °C` + en kötü düşük-`V_F` `1N4148W` + `3,2 V` beslemede bile açılış `VIN+(0 V, LOW)` marjı `+15,7 mV` → **`+35,0 mV`**'a (`10,25 mV` gereksinimin **3,4 katına**; fanlı `60 °C`'de **`+64,3 mV`**, **6,3 katına**) çıktı.
   - El lehiminde flux/nem kaçağına (`5 MΩ`) karşı eşik kayması yarıdan fazla düştü (`−99 mV` → `−45 mV`).
2. **`R88 = 10 kΩ` seri ESD akım sınırlayıcı eklendi:**
   - `−40 V / −82 V` ters gerilimde `D30 (1N4148W)` yüksek `V_F`'li çıksa bile `MCP6541` dahili ESD diyoduna sızan akımı **`≤ 18 µA`** (`±2 mA` sınırının 110 katı altı) ile sınırlar. DC eşiğe etkisi sıfırdır.
3. **`C104` `22 pF` → `100 pF NP0` büyütüldü:**
   - `τ = 7,7 µs` (`10 A` kesmede kablo endüktansı kaynaklı kısa negatif çınlamalara karşı daha yüksek bağışıklık; `−3,7 V` canlı ters bağlantıda geçiş yalnızca `0,58 µs`).
4. **Fiş çekiliyken sıfır `+3,3 V` geri besleme (`2× 1N4148W` → `GND`):**
   - `D25` ve `D30` tüm `±40 V / ±82 V` akımını doğrudan `GND`'ye atar; `+3,3 V` rayına geri besleme `0,24 µA` (pratikte `0 µA`).

---

## 2. Şema Özeti ve Netlist Bağlantısı

```text
K3.1 / F5.2 (Düğüm X)
   │
 [R155 = 68K 1%]   (test düzeneği: 47K + 22K seri = 69K)
   │
   ├──────────────┬──────────────┬──────────────┬──────────────┬──[R88 = 10K]──► U29.3 (VIN+)
   │              │              │              │              │                 MCP6541T-I/OT (stok)
 [D25 1N4148W]  [D30 1N4148W]  [C104 100pF] [R158 2.2M 1%] [R161 2.2M 1%]       U29.4 (VIN-) ──► GND
  A→düğüm        K→düğüm          → GND       → +3.3V       ← U29.1 (OUT)       U29.5 (VDD)  ──► +3.3V (+ C103 100nF)
  K→GND          A→GND                       (test: 2x1M)  (test: 2x1M)         U29.2 (VSS)  ──► GND
 (+40V→+0.55V)  (-40V→-0.55V)                                                   U29.1 (OUT)  ──┬──► D27 (1N4148W K→A) ──► DUT EN
                                                                                               └──► R89 (100R) ──► POLARITY_OK (PB1)
```

---

## 3. Doğrulanmış Mühendislik Değerleri (`MCP6541 DS20001696K`)

- **Ortam sıcaklığı sınırı:** `MCP6541T-I/OT` için `−40 °C … +85 °C` (`DS20001696K` s. 6 & 47). Koruma MOSFET'leri için eklenecek fan ve `U29`'un soğutucudan uzak yerleşimiyle kart kontrol bölgesi `< 50–60 °C` kalır.
- **Kesme / Bırakma eşiği:** **`−204 mV` / `−102 mV`** (`102 mV` histerezis).
- **Boş giriş (`J11` açık, `R156+R157 = 50,3 kΩ`):** `J11.2`'de `+136 mV` (`1,0 V` DUT eşiğinden 7 kat aşağıda; firmware ekranda `< 0,25 V` iken `0,00 V` maskeleyebilir).
- **`R155 = 68 kΩ` (0805, 125 mW):** `±40 V`'ta `23,5 mW` (`0,59 mA`), `±60 V`'ta `52,9 mW` (`0,88 mA`), `±82 V` TVS tepesinde `98,9 mW` (`1,21 mA < 2 mA`).
- **Donanımsal kesme gerilimi (`DUT EN`):** `25 °C`'de `0,51 V`, `−20 °C`'de `0,71 V`, `−40 °C`'de `0,75 V` (`TPSI3052 V_IL = 0,99 V` altında temiz marj).
- **Gerçek donanım kesme süresi (`MCP6541 Fig. 2-30` `V_CM = 0 V` → `t_PHL ≈ 5,8 µs` tip, `8 µs` max):**
  - `−40 V`: **`8,3–12,5 µs`**
  - `−3,7 V`: **`8,9–13,1 µs`**
  - `−0,5 V`: **`12,4–16,6 µs`**
- **Faz terslenmesi & Fiş çekili notu:**
  - `DS20001696K Fig. 2-3` giriş `−0,7 V`'a kadar faz terslenmediğini gösterir; `D30` + `R88` ile `VIN+` bu bölgede kalır.
  - Fiş çekiliyken (`VDD = 0 V`) `+3,3 V`'a geri besleme sıfırdır ve `VIN+` (`±0,55…0,65 V`) `Analog Input (±1,0 V)` + `I_IN (±2 mA)` içindedir; ancak formal `Difference Input Voltage = |VDD − VSS|` notu gereği cihaz fişten çekiliyken uzun süre akü bağlı bırakılmaması iyi uygulamadır.
- **Ana kart için ek not (`U9 ADS1115 #1`):** Canlı `−40 V` ters takmada şönt uçlarında `~10 µs` süreyle `−5,9 V` darbe oluşabilir; PCB revizyonunda `U9` şönt girişlerindeki `R25–R28` (`100 Ω`) dirençlerinin `1 kΩ` yapılması önerilir.

---

## 4. Test Düzeneği Kurulum Rehberi (Eldeki `1 MΩ` Dirençlerle BUGÜN Kurulabilir!)

Yeni parça beklemeden eldeki dirençlerle `v3.2`'nin birebir davranışını delikli plaket / breadboard üzerinde kurmak için **iki hazır kombinasyon**:

| Konum | Final PCB (`v3.2`) | Test Seçeneği A (Önerilen — `v3.2` ile neredeyse aynı) | Test Seçeneği B (`100K` ile) |
|---|---|---|---|
| **`R155`** | `68K 1%` | **`47K + 22K` seri (`= 69 kΩ`)** *(ikisi de stokta)* | **`100K`** *(stokta)* |
| **`R158`** | `2.2M 1%` | **`2× 1M` seri (`= 2,0 MΩ`)** | **`3× 1M` seri (`= 3,0 MΩ`)** |
| **`R161`** | `2.2M 1%` | **`2× 1M` seri (`= 2,0 MΩ`)** | **`3× 1M` seri (`= 3,0 MΩ`)** |
| **`R88`** | `10K` | **`10K`** *(stokta)* | **`10K`** *(stokta)* |
| **`C104`** | `100pF NP0` | **`100pF`** *(veya `22pF`, stokta)* | **`100pF`** *(veya `22pF`, stokta)* |
| **`D25, D30`** | `2× 1N4148W` | **`2× 1N4148` (veya `1N4148W`)** | **`2× 1N4148` (veya `1N4148W`)** |
| **Beklenen Eşik** | `−204 / −102 mV` | **`−228 / −114 mV`** | **`−220 / −110 mV`** |

### Lehimlemeden Önce ve Test Sırası

1. **Çip kodunu kontrol et:** Eldeki `MCP6541T-I/OT` (SOT-23-5) üstündeki lazer kodu **`ABNN`** (`I-Temp`) veya **`GTNN`** (`E-Temp`) olmalı (`AGNN`/`ATNN` ise pin sırası farklıdır!).
2. **Flux temizliği:** `R158`, `R161` ve `U29` bacaklarını mutlaka IPA (izopropil alkol) ile temizle.
3. **Statik eşik testi:** `VDD = +3,3 V`, `OUT CONTROL = +3,3 V` (veya `R159 = 22 kΩ` ile `+3,3 V`'a bağla). Ayarlı kaynakla (akım limiti `50 mA`) `Düğüm X`'i `0 V → −0,5 V → 0 V` süpür:
   - `0 V` ve boşta: `POLARITY_OK ≈ +3,3 V`, `DUT EN ≈ +3,0 V`.
   - `≈ −0,22 V` geçilince: `POLARITY_OK ≈ 0,01 V`, `DUT EN ≈ 0,51 V` (`< 0,75 V`) olmalı.
   - `≈ −0,11 V` üstüne çıkınca tekrar `HIGH`'a dönmeli.
4. **Düşük & yüksek voltaj doğrulaması (`−0,5 V`, `−1,2 V`, `−3,7 V`, `−12 V`, `−40 V`, `+40 V`):**
   - Her ters voltajda `DUT EN < 0,6 V`, `U19 VDRV = 0 V` olduğunu teyit et.
   - `−40 V` ve `+40 V`'ta `D25/D30` ortak düğümünün `≈ ±0,55 V` olduğunu ölç, faz terslenmesi olmadığını doğrula.
5. **Fiş çekili (`+3,3 V` beslemesi kapalı) testi:** `J11`'e `+40 V` ve `−40 V` uygula; bu bloktan `+3,3 V` rayına gerilim sızmadığını (`< 0,05 V`, `R156/D26` bağlı değilken `0,00 V`) doğrula.
6. **`10 A` kesme ringback testi (osiloskop):** `3,7 V` ve `5 V` kaynakta uzun kabloyla `10 A` akarken kapatma yap; `Node X`, `U29.3 (VIN+)` ve `POLARITY_OK` hatlarında sahte `LOW` çökmesi olmadığını gör.
7. **Canlı ters bağlantı hız testi (osiloskop, akım limitli `−12 V` kaynak):** `Node X` düşüşünden `U27/U28 V_GS < 2 V` anına kadar toplam süreyi ölç (`~9–13 µs` beklenir).
