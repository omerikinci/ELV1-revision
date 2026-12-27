# ELV1 revision — açık sorunlar

Son güncelleme: 2026-12-27 (yeni parça numaraları, test noktaları, 4 katman kararı). Önceki: 2026-12-26. `ELV1-koruma-v4.2` (`TLV1811DBVR`) ana şemaya aktarıldı; eski `PC817C` koruma bloğu [ELV1-eski-koruma-blogu.kicad_sch](ELV1-eski-koruma-blogu.kicad_sch) dosyasına arşivlendi.
Çözülen maddeyi bu listeden silip altta "Kapananlar" bölümüne taşı.
**Numaralar (27.12.2026):** Şema baştan numaralandırıldı. Bu dosyadaki bütün parça numaraları, eski kayıtlar dahil, yeni numaralardır; "eski" diye belirtilenler hariç. Eşleme: [NUMARA-ESLEME.md](NUMARA-ESLEME.md).
PCB çizimi başladı.

## 1. Satın alma / teyit

- Tam liste: [SATIN-ALMA-LISTESI.md](SATIN-ALMA-LISTESI.md). Eksikler, BOM eldeki parça listesiyle karşılaştırılarak bulundu.
- **R70 11K:** TPSI3052 datasheet'i %1 istiyor. Eldeki 11K stok dosyasında "R98 11K" adıyla toleranssız kayıtlı (bugünkü R98 değil); poşet veya faturadan %1 olduğunu teyit et.
- **TLV1811DBVR eşik direnç toleransları:** `R82` (47K), `R86` (150K), `R99` (47K) `%0,1`, `R90` (511K), `R89` (6,8M), `R100` (15K) `%1` olmalı (%5 takılırsa POR marjı bozulur). Bölücüler (`R61/R62`, `R76/R77`, `R114/R115`, `R72`) `%0,1`.
- 5.1K R68 değerinin kendisi kullanıcı kararıyla ertelendi. Gücü 0,5 W'a çıkarıldı.
- **U16 TLV1811DBVR (NON-L!) kontrolü:** Montaj öncesi paketin `TLV1811DBVR` (NON-L) olduğunu teyit et; `TLV1811LDBVR` V+/V− pinleri terstir.

## 2. PCB'ye geçince

- **F6 footprint:** `Fuse:Fuse_Littelfuse-NANO2-451_453` (476 datasheet ped yerleşimiyle aynı: 1,96 × 3,15 mm ped, merkezler ±2,455 mm). 10 A'de payı az (%25 düşüm ile 11,25 A; 60 °C'de ~10,7 A), pedlere geniş bakır ver.
- **U10/U12 footprint (27.12):** `TO220horizontalTabDownNoScrewHole:IRFB4110_TO220_TabDown_Heatsink`. Eski `Untitled` footprint'in courtyard çizgileri çift ve açıktı (26 DRC hatası).
  - İki yüzde de maskesiz 9,2 × 16,9 mm bakır, 72 adet 0,3 mm via, 3,5 mm vida deliği. Orta bacak kesilir.
  - Üst yüzdeki soğutucu DRAIN gerilimindedir. U10 (VCC LINE) ve U12 (DUT tarafı) farklı nette: iki ayrı soğutucu, birbirine/kasaya/GND'ye değmez. Ortak soğutucu veya izolasyonsuz ortak parça koruma anahtarını köprüler.
  - Merkezler arası 14 mm (önceden 10,66 mm; gövdeler neredeyse değiyordu).
  - İlk montajda bir MOSFET'in bacak ve delik uyumunu kontrol et.
- **Montaj:** orta bacak (drain) kesilir, drain akımı tab pedinden geçer. Büyük tab için sıcak hava veya ön ısıtma gerekir.
- **U10/U12 bakırı:** 10 A'de MOSFET başına ~0,4–0,5 W (sıcak R(on) ~4,5–5 mΩ). Kasa içi 150 W yük soğutucusu yüzünden 40–50 °C olabilir; her tab pedine iki katmanda geniş bakır ve ısıl via ver. U12 tab'ı K1 NO, U10 tab'ı VCC LINE netinde; iki bakır alanı ayrı.
- **GND bölgeleri (27.12'de ayrıldı):** 10 A dönüş yolu ayrı net: **DUT_GND** = J11.1, R123.2, R124.2, D21.2, NT2.2, NT4.2. Kart GND'si (`GND`, In1.Cu'da kesintisiz `GND_PLANE`) ile yalnızca **NT5** (2 mm net tie, XT60'ın üstünde, üst yüz) üzerinden birleşir. İkinci bir bağlantı ekleme: 10 A'in bir kısmı plane'e sapar. In2.Cu güç bölgeleri için ayrıldı.
  - In1/In2'de `GUC_BOLGESI_DOLGU_YASAK` kural alanı: 10 A bölgesine (U10/U12, şöntler, U18/U19, J11) iç katman dolgusu girmez.
  - Plane'de U9/USB_GND bölgesi ve ESP32 anteni için boşluklar bu parçalar yerleşince açılacak.
- **K1 NC pedleri (pin 3):** COM artık DUT tarafında (27.12), röle bırakıkken NC pedlerinde 40 V'a kadar DUT gerilimi var. Boş kalır, GND'ye bağlanmaz; bakır ve izler en az 1 mm uzakta, lehim tarafı kasaya/vidaya değmez.
- **Kart ölçüsü (27.12):** 100 × 95 mm, delik merkezleri 90 × 85 mm (kenardan 5 mm). U18/U19 alt kenarda ortalı. Üretici sınırı 100 × 100 mm; siparişten önce gerber'in okunan ölçüsünü kontrol et.
- **K1 bobin halkası:** K1 bobini, D16, D14 ve Q4 aynı yerde, halka kısa ve dar.
- **USB izolasyon bölgesi:** USB_GND tarafı (U7, U6, Y2, C33/C34/C35/C36/C38, R24/R25, C39, U9'un 1–4 numaralı ayakları) ayrı bölgede. Kart GND'si ile arasında, U9'un altı dahil, bakır yok; boşluk en az 2 mm. U9'un iki ayak sırası arası (~4 mm) bariyerin kendisi. J7'de (2,0 mm adım) USB pinleri ile kart pinleri arası ped boşluğu ~0,8 mm: istisna, bakır dökümü yok, maske köprüsü ve flux temizliği şart.
- **U16 (TLV1811DBVR) yerleşimi:** `C67` (100 nF) `U16.5 (V+)` ile `U16.2 (V-)` pinlerine ≤ 3 mm mesafede; `R89` (6,8 MΩ), `R90` (511 kΩ), `R86` (150 kΩ) ve `IN+`/`IN−` yolları kısa ve lehim sonrası flux'tan iyice temizlenmiş olmalı (yüksek empedanslı düğümlerde flux kaçağı eşiği kaydırır). `D13/D15/C55` kelepçe düğümü kısa yolla GND düzlemine bağlanmalı.

- **Op-amp bloğu yerleşimi (26.12):** Q7/Q8 U18/U19 ve R123/R124 ısı kaynaklarından uzak (sıcakta kaçak artar), U13'ün − pinlerine yakın, − düğümü izleri kısa ve temiz (yüksek empedanslı integratör düğümü, flux kaçağı ofset yapar). R110/R111 kolu ve ADS'ye giden R78/R80 kolu NT1/NT3 Kelvin noktasından ayrı ayrı çıksın (ortak izden dallanma sıfır kalibrasyonuna ofset ekler).
- **Test noktaları (27.12, 4 katman):** TP1–TP28 şemada ait oldukları blokta, doğrudan ilgili hattın üstünde (ayrı "TEST NOKTALARI" bloğu kaldırıldı). Sinyaller `TestPoint_Pad_D1.5mm` (üst yüzey SMD ped, satın alma yok); GND ×4 (TP19, TP22, TP25, TP28) osiloskop kıskacı için `TestPoint_Bridge_Pitch5.08mm_Drill1.3mm`: iki deliğe ~1 mm bakır tel köprü lehimlenir, satın alma yok. USB_GND (TP26) `TestPoint_THTPad_D2.0mm_Drill1.0mm`. Yerleşim kuralları:
  - Pedler üst yüzeyde, prob ucu sığacak şekilde çevresi boş; silkscreen'e TP numarası yanında net adı (ör. "AR0") yaz.
  - GND pedleri kartın farklı bölgelerine dağılsın (analog/op-amp, MCU, güç tarafı), osiloskop GND klipsi kısa kalsın.
  - TP2/TP6 (AR0/AR2) Kelvin sense izine kısa dalla bağlanır, şönt akım yoluna değil.
  - TP7/TP12 (DUT GATE DRIVE / DUT SWITCH SOURCE) yüzer: yan yana koy (Vgs multimetreyle iki ped arasından ölçülür); osiloskop GND klipsi bunlara bağlanmaz.
  - TP26 USB_GND izole bölgede kalır, kart GND bakırına yaklaşmaz.
  - İç katmanda kalan diğer netler için: tentlenmemiş (maske açık) via da prob noktası olarak kullanılabilir.
- **C72/C73 dielektrik:** 10 nF **C0G/NP0** (≥ 25 V) kullan. X7R 12 V DC bias altında kapasite kaybeder, döngü ve iniş zamanı değişir.

## 3. İsteğe bağlı iyileştirmeler

- `R100` (15 kΩ %1): masa testinde 169/169 temiz geçti (`−238 mV` eşik, `−1 V`'ta `30,2 µs`, `60 °C` worst-case `POR = +22 mV`). Kart içi ortam sıcaklığı > 60 °C / 85 °C olacaksa worst-case `POR` pozitifliği (`+13,6 mV`) için `R100 = 14 kΩ %1` (`−298 mV` eşik) seçilebilir.
- D19 1N4148W kalacak. Schottky'nin sıcaktaki sızıntısı R67 220K üzerinden EN'i yanlışlıkla "1" yapabilir.
- Harici rezistif yük modu (2026-12-25 konuşuldu, şimdilik yapılmayacak; ileride boş pinlerle modifikasyon olabilir). Fikir:
  - Harici direnç VCC LINE ile U18/U19 drain'leri arasına seri girer, korumaların hepsinin arkasında kalır. MOSFET'ler akımı ayarlamaya devam eder. 10 A sınırı aynı kalır, toplam güç ~300 W'a çıkabilir.
  - Mod seçimini K4 yapar (K1 ile aynı HLS-14F2L, SPDT). Yalnızca akımsız anahtarlanır ve acil kesmede kullanılmaz.
  - U17 AIN3 (şu an GND'de) DRAIN SENSE olarak kullanılır. R değeri küçük test akımıyla ölçülür: (VCC LINE − DRAIN) / I.
  - Harici uçlara paralel Schottky konur. Tel sargılı direncin endüktansı akım kesilince drain'de sıçrama yapar.
  - Sürme için boş bir GPIO gerekir. Konnektörü ve pini kullanıcı seçecek.
  - Kontrol edilecek: rölenin NC kontağı 10 A'i taşıyabiliyor mu.

## 3b. Test kartında yapılacaklar / sonuçlar

- **10 A dayanım (08.12.2026, delikli plaket, IRFB4110 çifti + HF115F):** 82 dk kesintisiz, ısıl denge ~20–30 dk. Gerilim kaybı koruması iki gerçek kaynak kesintisinde doğru kapattı. Akım ölçümünde Pico TA018 kullanıldı (DC ±%2 + 20 mA; sıfır histerezisi için çeneyi aç-kapa yapıp sıfırla).
- **10 A dayanım 2 (09.12.2026, aynı kart):** 77,6 dk kesintisiz, gerçek akım ~10,5 A (eski ELV1 ayarı hedefin ~%5 üstünde). Prob sıfırı test boyunca sabitti; yükün kendi kayması 78 dk'da −0,13 A (−%1,3). Butonla 10,25 A altında kapatma temiz: akım tek örnekte (<0,33 s) sıfıra indi, tepe yok. Gerilim kaybı: düşük akımda (≤~1,3 A) kablo çekildi, kart MOSFET'leri kendisi kapattı. Kapanma süresi bu örnekleme hızıyla ölçülemedi.
- **Yapılmadı: yüksek gerilimde akım altında kesme.** ~40 V ve 3–3,5 A'de butonla kapat, kart girişindeki sıçramayı skopta tek seferlik tetiklemeyle yakala, D21 (SMBJ51CA, VBR en az ~56,7 V) ve MOSFET sınırıyla karşılaştır.
- **Yapılmadı: sıcak iletim kayıpları.** 10 A dengede her MOSFET'in Vds'i (40–65 mV beklenir), röle kontak gerilimi ve tab sıcaklığı. U10/U12 bakır alanı bu değerlerle boyutlanacak.
- **İlk açılışta: USB izolasyonu.** Kart kapalıyken USB_GND ile GND arası (C39 uçları arasında değil; ör. U9 pin 4 ile pin 5) direnç > 10 MΩ olmalı. PC bağlıyken ve değilken USART1 haberleşmesi; PC bağlı değilken PB7 high.
- **Yapılmadı: röle sıralaması skopla.** Açılışta önce röle sonra akım; kapanışta önce akım sonra röle (K1 hiç akım altında anahtarlanmamalı).
- İsteğe bağlı: 10 A'de 200–500 açma-kapama döngüsü (firmware test modu gerekir).

## 4. Eski açık maddeler (koruma bloğu dışı)

- Firmware rehberinin koruma dışı bölümleri (fan, arayüz, bellek, USB izolasyonu) bu turda netliste karşı yeniden kontrol edilmedi.

## Kapananlar (2026-12-25)

- **Test noktaları eklendi (27.12):** 24 yeni TP (toplam TP1–TP27): 20V, +12V, +5V, +3.3V, GND ×3, USB_GND, AR0, AR2, U4A/U4B OUT, DAC CONTROL, LOAD VOLTAGE IN, DUT EN, DUT GATE DRIVE, DUT SWITCH SOURCE, POLARITY_OK, MOS/RELAY BACK READ, I2C SCL/SDA, TX, RX. Netlist'te başka değişiklik yok; ERC 0/0.

- **Op-amp sıfırlama Q7/Q8 (Infineon BSS138N + gate seri R112/R113 1K, 26.12; 25.12'deki eski R168/R169 100K yerine):** C72/C73'e paralel, G = DAC CONTROL (PC6), D = U13 çıkışı, S = U13 −. PC6 HIGH / resette op-amp takipçi olur, çıkış µs içinde 0 V; boşta offset yüzünden 12 V'a kayıp U10/U12 açılırken darbe yapması önlendi. PC6 LOW iken döngüye etkisi yok (eski R168/R169'daki %1 kazanç hatası, PC6 V_OL kaynaklı ~4–8 mA başlama eşiği ve GND gürültüsü girişi de kalktı). Gemini Neon incelemesiyle (26.12) birlikte: Adım 0 öncesi PC6 ≥ 1 ms HIGH, normal durdurmada ve CC senaryosu 0 A adımında DAC rampası + PC6 HIGH rehbere yazıldı. ERC 0 hata. İkinci Gemini Neon incelemesiyle: IRLML6344 yerine BSS138N (kaçak 1 µA → 0,1 µA @ 25 °C, eşik 0,5 → 0,6–1,4 V, Ciss ~650 → ~41 pF); gate'ler PC6'ya doğrudan bağlıyken takipçi faz payı 38–54°'ye düşüyordu, R112/R113 ile ~79°. Normal durdurma rampası 3–5 ms, kalibrasyonda PC6=HIGH, ESC modunda PC6=LOW dönüşü rehbere yazıldı.
- **ERC uyarıları temizlendi (26.12):** 6 `lib_symbol_mismatch` uyarısı. U1 STM32G071CBT6 ve U8 ESP32-C3 SuperMini için şemadaki semboller proje kütüphanelerine (`ELV1_Local`, `ESP32_C3_SuperMini`) geri yazıldı; pin yerleri kütüphanedekinden farklıydı, şemayı kütüphaneden güncellemek telleri koparırdı. `ELV1_Local` KiCad 10 biçimine yükseltildi (diff büyük ama diğer sembollerin içeriği aynı). C49–C52'nin özel `C_Small_N` önbellek kopyaları standart `Device:C_Small`'a bağlandı (pinler aynı). Netlist değişmedi; ERC 0 hata, 0 uyarı.
- **Son inceleme (3 × Gemini Neon: şema geneli, op-amp, MCU; 26.12) sonrası şema değişiklikleri:** PA1 /ESP_RX R45 10K pull-up (ESP yokken giriş boşta kalıyordu, kullanıcı kuralı), PA0 /ESP_TX R42 10K pull-up (kullanıcı ekledi), PB6 /TX R11 10K pull-up (MCU reset/programlamada ADuM1201 girişi boşta kalmasın), R66 100R kaldı (kullanıcı kararı: kısa devre koruması; harici porta tek sensör), R12 10K → 12K (~0,57 A; sıcak kasada F4/F3 PTC payı), C1/C2 22 pF → 27 pF C0G (Y1 CL 18 pF), VBAT /MCU VDD'ye taşındı (AN5096), panel butonlarına R26/R43 1K + C37/C42 100 nF, değer alanları (C72/C73 "10nF C0G 50V", R96 "750R 1%", R93 "22K 1%"), footprint birliği (D23 SOT-23, FB1/FB2 ve D2 HandSolder). Netlist yalnızca bunlar kadar değişti, ERC 0 hata. Rehberler güncellendi; mekanik rehberdeki eski 30 V bilgileri 40 V yapıldı.
- **IRLML6344 footprint birliği:** Q1/Q2 SOT-23-3 (MO-178) → `Package_TO_SOT_SMD:SOT-23` (JEDEC TO-236AB, IRLML6344 Micro3 kılıfı); artık tüm IRLML6344'ler aynı footprint'te.
- **R96 1K → 750R (kullanıcı):** DAC tam skala ~5,44 A/kanal (toplam ~10,9 A); donanım tavanı F6'nın sürekli sınırının altında. 5 A/kanal kodu ≈ 3765. Firmware rehberi güncellendi.
- **J8 EXTRA PINS (kullanıcı):** boş MCU pinleri (PC13–15, PD0–3, PA5, PA8, PA2) + 5 V / 3,3 V / GND başlığa çıktı; sonradan I2C SCL/SDA eklenip 2×8 oldu. ERC'deki bağlanmamış pin hataları kalktı.
- **FAN3:** J12 (PicoBlade 2 pin), Q9, D24, R121, R122 eklendi; `/FAN CONTROL 3` kullanıcı tarafından PB2'ye bağlandı. Tach yok. Rehberler güncellendi.
- **TVS'ler çıkarıldı:** D31 (SMBJ24A, /20V), D32 (SMBJ5.0A, +5V), D33 (SMBJ15A, +12V) kullanıcı kararıyla şemadan çıkarıldı (satın alınmadı). Rehberler ve satın alma listesi güncellendi. Besleme raylarında artık aşırı gerilim koruması yok; LRS-50-24 potu 24 V'ta kalmalı.
- **Rehber–şema son kontrolü:** güncel netlist ile firmware/mekanik rehber, satın alma listesi ve şema tabloları karşılaştırıldı. Düzeltilenler: J4 pin dizilimi (buton 1 J4.15/17/19 → PC7, buton 2 J4.16/18/20 → PB3, encoder, LCD, GND), PB3 artık boş değil, DS18B20 harici prob J7.12/14/16, BNC J7.2/J7.4 (J12 artık FAN3), J7 özeti, C3, op-amp geri beslemesi (R110/R111 1K), optokuplör ifadesi (U16), şönt testi notu, USB-A PTC maddesi, 1K/10K/220K/SS14/IRLML6344/J12 adetleri.

## Kapananlar (2026-12-24)

- **J7 FRONT PANEL 2 tabloları:** J4'teki gibi pin tablosu ve kablo grubu tablosu şemaya eklendi (1/3/5/7 UART, 9/11/13/15 USB şarj, 2/4 osiloskop, 6/8/10 ek GND, 12/14/16 harici DS18B20).
- **GND loop PTC'leri:** `F4` + `F3` paralel `FSMD050-24-1206R` (eldeki parça; çift ~1 A tutma, 24 V) USB-A şarj GND dönüşünde (J7.13/15), bu yüzden `R12` 6,8K → 10K (SY6280 ~0,68 A); `F5` `FSMD010-1206-R` DS18B20 GND dönüşünde (J7.16). J7.6/8/10 doğrudan GND'de kaldı. Netlist: yalnızca bu üç pin PTC üzerinden GND'ye gidiyor. FSMD050-24 24 V'luk: DUT − kablosu çıkarsa aşılabilir, USB-A kullanım kısıtı geçerli; ERC 10 hata / 6 uyarı, önce ve sonra aynı.

## Kapananlar (2026-12-22)

- **0–40 V Donanımsal Ters Polarite (`ELV1-koruma-v4.2` → `ELV1 revision.kicad_sch`):** Eski `PC817C` optokuplör bloğu [ELV1-eski-koruma-blogu.kicad_sch](ELV1-eski-koruma-blogu.kicad_sch) dosyasına arşivlendi; ana şemaya TI `TLV1811DBVR` (NON-L) + Fig.8-17 pozitif kaydırma (`R82 47K 0,1%`, `D13/D15 1N4148W`, `C55 100pF NP0`, `R86 150K 0,1%`, `R90 511K 1%`, `R89 6,8M 1%`, `R99 47K 0,1%`, `R100 15K 1%`, `C67 100nF X7R`, `D19 1N4148W`, `R94 100R`) eklendi.
  - **Masa doğrulaması (delikli plaket, `D21` TVS olmadan, yük tarafında canlı `ELV1` bağlı):** `−30 V / 12 A` kaynakla `169/169` temiz kesme (`114` canlı `ST=ON`, `40` `STARTING`, `15` `IDLE`), `0` MCU reset, `0` ADC/UART hatası; skop: `−30 V`'ta `4,8 µs / 17,3 A` (`20 µs` toplam sönüm), `−2 V`'ta `16,5 µs / 5,9 A`, `−1 V`'ta `30,2 µs / 3,26 A`. Eski `PC817C` düşük voltaj kör bölgesi (~−1,5…−5 V) tamamen kapandı (`−238 mV` donanım kesmesi).
  - **Netlist ve ERC:** Yeni koruma bloğu kalan devreyle (`PB1/EXTI1`, `PB12/OUT CONTROL`, `PB8/RELAY CONTROL`, `U11 TPSI3052`, `D23/U17 ADS1115/PA3`, `R68` BNC, `R17` 1K boşaltma, `R123/R124` 20 mΩ şöntler) tam uyumlu; ERC yeni hata/uyarı oluşturmadı (`15` mevcut bağlanmamış pin hatası + `5` mevcut kütüphane uyarısı).

## Kapananlar (2026-12-14)

- **K1 → Helishun HLS-14F2L-DC12V-C:** HF115F'in muadili, pin sırası aynı (NC bobin yanında, orta COM, uç NO). Ped aralığı biraz farklı (15,24/5,08/7,6 mm; HF115F footprint'i 15,12/5,04/7,56), bu yüzden yeni footprint `myRELAY:Relay_SPDT_Helishun_HLS-14F2` yapıldı. Bobin 270 Ω, ~44 mA (Q4 için sorun yok). Ortam sınırı 70 °C.
- **Şönt 0,02 Ω (R123/R124 VMS-R020, kanal başına tek):** akım ayar ölçeği 2,5 kat büyümüştü (15 A/kanal). R96 2,2K → 1K yapıldı: DAC tam skalası ~143,5 mV = 7,2 A/kanal (toplam 14,3 A), 1,75 mA/LSB. ADS1115 PGA ±0,256 V. Firmware rehberi güncellendi.
- **Koruma v3.2 incelemesi** (`hardware/ELV1-koruma-v3/`): devrede hata yok. Test adım 7'deki 9–13 µs sadece komparatör gecikmesi; TPSI3052 ve gate boşalması eklenir. TASARIM.md'deki şönt −5,9 V notu eski 0,05 Ω'a göre.

## Kapananlar (2026-12-10)

- **ESP32 footprint** `MODULE_ESP32-C3_SUPERMINI_TH`: 16 delik 0,84 → 1,0 mm, ped 1,348 → 1,7 mm. Hem kütüphane dosyası hem PCB'deki U8 kopyası değişti; ped yerleri aynı. DRC sayısı değişmedi (813 / 307 bağlanmamış, önceki hâliyle aynı).
- **Fan TACH seri diyotları** kullanıcı tarafından eklendi: D22 (FAN1, katot J10.1, anot R101/R103) ve D17 (FAN2, katot J9.1, anot R88/R83), 1N4148W. Fan kapalıyken 12 V PB4/PB5'e ulaşmaz; TACH "0" seviyesi ~0,6 V.
- **D1** Description: SK56-HT, "DIODE SCHOTTKY 5A 60V DO214AB (SMC)".
- **U18/U19** TO-247 Edge Castellated footprint: kullanıcı kontrol etti, sorun yok.
- **SRV05-4 VP** (pin 5) bilerek boşta kalacak.
- **Mekanik rehber:** BNC bölümü J7/J11/F6/K1'e göre güncellendi; R68 Viking 0,75 W, panel BNC adayı KLS1-BNC015.
- **USB-B ayrı konnektör:** J7 FRONT PANEL 2 (JST PUD 2×8). J7.1 USB_VBUS, J7.3 D−, J7.5 D+, J7.7 USB_GND. J4.8/J4.9 yine GND. BNC hatları da J7'de (J7.2 gövde, J7.4 merkez).

## Kapananlar (2026-12-09)

USB-B UART izolasyonu (29.11 kararı şemaya eklendi):
- **U9 ADuM1201** dijital izolatör (SOIC-8). 10.12'de 2× 6N137S + Q9 (eski optokuplör devresindeki Q9; bugünkü Q9 değil, o FAN3 sürücüsü) + 5 direnç yerine konuldu; kart sadeleşti. Çip CJMCU-1201 modülünden sökülecek.
- Taraf 1 (pin 1–4): VDD1 = USB_VBUS, GND1 = USB_GND. Taraf 2 (pin 5–8): VDD2 = +3,3 V, GND2 = GND. GND1 ile GND2 çipin içinde de ayrı.
- CH340G artık USB_VBUS'tan (5 V) çalışıyor; V3 yalnızca C38 100 nF ile USB_GND'ye. C34/C36/C33/C35, SRV05-4 GND'si USB tarafına geçti.
- PC → MCU: CH340G TXD → U9 VIB (3) → VOB (6) → R47 100R → PB7.
- MCU → PC: PB6 → R46 100R → U9 VIA (7) → VOA (2) → CH340G RXD.
- Çıkışlar push-pull, pull-up gerekmez. Bypass: C39 (taraf 1), C43 (taraf 2).
- J4 değişmedi (10.12'de geri alındı): pin 8 ve 9 kart GND'si. USB_VBUS / USB_GND için ayrı konnektör eklenecek.
- PWR_FLAG: USB_VBUS, USB_GND ve CH340G V3. ERC 17 → 17 (yeni ihlal yok). Çizim betiği: `.redraw/usb_isolation.py`.

Röle ve besleme incelemesinden (test kartında AMS1117 arızası sonrası, Gemini 4 Neon + Claude):
- K1 söndürme (D16 1N4148W + D14 MMSZ6V8) doğru yönde ve yeterli: Q4 drain tepesi ~20 V (sınır 30 V), D14 tepe ~0,24 W. Test kartı arızası büyük olasılıkla tek kaynak + AMS1117'nin 15 V mutlak sınırıydı; final kartta röle 12 V'u ayrı buck'tan geliyor.
- **D31 SMBJ24A-E3/52** /20V–GND (TPS54302 mutlak sınır 30 V, pay ~6 V idi).
- **D32 SMBJ5.0A-E3/52** +5V–GND (U2 arızasında 24 V'un AP2112'ye ve 3,3 V hattına geçmesini sınırlar).
- **D33 SMBJ15A-HT** +12V–GND.
- **R92** 100R → 1K (Q4 gate-drain kısa devresinde PB8 akımı ~18 mA → ~6 mA).
- **C3** 10 µF 50 V X5R, C7'nin yanına ikinci kondansatör.
- **SWD:** R14 10K SWDIO (PA13) pull-up, R15 10K SWCLK (PA14) pull-down.
- **Kondansatör gerilimleri:** C11/C12 100nF 50V X7R, C53 1uF 25V X7R, C54 100nF 25V X7R, C24/C26 22uF 16V X5R, C9 100uF 16V.
- +3,3V hattına TVS konmadı: uygun TVS'ler STM32'nin 4 V sınırının üstünde kırılıyor; korumayı D32 sağlıyor.

## Kapananlar (2026-12-05)

- **Eski D28** (bugünkü numaralarla ilgisi yok) kaldırıldı. POLARITY_OK, R94 100R üzerinden doğrudan opto kollektörüne bağlı; düşük seviye ~0,15 V.
- **R10 1K** PA3'e seri eklendi. C19 artık PA3 tarafında; BAS70-04 clamp LOAD VOLTAGE IN tarafında kaldı.
- **R107** 100R → 1K (ADS1115 AIN0, −40 V ters bağlantıda giriş akımını sınırlar).
- **R70** → "11K 1%".
- **R68** → "5.1K 0.5W".
- **Eski C62** (bugünkü C62 değil) kaldırıldı (LOAD VOLTAGE IN'de tek 10nF C19).
- **K1** HF115F pin sırası datasheet'ten doğrulandı.
- **Güç kesintisinde güvenli kapanma:**
  - C48 100 nF → 10 nF (PA4 algılama gecikmesi ~1 ms → ~0,1 ms).
  - C5 100 µF → 470 µF 50 V (algılamadan sonra ~5–11 ms süre).
  - Firmware rehberine şunlar eklendi:
    - bölüm 6'ya güç kesintisi sırası (PA4 AWD2);
    - BOR notu;
    - mekanik rehbere C5 notu.
  - R17 1K boşaltma direnci +3,3 V–GND arasına eklendi. Kart kapalıyken J11'de DUT varsa D23 üzerinden gelen geri beslemede 3,3 V hattı 40 V'ta ~0,6 V'ta, 57 V'ta ~0,9 V'ta kalır; MCU çalışmaya başlamaz. Normal çalışmada maliyeti 3,3 mA (11 mW).
  - "STM32 her zaman enerjili + kapatma butonu" fikri güvenlik için gerekmedi (şebeke kesintisini çözmüyor). İleride kolaylık olarak değerlendirilebilir.
- **F6** → Littelfuse 0476015.MRSN (15 A, 125 VDC, 300 A DC kesme), footprint `Fuse:Fuse_Littelfuse-NANO2-451_453`. Özdisan'da daha ucuz uygun parça yok (stokta ≥58 VDC + DC kesme değerli 13–20 A tek seçenek 0476015).
- **Firmware rehberi** güncel şemaya göre yeniden yazıldı. Rehberde artık şunlar var:
  - Bölüm 1'de J11 / F6 / K1 / U10-U12 / U11 / U16 yapısı.
  - Bölüm 3'te Adım 0–3 kontrolleri.
  - U17 kanalları ve PGA: ±4,096 V; ±2,048 V 31 V'ta doyuyordu.
  - PA3 analog watchdog.
  - Gerilim kaybında Evet/Hayır (ESC) ayarı.
  - Negatif şönt akımı kesmesi.
  - Kalibrasyon ve prototip testleri.
