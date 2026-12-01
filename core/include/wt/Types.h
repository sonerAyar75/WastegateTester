// Types.h - core'un C++ tarafindaki ortak tipleri.
// Hat uzerindeki (x10, mV gibi) tam sayi degerler burada fiziksel birimlere cevrilmis halde.
#pragma once

#include <cstdint>

namespace wt {

enum class TestMode : uint8_t {
    None   = 0,
    Manual = 1,
    Auto   = 2,
    Sensor = 3
};

enum class DeviceState : uint8_t {
    Idle    = 0,
    Running = 1,
    Parking = 2,
    Fault   = 3
};

enum class Drive : uint8_t {
    Coast = 0,
    CW    = 1,   // pozisyon artar
    CCW   = 2,   // pozisyon azalir
    Brake = 3
};

enum class AckStatus : uint8_t {
    Ok         = 0,
    UnknownCmd = 1,
    BadLength  = 2,
    BadState   = 3,
    BadValue   = 4,
    Timeout    = 0xFE   // sadece core: cihaz cevap vermedi
};

struct Telemetry {
    uint32_t    timeMs      = 0;
    double      target      = 0;    // %
    double      position    = 0;    // %
    uint16_t    adcRaw      = 0;
    double      sensorVolt  = 0;    // V
    uint8_t     pwmPercent  = 0;
    Drive       drive       = Drive::Coast;
    DeviceState state       = DeviceState::Idle;
    TestMode    mode        = TestMode::None;

    double error() const { return position - target; }
};

struct DeviceInfo {
    int protocolVersion = 0;
    int fwMajor         = 0;
    int fwMinor         = 0;
    int fwBuild         = 0;
    int pwmFreqKHz      = 0;
};

struct PidGains {
    float kp = 0;
    float ki = 0;
    float kd = 0;
};

const char* toString(TestMode m);
const char* toString(DeviceState s);
const char* toString(Drive d);
const char* toString(AckStatus s);
const char* commandName(uint8_t cmd);

} // namespace wt
