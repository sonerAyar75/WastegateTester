# Seri Haberleşme Protokolü — v1

Kaynak: `protocol/wt_protocol.h` / `wt_protocol.c` — **firmware ile PC core'u aynı dosyaları kullanır.**
Cihaz tarafındaki komut işleme: `firmware-app/App.cpp` (`kCommands` tablosu).
Bu belge ile kod çelişirse kod esastır.

## Fiziksel katman

| Parametre | Değer |
|---|---|
| Arayüz | UART0 (Mega USB portu) |
| Hız | 115200 baud |
| Format | 8N1, akış kontrolü yok |

> Arduino Mega port açılınca DTR ile resetlenir; bootloader ~1–2 s sürer. PC tarafı keep-alive ping ile cihazı bekler.

## Çerçeve (frame)

```
+------+-----+------+-----+-------------+--------+--------+
| SOF  | LEN | TYPE | SEQ | PAYLOAD ... | CRC_LO | CRC_HI |
| 0xA5 |  n  |      |     |   n bayt    |        |        |
+------+-----+------+-----+-------------+--------+--------+
```

| Alan | Açıklama |
|---|---|
| SOF | Sabit `0xA5` |
| LEN | Payload uzunluğu, 0–32 |
| TYPE | Mesaj tipi |
| SEQ | Sıra numarası. Cihaz, ACK'te komutun SEQ'ini aynen döndürür |
| CRC | CRC-16/CCITT-FALSE (poly `0x1021`, init `0xFFFF`), **LEN'den payload sonuna kadar**. Little-endian |

- Tüm çok baytlı alanlar **little-endian**.
- `float` = IEEE-754 32 bit.
- Yüzdeler **×10** tam sayı olarak taşınır (57.5 % → `575`).
- Bozuk CRC veya geçersiz LEN'de alıcı çerçeveyi atar ve bir sonraki `0xA5`'i arar.

## Komutlar (PC → Cihaz)

Her komuta `ACK` ile cevap verilir. Cevap 500 ms içinde gelmezse PC "zaman aşımı" sayar.

| Kod | Ad | Payload | Ek cevap |
|---|---|---|---|
| `0x01` | PING | — | — |
| `0x02` | GET_INFO | — | `INFO` |
| `0x10` | START_TEST | `u8 mode` | `STATE` |
| `0x11` | STOP_TEST | — | `STATE` |
| `0x12` | SET_TARGET | `i16 target_x10` (200–950) | — |
| `0x13` | SET_PID | `f32 kp, f32 ki, f32 kd` | — |
| `0x14` | GET_PID | — | `PID` |
| `0x15` | SET_TELEMETRY | `u16 period_ms` (0 = kapalı, 10–1000) | — |

### Kurallar

| Komut | Reddedilme durumu | ACK durumu |
|---|---|---|
| START_TEST | Cihaz `IDLE` değil | `BAD_STATE` |
| START_TEST | mode 1–3 dışında | `BAD_VALUE` |
| SET_TARGET | Test çalışmıyor veya mod Otomatik | `BAD_STATE` |
| SET_TARGET | 200–950 dışında | `BAD_VALUE` |
| SET_PID | Negatif / NaN | `BAD_VALUE` |
| STOP_TEST | Cihaz zaten `IDLE` | `OK` (etkisiz) |

## Mesajlar (Cihaz → PC)

| Kod | Ad | Payload |
|---|---|---|
| `0x80` | ACK | `u8 cmd, u8 status` |
| `0x81` | INFO | `u8 protocolVersion, u8 fwMajor, u8 fwMinor, u16 fwBuild, u8 pwmFreqKHz` |
| `0x82` | TELEMETRY | aşağıda (16 bayt) |
| `0x83` | STATE | `u8 state, u8 mode` — durum değişince |
| `0x84` | PID | `f32 kp, f32 ki, f32 kd` |
| `0x85` | ERROR | `u8 code` |

### TELEMETRY (16 bayt, varsayılan 50 ms'de bir)

| Ofset | Tip | Alan | Birim |
|---|---|---|---|
| 0 | u32 | timeMs | cihaz zamanı, ms |
| 4 | i16 | targetX10 | % ×10 |
| 6 | i16 | positionX10 | % ×10 (5.0–95.0'a sınırlı) |
| 8 | u16 | adcRaw | 0–1023 |
| 10 | u16 | sensorMilliVolt | mV |
| 12 | u8 | pwmPercent | 0–100 |
| 13 | u8 | drive | bkz. enum |
| 14 | u8 | state | bkz. enum |
| 15 | u8 | mode | bkz. enum |

## Enum'lar

| mode | | state | | drive | | ACK status | |
|---|---|---|---|---|---|---|---|
| 0 | NONE | 0 | IDLE | 0 | COAST | 0 | OK |
| 1 | MANUAL | 1 | RUNNING | 1 | CW (poz. artar) | 1 | UNKNOWN_CMD |
| 2 | AUTO | 2 | PARKING | 2 | CCW (poz. azalır) | 2 | BAD_LENGTH |
| 3 | SENSOR | 3 | FAULT | 3 | BRAKE | 3 | BAD_STATE |
| | | | | | | 4 | BAD_VALUE |

| ERROR code | |
|---|---|
| 1 | SENSOR_RANGE |
| 2 | TRACKING |
| 3 | RX_OVERFLOW |

## Örnek

PING, SEQ = 7:

```
A5 00 01 07 <CRC_LO> <CRC_HI>
```

Cevap — ACK(cmd=0x01, OK), SEQ = 7:

```
A5 02 80 07 01 00 <CRC_LO> <CRC_HI>
```

## Sürümleme

`WT_PROTOCOL_VERSION` değişirse PC arayüzü bağlanınca uyarı verir.
Geriye uyumsuz her değişiklikte sürüm artırılmalı ve bu belge güncellenmelidir.
