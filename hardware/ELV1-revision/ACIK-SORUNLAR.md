# ELV1 revision — açık sorunlar

Son güncelleme: 2026-12-26 (op-amp sıfırlama Q9/Q10, Gemini Neon ortak incelemesi). Önceki: 2026-12-22. `ELV1-koruma-v4.2` (`TLV1811DBVR`) ana şemaya aktarıldı; eski `PC817C` koruma bloğu [ELV1-eski-koruma-blogu.kicad_sch](ELV1-eski-koruma-blogu.kicad_sch) dosyasına arşivlendi.
Çözülen maddeyi bu listeden silip altta "Kapananlar" bölümüne taşı.
Şu an şemaya odaklanılıyor. PCB daha sonra baştan çizilecek; PCB maddeleri o zamana kadar bekler.

## 1. Satın alma / teyit

- Tam liste: [SATIN-ALMA-LISTESI.md](SATIN-ALMA-LISTESI.md). Eksikler, BOM eldeki parça listesiyle karşılaştırılarak bulundu.
- **R151 11K:** TPSI3052 datasheet'i %1 istiyor. Eldeki R98 "11K" toleranssız kayıtlı; poşet veya faturadan %1 olduğunu teyit et.
- **TLV1811DBVR eşik direnç toleransları:** `R155` (47K), `R88` (150K), `R166` (47K) `%0,1`, `R158` (511K), `R161` (6,8M), `R167` (15K) `%1` olmalı (%5 takılırsa POR marjı bozulur). Bölücüler (`R103/R104`, `R118/R119`, `R156/R157`, `R160`) `%0,1`.
- 5.1K R136 değerinin kendisi kullanıcı kararıyla ertelendi. Gücü 0,5 W'a çıkarıldı.
- **U29 TLV1811DBVR (NON-L!) kontrolü:** Montaj öncesi paketin `TLV1811DBVR` (NON-L) olduğunu teyit et; `TLV1811LDBVR` V+/V− pinleri terstir.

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
- **USB izolasyon bölgesi:** USB_GND tarafı (U15, U12, Y1, C39/C41/C42/C44/C58, R50/R52, C101, U30'un 1–4 numaralı ayakları) ayrı bölgede. Kart GND'si ile arasında, U30'un altı dahil, bakır yok; boşluk en az 2 mm. U30'un iki ayak sırası arası (~4 mm) bariyerin kendisi. J6'da (2,0 mm adım) USB pinleri ile kart pinleri arası ped boşluğu ~0,8 mm: istisna, bakır dökümü yok, maske köprüsü ve flux temizliği şart.
- **U29 (TLV1811DBVR) yerleşimi:** `C103` (100 nF) `U29.5 (V+)` ile `U29.2 (V-)` pinlerine ≤ 3 mm mesafede; `R161` (6,8 MΩ), `R158` (511 kΩ), `R88` (150 kΩ) ve `IN+`/`IN−` yolları kısa ve lehim sonrası flux'tan iyice temizlenmiş olmalı (yüksek empedanslı düğümlerde flux kaçağı eşiği kaydırır). `D25/D35/C104` kelepçe düğümü kısa yolla GND düzlemine bağlanmalı.

- **Op-amp bloğu yerleşimi (26.12):** Q9/Q10 U7/U8 ve R18/R19 ısı kaynaklarından uzak (sıcakta kaçak artar), U4'ün − pinlerine yakın, − düğümü izleri kısa ve temiz (yüksek empedanslı integratör düğümü, flux kaçağı ofset yapar). R9/R11 kolu ve ADS'ye giden R25/R27 kolu NT1/NT3 Kelvin noktasından ayrı ayrı çıksın (ortak izden dallanma sıfır kalibrasyonuna ofset ekler).
- **C18/C19 dielektrik:** 10 nF **C0G/NP0** (≥ 25 V) kullan. X7R 12 V DC bias altında kapasite kaybeder, döngü ve iniş zamanı değişir.

## 3. İsteğe bağlı iyileştirmeler

- `R167` (15 kΩ %1): masa testinde 169/169 temiz geçti (`−238 mV` eşik, `−1 V`'ta `30,2 µs`, `60 °C` worst-case `POR = +22 mV`). Kart içi ortam sıcaklığı > 60 °C / 85 °C olacaksa worst-case `POR` pozitifliği (`+13,6 mV`) için `R167 = 14 kΩ %1` (`−298 mV` eşik) seçilebilir.
- D27 1N4148W kalacak. Schottky'nin sıcaktaki sızıntısı R150 220K üzerinden EN'i yanlışlıkla "1" yapabilir.
- Harici rezistif yük modu (2026-12-25 konuşuldu, şimdilik yapılmayacak; ileride boş pinlerle modifikasyon olabilir). Fikir:
  - Harici direnç VCC LINE ile U7/U8 drain'leri arasına seri girer, korumaların hepsinin arkasında kalır. MOSFET'ler akımı ayarlamaya devam eder. 10 A sınırı aynı kalır, toplam güç ~300 W'a çıkabilir.
  - Mod seçimini K4 yapar (K3 ile aynı HLS-14F2L, SPDT). Yalnızca akımsız anahtarlanır ve acil kesmede kullanılmaz.
  - U21 AIN3 (şu an GND'de) DRAIN SENSE olarak kullanılır. R değeri küçük test akımıyla ölçülür: (VCC LINE − DRAIN) / I.
  - Harici uçlara paralel Schottky konur. Tel sargılı direncin endüktansı akım kesilince drain'de sıçrama yapar.
  - Sürme için boş bir GPIO gerekir. Konnektörü ve pini kullanıcı seçecek.
  - Kontrol edilecek: rölenin NC kontağı 10 A'i taşıyabiliyor mu.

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

## Kapananlar (2026-12-25)

- **Op-amp sıfırlama Q9/Q10 (Infineon BSS138N + gate seri R170/R171 1K, 26.12; 25.12'deki R168/R169 100K yerine):** C18/C19'a paralel, G = DAC CONTROL (PC6), D = U4 çıkışı, S = U4 −. PC6 HIGH / resette op-amp takipçi olur, çıkış µs içinde 0 V; boşta offset yüzünden 12 V'a kayıp U27/U28 açılırken darbe yapması önlendi. PC6 LOW iken döngüye etkisi yok (R168/R169'daki %1 kazanç hatası, PC6 V_OL kaynaklı ~4–8 mA başlama eşiği ve GND gürültüsü girişi de kalktı). Gemini Neon incelemesiyle (26.12) birlikte: Adım 0 öncesi PC6 ≥ 1 ms HIGH, normal durdurmada ve CC senaryosu 0 A adımında DAC rampası + PC6 HIGH rehbere yazıldı. ERC 0 hata. İkinci Gemini Neon incelemesiyle: IRLML6344 yerine BSS138N (kaçak 1 µA → 0,1 µA @ 25 °C, eşik 0,5 → 0,6–1,4 V, Ciss ~650 → ~41 pF); gate'ler PC6'ya doğrudan bağlıyken takipçi faz payı 38–54°'ye düşüyordu, R170/R171 ile ~79°. Normal durdurma rampası 3–5 ms, kalibrasyonda PC6=HIGH, ESC modunda PC6=LOW dönüşü rehbere yazıldı.
- **ERC uyarıları temizlendi (26.12):** 6 `lib_symbol_mismatch` uyarısı. U20 STM32G071CBT6 ve U1 ESP32-C3 SuperMini için şemadaki semboller proje kütüphanelerine (`ELV1_Local`, `ESP32_C3_SuperMini`) geri yazıldı; pin yerleri kütüphanedekinden farklıydı, şemayı kütüphaneden güncellemek telleri koparırdı. `ELV1_Local` KiCad 10 biçimine yükseltildi (diff büyük ama diğer sembollerin içeriği aynı). C96–C99'un özel `C_Small_N` önbellek kopyaları standart `Device:C_Small`'a bağlandı (pinler aynı). Netlist değişmedi; ERC 0 hata, 0 uyarı.
- **Son inceleme (3 × Gemini Neon: şema geneli, op-amp, MCU; 26.12) sonrası şema değişiklikleri:** PA1 /ESP_RX R174 10K pull-up (ESP yokken giriş boşta kalıyordu, kullanıcı kuralı), PA0 /ESP_TX R176 10K pull-up (kullanıcı ekledi), PB6 /TX R175 10K pull-up (MCU reset/programlamada ADuM1201 girişi boşta kalmasın), R42 100R kaldı (kullanıcı kararı: kısa devre koruması; harici porta tek sensör), R60 10K → 12K (~0,57 A; sıcak kasada F6/F8 PTC payı), C54/C55 22 pF → 27 pF C0G (Y2 CL 18 pF), VBAT /MCU VDD'ye taşındı (AN5096), panel butonlarına R172/R173 1K + C105/C106 100 nF, değer alanları (C18/C19 "10nF C0G 50V", R4 "750R 1%", R2 "22K 1%"), footprint birliği (D26 SOT-23, FB3/FB4 ve D13 HandSolder). Netlist yalnızca bunlar kadar değişti, ERC 0 hata. Rehberler güncellendi; mekanik rehberdeki eski 30 V bilgileri 40 V yapıldı.
- **IRLML6344 footprint birliği:** Q4/Q6 SOT-23-3 (MO-178) → `Package_TO_SOT_SMD:SOT-23` (JEDEC TO-236AB, IRLML6344 Micro3 kılıfı); artık tüm IRLML6344'ler aynı footprint'te.
- **R4 1K → 750R (kullanıcı):** DAC tam skala ~5,44 A/kanal (toplam ~10,9 A); donanım tavanı F5'in sürekli sınırının altında. 5 A/kanal kodu ≈ 3765. Firmware rehberi güncellendi.
- **J12 EXTRA PINS (kullanıcı):** boş MCU pinleri (PC13–15, PD0–3, PA5, PA8, PA2) + 5 V / 3,3 V / GND 2×7 başlığa çıktı. ERC'deki bağlanmamış pin hataları kalktı.
- **FAN3:** J5 (PicoBlade 2 pin), Q7, D17, R87, R90 eklendi; `/FAN CONTROL 3` kullanıcı tarafından PB2'ye bağlandı. Tach yok. Rehberler güncellendi.
- **TVS'ler çıkarıldı:** D31 (SMBJ24A, /20V), D32 (SMBJ5.0A, +5V), D33 (SMBJ15A, +12V) kullanıcı kararıyla şemadan çıkarıldı (satın alınmadı). Rehberler ve satın alma listesi güncellendi. Besleme raylarında artık aşırı gerilim koruması yok; LRS-50-24 potu 24 V'ta kalmalı.
- **Rehber–şema son kontrolü:** güncel netlist ile firmware/mekanik rehber, satın alma listesi ve şema tabloları karşılaştırıldı. Düzeltilenler: J4 pin dizilimi (buton 1 J4.15/17/19 → PC7, buton 2 J4.16/18/20 → PB3, encoder, LCD, GND), PB3 artık boş değil, DS18B20 harici prob J6.12/14/16, BNC J6.2/J6.4 (J5 artık FAN3), J6 özeti, C100, op-amp geri beslemesi (R9/R11 1K), optokuplör ifadesi (U29), şönt testi notu, USB-A PTC maddesi, 1K/10K/220K/SS14/IRLML6344/J5 adetleri.

## Kapananlar (2026-12-24)

- **J6 FRONT PANEL 2 tabloları:** J4'teki gibi pin tablosu ve kablo grubu tablosu şemaya eklendi (1/3/5/7 UART, 9/11/13/15 USB şarj, 2/4 osiloskop, 6/8/10 ek GND, 12/14/16 harici DS18B20).
- **GND loop PTC'leri:** `F6` + `F8` paralel `FSMD050-24-1206R` (eldeki parça; çift ~1 A tutma, 24 V) USB-A şarj GND dönüşünde (J6.13/15), bu yüzden `R60` 6,8K → 10K (SY6280 ~0,68 A); `F7` `FSMD010-1206-R` DS18B20 GND dönüşünde (J6.16). J6.6/8/10 doğrudan GND'de kaldı. Netlist: yalnızca bu üç pin PTC üzerinden GND'ye gidiyor. FSMD050-24 24 V'luk: DUT − kablosu çıkarsa aşılabilir, USB-A kullanım kısıtı geçerli; ERC 10 hata / 6 uyarı, önce ve sonra aynı.

## Kapananlar (2026-12-22)

- **0–40 V Donanımsal Ters Polarite (`ELV1-koruma-v4.2` → `ELV1 revision.kicad_sch`):** Eski `PC817C` optokuplör bloğu [ELV1-eski-koruma-blogu.kicad_sch](ELV1-eski-koruma-blogu.kicad_sch) dosyasına arşivlendi; ana şemaya TI `TLV1811DBVR` (NON-L) + Fig.8-17 pozitif kaydırma (`R155 47K 0,1%`, `D25/D35 1N4148W`, `C104 100pF NP0`, `R88 150K 0,1%`, `R158 511K 1%`, `R161 6,8M 1%`, `R166 47K 0,1%`, `R167 15K 1%`, `C103 100nF X7R`, `D27 1N4148W`, `R89 100R`) eklendi.
  - **Masa doğrulaması (delikli plaket, `D24` TVS olmadan, yük tarafında canlı `ELV1` bağlı):** `−30 V / 12 A` kaynakla `169/169` temiz kesme (`114` canlı `ST=ON`, `40` `STARTING`, `15` `IDLE`), `0` MCU reset, `0` ADC/UART hatası; skop: `−30 V`'ta `4,8 µs / 17,3 A` (`20 µs` toplam sönüm), `−2 V`'ta `16,5 µs / 5,9 A`, `−1 V`'ta `30,2 µs / 3,26 A`. Eski `PC817C` düşük voltaj kör bölgesi (~−1,5…−5 V) tamamen kapandı (`−238 mV` donanım kesmesi).
  - **Netlist ve ERC:** Yeni koruma bloğu kalan devreyle (`PB1/EXTI1`, `PB12/OUT CONTROL`, `PB8/RELAY CONTROL`, `U19 TPSI3052`, `D26/U21 ADS1115/PA3`, `R136` BNC, `R163` 1K boşaltma, `R18/R19` 20 mΩ şöntler) tam uyumlu; ERC yeni hata/uyarı oluşturmadı (`15` mevcut bağlanmamış pin hatası + `5` mevcut kütüphane uyarısı).

## Kapananlar (2026-12-14)

- **K3 → Helishun HLS-14F2L-DC12V-C:** HF115F'in muadili, pin sırası aynı (NC bobin yanında, orta COM, uç NO). Ped aralığı biraz farklı (15,24/5,08/7,6 mm; HF115F footprint'i 15,12/5,04/7,56), bu yüzden yeni footprint `myRELAY:Relay_SPDT_Helishun_HLS-14F2` yapıldı. Bobin 270 Ω, ~44 mA (Q8 için sorun yok). Ortam sınırı 70 °C.
- **Şönt 0,02 Ω (R18/R19 VMS-R020, kanal başına tek):** akım ayar ölçeği 2,5 kat büyümüştü (15 A/kanal). R4 2,2K → 1K yapıldı: DAC tam skalası ~143,5 mV = 7,2 A/kanal (toplam 14,3 A), 1,75 mA/LSB. ADS1115 PGA ±0,256 V. Firmware rehberi güncellendi.
- **Koruma v3.2 incelemesi** (`hardware/ELV1-koruma-v3/`): devrede hata yok. Test adım 7'deki 9–13 µs sadece komparatör gecikmesi; TPSI3052 ve gate boşalması eklenir. TASARIM.md'deki şönt −5,9 V notu eski 0,05 Ω'a göre.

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
- **U30 ADuM1201** dijital izolatör (SOIC-8). 10.12'de 2× 6N137S + Q9 (eski optokuplör devresindeki Q9; bugünkü Q9 BSS138N değil) + 5 direnç yerine konuldu; kart sadeleşti. Çip CJMCU-1201 modülünden sökülecek.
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
