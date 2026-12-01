# WastegateTester

Wastegate & Sensör Test Cihazı — **firmware + C++ core + Qt arayüz**, tek depo.

> **English:** Test bench for turbocharger wastegate actuators and position sensors:
> ATmega2560 firmware, a shared serial protocol, a Qt-free C++17 core with a
> simulator, and a Qt 6 desktop application. The API documentation is in
> English (see [Dokümantasyon](#dokümantasyon)); licensed under
> [GPL-3.0-or-later](LICENSE).

- **Tek kaynak:**
  - Protokol (`protocol/`) ve firmware uygulama mantığı (`firmware-app/`) hem AVR'de hem PC'de **aynı dosyalardan** derlenir.
  - Simülatör, firmware'in bir benzeri değil, **kendisidir**.
- **Core** (`core/`) saf C++17'dir ve Qt'ye bağımlı değildir. İleride Qt'li gömülü bir cihazda aynen kullanılabilir.
- **Arayüz** (`gui-qt/`) yalnızca gösterim ve kullanıcı etkileşimi içerir.
- **Kartsız çalışma:** Port listesinden "Simülatör (cihazsız)" seçilir.

Katmanlar ve "şunu eklemek için nereye dokunurum" rehberi için: **[docs/MIMARI.md](docs/MIMARI.md)**

## Klasör yapısı

```
WastegateTester/
├── protocol/                ORTAK  (C99)   paket, CRC, mesajlar
├── firmware-app/            ORTAK  (C++98) App: komut tablosu, test akışı, zamanlama
│   ├── wt_fw_config.h              davranış ayarları (PID, süreler, aralıklar)
│   ├── Hal.h                       donanım arayüzü (5 fonksiyon)
│   ├── PositionController.*        PID + sürüş kararı
│   └── App.*
├── firmware/                AVR (Atmel Studio 7)
│   ├── WastegateFirmware.atsln
│   └── WastegateFirmware/
│       ├── Hardware/   Board.h (pinler), AvrHal, MotorDriver, SysTick, Uart0, Lcd
│       └── Menu/       LCD menüsü ve test ekranları
├── core/                    PC (C++17): Device, TestSession, SimulatedDevice
├── gui-qt/                  Qt 6 Widgets arayüzü
├── tests/                   core + firmware mantığı testleri
├── docs/                    MIMARI.md, PROTOKOL.md, doxygen/ (API dokümantasyonu ana sayfası)
├── Doxyfile                 Doxygen ayarları
├── LICENSE                  GPL-3.0
├── THIRD_PARTY_NOTICES.md   üçüncü parti yazılımlar ve lisansları
├── CONTRIBUTING.md · CHANGELOG.md
└── .github/workflows/       CI (derleme, test, dokümantasyon) ve GitHub Pages
```

## PC tarafı — derleme

### Gereksinimler

- **Qt 6.2 veya üstü**, Widgets modülüyle.
- **Qt Serial Port** modülü (*Maintenance Tool → Qt 6.x → Additional Libraries*).
  - Kurulu değilse proje yine derlenir, ama arayüz yalnızca Simülatör'ü gösterir.
- **CMake 3.16 veya üstü**.
- **Derleyici:** MinGW veya MSVC.

### Qt Creator ile

1. `CMakeLists.txt` dosyasını aç.
2. Kit seç.
3. **Ctrl+R** ile derle ve çalıştır.

### Komut satırı ile

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.11.1/mingw_64
cmake --build build
ctest --test-dir build
```

Seçenekler:
- `-DWT_BUILD_GUI=OFF`: sadece core ve testler derlenir.
- `-DWT_BUILD_TESTS=OFF`: testler derlenmez.

## Firmware — derleme ve yükleme

1. **Atmel Studio 7**'de `firmware/WastegateFirmware.atsln` dosyasını aç.
2. *Solution Explorer*'daki **Shared** klasöründe ortak dosyalar görünür. Bunlar `protocol/` ve `firmware-app/` klasörlerine **bağlantıdır**, kopya değil. Klasör yapısı bozulmamalı: `firmware/` ile bu iki klasör aynı üst klasörde durmalı.
3. **Build** ile derle. Beklenen boyut: flash yaklaşık 12,5–13 KB (%5), RAM yaklaşık 750 B (%9).
4. Kendi yükleme yönteminle karta yükle.
   - Arayüz seri portu açıkken yükleme yapılamaz; önce arayüzde **Bağlantıyı kes**.

Önceki firmware (`dc_positioning_2560`) bu deponun git geçmişinde duruyor: `step-01`, `step-02`, `step-03` etiketleri. Yeni firmware, `step-03`'ün pinlerini ve donanım yapısını aynen kullanıyor.

**Arduino kütüphanesi kullanılmaz.** Donanıma doğrudan register'larla erişilir:

| Dosya | Görev | Yerine geçtiği |
|---|---|---|
| `Hardware/Board.h` | Pinler AVR port/bit olarak (yanında kart etiketi: D12, A9 …) | `pins_arduino.h`, `pinMode` |
| `Hardware/Uart0.*` | USART0, kesmeli RX (64 B) / TX (128 B) tamponları | `HardwareSerial` (`Serial`) |
| `Hardware/Lcd.*` | HD44780 4 bit, sadece yazma | `LiquidCrystal` + `Print` |
| `Hardware/MotorDriver.*` | Timer1 PWM, ADC (free running), INT1 encoder, L298N | `digitalWrite`, `adc.*` |
| `Hardware/SysTick.*` | Timer2 ile 1 ms zaman tabanı | `millis()` |
| `Hardware/CxxSupport.cpp` | `__cxa_pure_virtual` | Arduino `abi.cpp` |

`F_CPU` değeri `Board.h`'de tanımlıdır ve bu dosya `util/delay.h`'tan önce dahil edilir.

### Firmware 2.0'da değişenler (1.56'ya göre)

| Konu | Önce | Şimdi |
|---|---|---|
| Kontrol | LCD menüsüne gömülü | Ortak `App` katmanında; LCD ve PC **aynı** testi görür ve kontrol eder |
| Seri port | Yok | 115200 baud, [protokol v1](docs/PROTOKOL.md), telemetri 50 ms |
| Kontrol döngüsü | Ana döngü ne hızlıysa (LCD yazmaları dahil) | **Sabit 2 ms** (SysTick, Timer2) |
| LCD | Ham sayılar | Etiketli hedef / konum / PWM / sensör V; 150 ms'de bir yenilenir |
| ADC ve encoder | Sadece test sırasında açık | Her zaman açık; boşta da telemetri gelir. Encoder sadece manuel ve sensör testinde hedefi değiştirir |
| Park etme | Bloklayan döngü | Bloklamaz; bu sırada LCD ve seri port çalışmaya devam eder |
| Otomatik test sonu | IN'ler LOW, EN HIGH | IN'ler HIGH, PWM %100. İkisi de L298N'de hızlı fren |

⚠️ Kontrol döngüsünün zamanlaması değiştiği için **PID değerleri kartta yeniden gözden geçirilmeli**.
- Varsayılanlar `firmware-app/wt_fw_config.h` dosyasında.
- Arayüzdeki **PID** panelinden değerler canlı olarak değiştirilebilir.

## Kullanım

1. **Bağlantı:**
   - Kart takılınca COM portu listede kendiliğinden görünür; "Yenile"ye basmak gerekmez.
   - Port seç ve **Bağlan**'a bas.
   - Mega, port açılınca resetlenir; bağlantı 1–2 saniye içinde kurulur.
2. **Test başlatma:** **Manuel / Otomatik / Sensör** ile başlatılır, **Durdur** ile durdurulur. Test LCD menüsünden de başlatılabilir; arayüz bunu da görür.
3. **Hedef:** Manuel ve sensör testinde hedef arayüzdeki kaydırıcıyla **veya** karttaki encoder ile verilir.
4. **Sonuç:**
   - Test bitince istatistikler gösterilir.
   - **GEÇTİ/KALDI** sadece Otomatik testte değerlendirilir.
   - **CSV olarak kaydet** ile tüm ölçümler dışa aktarılır.

## Durum

| Parça | Durum |
|---|---|
| Protokol (C) | ✅ AVR ve PC'de derleniyor |
| Firmware ortak katmanı | ✅ AVR'de (C++98) ve PC'de derleniyor; simülatör bunu çalıştırıyor |
| AVR firmware 2.0 | ✅ Atmel Studio'da derleniyor; Arduino kütüphanesi yok (12,5 KB / 750 B). simavr emülatöründe seri port, LCD, buton ve encoder ile denendi. ⏳ **Kartta denenmedi** |
| Core | ✅ 16 test / 77 kontrol |
| Qt arayüz | ✅ Windows'ta (Qt 6.11.1 MinGW) derlendi ve simülatörle çalıştı |
| Seri hat (QSerialPort ↔ firmware kodu) | ✅ Sanal seri port çiftiyle uçtan uca denendi: 0 CRC hatası |

## Bilinen konular

Bunlar, ilk firmware'den aynen taşınan kontrol mantığından kaynaklanıyor:

1. **±%10 ölü bölge.**
   - Hata `(pozisyon − hedef) / 2` olarak hesaplanıp `Kp = 5` ile çarpılıyor.
   - Kontrol çıkışı 25'in altında kaldıkça (fren bandı) motor fren yapıyor.
   - P kısmı motoru hedefe ancak yaklaşık %10'a kadar yaklaştırıyor; kalan farkı I kısmı yavaşça kapatıyor.
2. **Park etme motoru en alta indirmeyebilir.** Hedef %20'ye indirilip motor serbest bırakılıyor; ölü bölge nedeniyle motor yolda kalabiliyor.
3. **Integral sınırı (anti-windup) yok.**

Düzeltme yeri: `firmware-app/PositionController.cpp`. Bu tek değişiklik hem kartta hem simülatörde geçerli olur.

## İlgili

- Önceki firmware: git etiketi `step-03` (`git checkout step-03`)
- Pin haritası: `step-03` etiketindeki `DONANIM_REFERANS.md` (`git show step-03:DONANIM_REFERANS.md`); pinler değişmedi. Güncel tanımlar: `firmware/WastegateFirmware/Hardware/Board.h`
- [docs/MIMARI.md](docs/MIMARI.md) · [docs/PROTOKOL.md](docs/PROTOKOL.md)
- [CHANGELOG.md](CHANGELOG.md) · [CONTRIBUTING.md](CONTRIBUTING.md)

## Dokümantasyon

Tüm kaynak kod İngilizce **Doxygen** yorumlarıyla belgelenmiştir (dosyalar, sınıflar, fonksiyonlar, makrolar, protokol mesajları).

```bash
doxygen Doxyfile                    # depo kökünden
# veya
cmake --build build --target docs   # CMake Doxygen'i bulduysa
```

Çıktı: `docs/api/html/index.html` (git'e eklenmez). Sınıf ve include diyagramları için **Graphviz** kurulu olmalı; yoksa Doxygen bir uyarı verir ve diyagramları atlar.

- Windows: [Doxygen](https://www.doxygen.nl/download.html) ve [Graphviz](https://graphviz.org/download/) kurulumlarından sonra `dot`'un PATH'te olduğundan emin olun.
- GitHub'da `.github/workflows/docs.yml` dokümantasyonu her `main` push'unda **GitHub Pages**'e yayınlar. Bir kerelik ayar: *Settings → Pages → Source: GitHub Actions*.
- `.github/workflows/ci.yml` core + Qt arayüzü derler, testleri çalıştırır, firmware'i avr-gcc ile derler (`.hex` çıktısı artifact olarak indirilebilir) ve Doxygen'in uyarısız çalıştığını kontrol eder.

## Lisans

Copyright (C) 2024-2026 Soner Ayar

Bu proje **GNU General Public License v3.0 veya sonrası** (GPL-3.0-or-later) ile lisanslanmıştır; tam metin: [LICENSE](LICENSE). Kısaca: kodu kullanabilir, değiştirebilir ve dağıtabilirsiniz; ancak değiştirilmiş hali dağıtırsanız (cihaza yüklenmiş firmware dahil) kaynak kodunu da aynı lisansla açmanız gerekir.

Kullanılan üçüncü parti yazılımlar (Qt, avr-libc, eski sürümlerdeki Arduino çekirdeği) ve lisansları: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
