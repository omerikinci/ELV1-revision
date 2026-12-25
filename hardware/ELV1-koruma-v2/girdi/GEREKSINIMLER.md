# ELV1 koruma / DUT anahtarlama katı — yeniden tasarım gereksinimleri

Tarih: 02.12.2026. Bu klasör (`hardware/ELV1-koruma-v2/`) yeni bir çalışma
alanıdır. Mevcut proje `hardware/ELV1-revision/` salt okunurdur.

## 1. Cihaz ve kapsam

ELV1 revision, DIY bir DC elektronik yüktür. Test edilen kaynak (DUT) J6
(XT60) konnektörüne bağlanır. Bu iş yalnızca J6 ile yük MOSFET'lerinin
drain hattı (VCC LINE) arasındaki koruma / anahtarlama / ölçüm katını
kapsar. Yük katı (U4 OPA2197, U7/U8 IRFP260N, şöntler, U9 ADS1115) kapsam
dışıdır, sadece arayüzü verilir.

Mevcut akış:
J6.2 (DUT +) → K1 NO → U22/U10 IRFB4110 sırt sırta (ortak source, TPSI3052
U5 ile sürülür) → F2 15 A → VCC LINE → U7/U8 drain → şöntler → GND.
J6.1 (DUT −) kart GND'sine doğrudan bağlı.

## 2. Elektriksel gereksinimler

| Parametre | Değer |
|---|---|
| DUT çalışma gerilimi | 1–30 V. 1 V'ta tam işlev zorunlu, mümkünse 0 V'a kadar. DUT geriliminden beslenen ve düşük gerilimde çalışmayan devre kabul edilmez |
| DUT akımı | 10 A sürekli (iki kanal toplamı) |
| DUT gücü | 150–160 W hedef |
| Yanlış bağlantı dayanımı | ±60 V hedefi (ters polarite veya aşırı gerilim), K1 açıkken hasarsız. K1 kapalıyken korunacak düğümleri ayrıca belirt |
| Ters polarite | Bağlanmadan önce algılanmalı ve yük etkinleşmemeli. Bağlıyken kutup değişirse (kablolar canlı sökülüp ters takılırsa) firmware ile kesme kabul edilebilir (ör. optokuplör → MCU EXTI) |
| Kısa devre olmuş yük MOSFET'i | Seri elektronik anahtar, U7/U8'den biri kısa devre olsa bile 10 A'i iki yönde kesebilmeli. Bu yüzden ideal diyot denetleyicileri (LM74700 gibi) reddedildi: ileri yönde kesemez, 3 V altında çalışmaz |
| Fiziksel ayırma | K1 HF115F/012-1ZS3 (12 V bobin) kalacak, normalde akım sıfırken açılır, acil durumda son çare |
| Ön ölçüm | K1 açıkken J6 gerilimi ve polaritesi ölçülmeli (DUT var mı, 1–30 V mu, ters mi, 30 V üstü mü). Şu an TLP222A + ADS1115 U21 AIN2 (ofset bias ile negatif de okur) |
| LOAD VOLTAGE | K1 sonrası gerilim ölçümü, ana gerilim ölçümü: U21 AIN0 ve STM32 PA3. 47k/3,3k %0,1 bölücü. Düşük sızıntılı clamp |
| Yol kontrolü | Yük başlamadan K1 → anahtar → F2 yolunun açık olmadığını doğrulama (şu an AIN1 VLINE ve AIN3 F2 IN DIV; AIN3 gereksiz bulundu) |
| Yardımcı besleme kaybı | Tüm çıkışlar güvenli duruma (anahtar kapalı, K1 bırakmış) düşmeli. Reset ve açılışta varsayılan kapalı |
| F2 | 15 A sigorta son çare olarak kalır |

## 3. Kullanılabilir besleme rayları ve MCU arayüzü

- /20V: Mean Well LRS-50-24 → D1 → F1, nominal 24 V (21,6–28,8 V).
- +12V (TPS54302), +5V (TPS54302), +3.3V (AP2112K), ADS2 VDD (+3.3V'tan FB5 ile).
- STM32G071: PB12 = OUT CONTROL (anahtar), PB8 = K1 bobini (Q3 üzerinden),
  PB1 = EXTI (şu an POLARITY_OK), PA2 = boşa çıkabilir, PA3 = ADC LOAD VOLTAGE,
  PA4 = /20V SENSE.
- U21 ADS1115 (0x49): AIN0 LOAD VOLTAGE, AIN1 VLINE, AIN2 DUT PRE SENSE,
  AIN3 F2 IN DIV (serbest bırakılabilir).

## 4. Şimdiye kadar alınan kararlar

- U14 MCP6541 + U11 74LVC1G08 polarite komparatör zinciri (~19 parça)
  kaldırılacak. Görevi K1 öncesi ön ölçüm (AIN2) ve isteğe bağlı optokuplör
  (→ PB1) ile karşılanacak.
- TPSI3052 + sırt sırta IRFB4110 kalacak (0 V'ta çalışır, iki yönde keser).
  Daha az parçalı bir alternatif önerebilirsin ama bu iki özelliği korumalı.
- R97 (DUT SENSE geri okuma) ve AIN3 F2 IN DIV (R133, R134, R108, C78)
  gereksiz bulundu.
- Mevcut blok yaklaşık 62 parça. Bizim sadeleştirme önerimiz ~38–43 parça.
  Hedef: mevcut bloktan daha az parça, mümkünse bu önerinin de altında.

## 5. Önceki incelemede bulunan ve tekrarlanmaması gereken sorunlar

- MCP6541 (tR ~0,85 µs) → SN74LVC1G08 (Δt/Δv en fazla 10 ns/V) yavaş kenar ihlali.
- D2 BAT54S sızıntısı sıcakta LOAD VOLTAGE'ı bozar → BAS70-04 (D17'de zaten var).
- U23 TLP222A LED akımı ADS2 VDD'den çekiliyor, AIN2 ofsetini kaydırıyor → +3.3V'tan beslenmeli.
- R129 22 kΩ 0805, ±60 V'ta ~164 mW harcar (0805 sınırı 125 mW).
- ELV1 (eski sürüm) LTV-817 LED'i normal polaritede DUT geriliminin tamamıyla
  ters zorlanıyordu (LED VR en fazla 6 V) → seri diyot gerekir.
- IRLML6344 VDS 30 V. Röle bobini 24 V'a geçirilirse kapanma geriliminde sorun çıkar.
- DUT hattında TVS yok; eklenecekse çift yönlü ve K1 sonrasına (ters polarite nedeniyle).
- MCU kilitlenmesi + canlı ters takma gibi çift arızalarda F2 son çaredir.

## 6. Parça kısıtı

- Öncelik `stok-elde-olan-parcalar.txt` listesindeki parçalar (kullanıcı
  bunları sipariş etti). Elde olan bir parçayı kullanmak, yeni parçadan iyidir.
- Yeni parça gerekiyorsa **yalnızca Özdisan'da (ozdisan.com) satılan** bir
  parça olmalı. Her yeni parça için Özdisan ürün bağlantısını ver ve stok
  durumunu kontrol et. Doğrulayamadıysan "doğrulanamadı" yaz.
