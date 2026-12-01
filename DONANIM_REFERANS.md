# Wastegate & Sensor Test Cihazı — Donanım Referansı

**Proje:** `dc_positioning_2560`
**Kart:** Arduino Mega 2560 (ATmega2560 @ 16 MHz)
**Yazılım sürümü (açılış ekranı):** ver: 1.56.2403
**Son güncelleme:** 30.11.2026

> Bu dosyadaki tüm pin ve değerler `Hardware/Board.h` dosyasından alınmıştır.
> Kodda değişiklik yapılırsa bu dosya da güncellenmelidir.

---

## 1. Pin Haritası

### 1.1 LCD (20x4, HD44780, 4-bit mod)

| LCD pini | Mega pini | AVR portu | Not |
|---|---|---|---|
| RS | **D6** | PH3 | |
| E (EN) | **D5** | PE3 | |
| D4 | **D7** | PH4 | |
| D5 | **D8** | PH5 | |
| D6 | **D9** | PH6 | |
| D7 | **D10** | PB4 | |
| RW | **GND** | — | Kodda kullanılmıyor, toprağa bağlanmalı |
| VSS / VDD | GND / 5V | — | |
| V0 (kontrast) | 10k pot orta ucu | — | Potun uçları 5V ve GND |
| A / K (arka ışık) | 5V (dirençle) / GND | — | |
| D0–D3 | boş | — | 4-bit mod |

### 1.2 Butonlar (aktif HIGH)

| Buton | Mega pini | AVR portu | Görev |
|---|---|---|---|
| SOL | **D14** | PJ1 | Geri / çalışan testi durdur |
| YUKARI | **D15** | PJ0 | Menüde yukarı |
| AŞAĞI | **D16** | PH1 | Menüde aşağı |
| SAĞ | **D17** | PH0 | Seç / testi başlat |

**Bağlantı:** Butonun bir ucu **5V**'a, diğer ucu Mega pinine. Aynı pin **10k dirençle GND'ye** (pull-down).
Kod iç pull-up kullanmaz; direnç olmazsa pin boşta kalır ve menü kendi kendine kayar.
Butonlar **bırakıldığında** algılanır (release mode).

### 1.3 Rotary Encoder

| Encoder pini | Mega pini | AVR portu | Not |
|---|---|---|---|
| CLK | **D20** | PD1 / **INT1** | Kesme pini — başka pine taşınmamalı |
| DT | **D19** | PD2 | Kesme içinde okunur |
| + / GND | 5V / GND | — | |

İç pull-up açılmıyor. KY-040 gibi dirençli modül kullanılabilir; çıplak encoder için CLK ve DT'ye **10k pull-up** eklenmeli.
Encoder aralığı: **20 – 95** (`ENCODER_MIN` / `ENCODER_MAX`), başlangıç orta nokta **57**.

### 1.4 Motor Sürücüsü (L298N — iki köprü paralel)

| L298N pini | Mega pini | AVR portu | Not |
|---|---|---|---|
| IN1 | **A9** (D63) | PK1 | IN3 ile aynı sinyal |
| IN2 | **A10** (D64) | PK2 | IN4 ile aynı sinyal |
| IN3 | **A11** (D65) | PK3 | |
| IN4 | **A12** (D66) | PK4 | |
| ENA **ve** ENB | **D12** | PB6 / OC1B | PWM; ENA/ENB jumper'ları çıkarılıp ikisi de D12'ye |
| GND | GND | — | **Arduino ile ortak toprak zorunlu** |
| +12V | Motor besleme | — | |

**Motor bağlantısı (köprüler paralel):**

- **OUT1 + OUT3** birleştirilir → motorun bir ucu
- **OUT2 + OUT4** birleştirilir → motorun diğer ucu

> ⚠️ Çapraz bağlanırsa iki köprü birbirine karşı sürülür ve kısa devre olur.

**Yön:** Motor sensör konumunu hedeften uzaklaştırıyorsa motorun iki ucu yer değiştirilir.

### 1.5 Pozisyon Sensörü (geri besleme)

| Sinyal | Mega pini | AVR portu | Not |
|---|---|---|---|
| Sensör çıkışı (0–5V) | **A0** | PF0 / ADC0 | |
| Besleme | 5V / GND | — | |

### 1.6 Kullanılmayan / boş pinler

- D0 / D1: USB seri (boş bırakılmalı)
- D18, D21: kodda kullanılmıyor

---

## 2. Bağlantı Özeti (tek bakışta)

| Mega pini | Bağlanan |
|---|---|
| D5 | LCD E |
| D6 | LCD RS |
| D7 | LCD D4 |
| D8 | LCD D5 |
| D9 | LCD D6 |
| D10 | LCD D7 |
| D12 | L298N ENA + ENB (PWM) |
| D14 | Buton SOL |
| D15 | Buton YUKARI |
| D16 | Buton AŞAĞI |
| D17 | Buton SAĞ |
| D19 | Encoder DT |
| D20 | Encoder CLK |
| A0 | Pozisyon sensörü |
| A9 | L298N IN1 |
| A10 | L298N IN2 |
| A11 | L298N IN3 |
| A12 | L298N IN4 |

---

## 3. Zamanlayıcı ve Çevre Birimi Ayarları

### 3.1 Timer1 — Motor PWM

| Parametre | Değer |
|---|---|
| Mod | 9 — Phase & Frequency Correct PWM, TOP = OCR1A |
| Prescaler | 1 |
| Çıkış | OC1B (D12), non-inverting |
| **PWM frekansı** | **20 kHz** (`PWM_FREQ_HZ`) |
| TOP (OCR1A) | **400** = 16 MHz / (2 × 20 kHz) |
| Duty (OCR1B) | 0 – 400 |

**Duty hesabı:** PID çıkışı yüzde (0–100) olarak hesaplanır, sonra ölçeklenir:

```
OCR1B = yüzde × PWM_TOP / 100
```

| Yüzde | OCR1B |
|---|---|
| %0 | 0 |
| %25 (fren sınırı) | 100 |
| %50 | 200 |
| %100 | 400 |

**Frekansı değiştirmek için:** Sadece `Board.h` → `PWM_FREQ_HZ` değiştirilir; TOP ve duty otomatik ayarlanır.
Önerilen aralık **16 – 30 kHz**. L298N için ~40 kHz üstüne çıkılmamalı.

> Not: Eski sürüm 80 kHz kullanıyordu (TOP = 100). L298N için yüksek olduğundan 20 kHz'e düşürüldü.

### 3.2 Timer5 — Buton okuma

| Parametre | Değer |
|---|---|
| Mod | CTC (mod 4, WGM52), TOP = OCR5A |
| Prescaler | 1024 |
| OCR5A | 249 |
| Periyot | **16 ms** (62.5 Hz) |
| Kesme | `TIMER5_COMPA_vect` — sadece butonları okur, olay bırakır |

16 ms örnekleme aynı zamanda debounce görevi görür.

### 3.3 ADC — Pozisyon ölçümü

| Parametre | Değer |
|---|---|
| Kanal | ADC0 (A0) |
| Referans | AVcc (5V) |
| Prescaler | 128 → ADC saati 125 kHz |
| Mod | Free running, kesmeli (`ADC_vect`) |
| Ortalama | 16 örnek (`ADC_AVG_SHIFT = 4`) |
| Dönüşüm | pozisyon = ham / 1024 × 100 (%5 – %95 arasında sınırlanır) |
| Voltaj (sensör testi) | V = ham / 1024 × 5.0 |

### 3.4 Harici Kesme — Encoder

| Parametre | Değer |
|---|---|
| Kesme | INT1 (D20) |
| Tetikleme | Her kenar (any logical change, `ISC10`) |
| Aktif olduğu testler | Manuel test, Sensör testi (Otomatik testte kapalı) |

---

## 4. PID Kontrol

| Parametre | Değer | Kod |
|---|---|---|
| Kp | 5 | `_kp` |
| Ki | 0.00036 | `_ki` |
| Kd | 0.00012 | `_kd` |
| Δt | 10 (sabit) | `DELTA_TIME` |
| Hata | (pozisyon − hedef) / 2 | |
| Fren bölgesi | \|çıkış\| ≤ 25 → fren (`PWM_BRAKE_LIMIT`) | |
| Çıkış sınırı | %100 | `PWM_PERCENT_MAX` |

**Motor yön mantığı (L298N):**

| Durum | IN1/IN3 | IN2/IN4 | PWM |
|---|---|---|---|
| CW (çıkış < −25) | HIGH | LOW | \|çıkış\| % |
| CCW (çıkış > +25) | LOW | HIGH | \|çıkış\| % |
| Fren (−25…+25) | HIGH | HIGH | %100 |
| Kapalı (test sonu) | LOW | LOW | EN LOW (boşta) / EN HIGH (fren) |

**Ayar ipucu:** 20 kHz'de motor aynı yüzdeyle biraz daha güçlü dönebilir. Hedef etrafında salınım olursa önce `_kp` düşürülmeli.

---

## 5. Menü ve Test Akışı

```
Açılış ekranı
└── Ana Menü
    ├── WASTEGATE TEST
    │   ├── OTOMATiK TEST
    │   └── MANUEL TEST
    └── SENSOR TEST
```

| Test | Hedef kaynağı | Ekran (satır 1 / satır 2) | Bitiş (SOL tuşu) |
|---|---|---|---|
| Manuel | Encoder | hedef / pozisyon (%) | Motoru en alta indirir, sonra boşa alır |
| Otomatik | Yazılım: 20 ↔ 95 süpürme | hedef / pozisyon (%) | Hemen durur, fren (EN HIGH) |
| Sensör | Encoder | hedef / sensör voltajı | Motoru en alta indirir, sonra boşa alır |

---

## 6. Güç ve Genel Uyarılar

- Motor beslemesi L298N'nin **12V** girişine verilmeli.
- Arduino'yu L298N'nin 5V regülatöründen beslemek önerilmez; motor çekerken gerilim düşüp kart resetlenebilir.
- Tüm GND'ler **ortak** olmalı (Arduino, L298N, sensör, encoder, LCD).
- İlk denemede motoru mekanik yükten ayırıp yönü kontrol et; yön tersse motor uçlarını değiştir.

---

## 7. İlk Çalıştırma Kontrol Listesi

- [ ] Atmel Studio'da **Clean + Rebuild** (eski `Debug` çıktılarını temizlemek için)
- [ ] LCD kontrastı ayarlandı, açılış ekranı görünüyor
- [ ] YUKARI/AŞAĞI ile menü kayıyor, kendi kendine kaymıyor (pull-down'lar takılı)
- [ ] Sensör testinde A0 voltajı ekranda doğru okunuyor
- [ ] Manuel testte encoder çevrilince hedef değişiyor (20–95)
- [ ] Motor hedefe doğru gidiyor (gitmiyorsa uçlar ters)
- [ ] SOL tuşu her testi durduruyor
- [ ] L298N aşırı ısınmıyor

---

## 8. Kod Yapısı (dosyalar)

| Dosya | İçerik |
|---|---|
| `main.cpp` | Giriş noktası, `manager.start(&mainPage)` |
| `Hardware/Board.h` | **Tüm pin ve sabitler** |
| `Hardware/Motor.h/.cpp` | PWM, ADC, PID, encoder; `ADC_vect` ve `INT1_vect` kesmeleri |
| `Hardware/adc.h/.cpp` | ADC register erişimi |
| `Hardware/LiquidCrystal.*` | LCD sürücüsü |
| `Menu/Item.*` | Menü elemanları |
| `Menu/Page.*` | Menü sayfası + test ekranları (Manuel / Otomatik / Sensör) |
| `Menu/Manager.*` | Ana döngü, buton olayları, `TIMER5_COMPA_vect` |
| `include/` | Arduino çekirdek dosyaları |
| `../_yedek_orijinal/` | Yeniden düzenleme öncesi orijinal dosyalar |
