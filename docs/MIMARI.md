# Mimari ve Genişletme Rehberi

Bu belge, projenin nasıl katmanlara ayrıldığını ve **bir şeyi değiştirmek veya eklemek için nereye dokunulacağını** anlatır.

## Temel ilke: tek kaynak

Davranışı belirleyen kod **tek bir yerde** durur ve her yerde aynısı derlenir:

| Kod | Nerede derlenir |
|---|---|
| `protocol/` — paket yapısı, CRC, mesajlar (C99) | AVR firmware, PC core, simülatör |
| `firmware-app/` — test akışı, komutlar, PID (C++98) | AVR firmware, PC simülatörü |

Bu yüzden simülatör firmware'in bir **benzeri değil, kendisidir**. Firmware'de bir davranış değişince simülatör, testler ve arayüz otomatik olarak aynı davranışı görür.

## Katmanlar

```
                 ┌─────────────────────────── PC / Qt cihaz ───────────────────────────┐
                 │                                                                     │
   Kullanıcı ──► │  gui-qt (Qt)                                                        │
                 │    │                                                                │
                 │    ▼                                                                │
                 │  core: wt::Device ── wt::TestSession                                │
                 │    │                                                                │
                 │    ▼                                                                │
                 │  ITransport ──┬── SerialTransport (QSerialPort) ─────────┐          │
                 │               └── SimulatorTransport                     │          │
                 │                      └── SimulatedDevice                 │          │
                 │                            ├── firmware-app/App  ◄─ AYNI KOD        │
                 │                            └── SimHal + motor modeli     │          │
                 └──────────────────────────────────────────────────────────┼──────────┘
                                                                     UART 115200
                 ┌──────────────────────── AVR (Mega 2560) ─────────────────┼──────────┐
                 │  firmware-app/App  ◄─ AYNI KOD ◄─────────────────────────┘          │
                 │    │ Hal arayüzü                                                    │
                 │    ▼                                                                │
                 │  AvrHal ── MotorDriver (PWM, ADC, encoder) ── SysTick ── Uart0      │
                 │                                                                     │
   Butonlar ───► │  Menu/Manager ── LCD (TestPage: App'in durumunu gösterir)           │
                 └─────────────────────────────────────────────────────────────────────┘
```

| Katman | Sorumluluk | Bağımlılık |
|---|---|---|
| `protocol/` | Paket yapısı, CRC, mesaj kodlama | Yok (C99) |
| `firmware-app/` | Komut tablosu, test akışı, zamanlama, PID | Sadece `protocol/` ve `Hal` arayüzü |
| `firmware/…/Hardware` | AVR register'ları, pinler, kesmeler (Arduino kütüphanesi yok) | Sadece avr-libc |
| `firmware/…/Menu` | LCD menüsü, butonlar | `firmware-app`, `Hardware/Lcd` |
| `core/` | PC tarafı cihaz modeli, kayıt / analiz, simülatör | `protocol/`, `firmware-app/` (Qt yok) |
| `gui-qt/` | Ekran ve kullanıcı etkileşimi | `core/`, Qt |

**Kural:** Bir katman sadece altındakini bilir. `firmware-app` AVR'yi bilmez, `core` Qt'yi bilmez.

## Nasıl yapılır

### Yeni bir komut eklemek (ör. "sensör kalibrasyonu")

1. `protocol/wt_protocol.h` — `WT_CMD_CALIBRATE` kodunu ve gerekiyorsa payload yapısını, encode/decode fonksiyonlarını ekle.
2. `firmware-app/App.h` — `void cmdCalibrate(const wt_frame_t& f);` bildirimini ekle.
3. `firmware-app/App.cpp` — `kCommands` tablosuna `{ WT_CMD_CALIBRATE, <uzunluk>, &App::cmdCalibrate }` satırını ve fonksiyonun kendisini ekle.
4. `core/include/wt/Device.h` ve `.cpp` — `uint8_t calibrate(...)` gönderen fonksiyonu ekle. Yeni bir cevap mesajı varsa `handleFrame` içinde işle.
5. `tests/test_main.cpp` — simülatörle bir test yaz. Simülatör aynı firmware kodunu çalıştırdığı için bu test, karttaki davranışı da test eder.
6. `docs/PROTOKOL.md` — tabloya ekle.

Geriye uyumsuz bir değişiklikse `WT_PROTOCOL_VERSION` değerini artır.

### Yeni bir test modu eklemek (ör. "basamak testi")

1. `protocol/wt_protocol.h` — `WT_MODE_STEP`.
2. `firmware-app/App.cpp`:
   - `startTest`'teki aralık kontrolünü genişlet,
   - `poll()` içine hedef üretimini ekle (otomatik süpürme bloğuna benzer),
   - `stopTest`'te nasıl duracağını belirle (park / fren).
3. `core/include/wt/Types.h` — `TestMode::Step` ve `toString`.
4. `gui-qt/MainWindow.cpp` — bir buton.
5. `firmware/…/Menu` — LCD'de de olsun istenirse `Item.cpp`'ye menü satırı ve `Manager::right()`'a bir `case`.

### Kontrol algoritmasını değiştirmek

`firmware-app/PositionController.*` tek başına bu işi yapar. Girdi pozisyon ve hedef, çıktı yön ve PWM'dir. Yeni bir algoritma için bu sınıfı değiştirmek yeterlidir; App, HAL ve protokol etkilenmez.

1. Önce simülatörde dene: `wt_tests` ve arayüz.
2. Sonra karta yükle.

Simülatörün motor modeli gerçeği yansıtmaz. Simülatör akışı doğrular, ince ayarı doğrulamaz.

### Ayar değiştirmek (zamanlama, aralık, varsayılan PID)

| Ayar | Dosya |
|---|---|
| Davranış: hedef aralığı, kontrol periyodu, otomatik test hızı, telemetri, PID varsayılanları | `firmware-app/wt_fw_config.h` |
| Donanım: pinler, PWM frekansı, baud hızı, LCD yenileme | `firmware/WastegateFirmware/Hardware/Board.h` |

### Başka bir kart veya sürücüye geçmek

1. `wtfw::Hal` arayüzünü gerçekleştiren yeni bir sınıf yaz. AVR için örnek: `AvrHal`. Arayüzde beş fonksiyon var: `millis`, `readPositionAdc`, `setMotor`, `takeEncoderSteps`, `serialWrite`.
2. Ana döngüde seri baytları `app.onSerialByte()`'a ver ve `app.poll()`'u sürekli çağır.

`firmware-app` ve `protocol` olduğu gibi kopyalanır; dinamik bellek, STL veya istisna (exception) kullanmazlar.

### PC tarafında başka bir bağlantı türü (TCP, Bluetooth, USB-HID …)

`wt::ITransport` arayüzünü gerçekleştir. Örnek: `gui-qt/SerialTransport`. Gelen baytları `deliver()` ile ver; `Device` gerisini halleder.

### Arayüzü değiştirmek / Qt'li cihaza taşımak

`core` Qt'ye bağımlı değildir. Yeni bir arayüz (Qt Quick / QML, gömülü ekran, komut satırı aracı) aynı `wt::Device` ve `wt::TestSession`'ı kullanır. İş mantığı arayüze taşınmamalıdır.

## Doğrulama

| Ne | Nasıl |
|---|---|
| Protokol + firmware mantığı + PC core | `wt_tests` (ctest). Simülatör gerçek firmware kodunu çalıştırır |
| Arayüz | Port listesinden "Simülatör (cihazsız)" |
| Firmware derlemesi | Atmel Studio (Build). Ortak dosyalar projeye **bağlantı** olarak eklidir (`Shared` klasörü) |
| Gerçek kart | Firmware'i yükle, arayüzden COM portunu seç |
