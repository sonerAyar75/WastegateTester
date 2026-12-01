// SimulatedDevice.h - test cihazinin PC'de calisan hali.
//
// Firmware'in uygulama katmani (firmware-app/App) BIREBIR AYNI kodla burada
// calisir; sadece donanim (HAL) yazilimsal bir motor + sensor modeliyle
// degistirilmistir. Yani simulatorde gorulen protokol ve test akisi davranisi,
// karta yuklenecek kodun davranisidir.
//
// NOT: Motor modeli uydurmadir. Burada bulunan PID ayarlari gercek donanima
// dogrudan tasinamaz; akisi, protokolu ve arayuzu dogrulamak icindir.
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "Hal.h"
#include "App.h"

namespace wt {

class SimulatedDevice : private wtfw::Hal {
public:
    struct Params {
        double maxSpeedPctPerS  = 150.0;  // %100 PWM'de hiz
        double driveTauS        = 0.03;   // surus zaman sabiti
        double brakeTauS        = 0.01;
        double coastTauS        = 0.20;
        double startPosition    = 20.0;   // %
        int    adcNoiseLsb      = 1;      // +- ADC gurultusu
    };

    SimulatedDevice();
    explicit SimulatedDevice(const Params& p);
    ~SimulatedDevice();

    SimulatedDevice(const SimulatedDevice&) = delete;
    SimulatedDevice& operator=(const SimulatedDevice&) = delete;

    // host -> cihaz baytlari
    void receive(const uint8_t* data, size_t len);

    // zamani ilerlet (1 ms adimlarla simule edilir)
    void advance(uint32_t ms);

    // cihaz -> host baytlari (alinip temizlenir)
    std::vector<uint8_t> takeOutput();

    // Test / gelistirme kancalari
    void setResponsive(bool r) { m_responsive = r; }   // false: kablo cekilmis gibi
    void turnEncoder(int steps) { m_encoderSteps += steps; }
    double truePosition() const { return m_position; }
    double target() const { return m_app->targetX10() / 10.0; }
    uint8_t state() const { return m_app->state(); }
    uint8_t mode() const { return m_app->mode(); }
    uint32_t timeMs() const { return m_timeMs; }
    wtfw::App& app() { return *m_app; }

private:
    // wtfw::Hal
    uint32_t millis() override { return m_timeMs; }
    uint16_t readPositionAdc() override { return m_lastAdc; }
    void setMotor(uint8_t drive, uint8_t pwmPercent) override;
    int8_t takeEncoderSteps() override;
    void serialWrite(const uint8_t* data, uint8_t len) override;

    void physicsStep(double dt);
    uint16_t sampleAdc();

    Params      m_p;
    std::unique_ptr<wtfw::App> m_app;

    std::vector<uint8_t> m_out;
    bool        m_responsive = true;
    uint32_t    m_timeMs = 0;
    int         m_encoderSteps = 0;

    // motor surucusu girisi
    uint8_t     m_drive = 0;    // wt_drive_t
    uint8_t     m_pwm = 0;

    // fizik
    double      m_position = 20.0;
    double      m_velocity = 0;
    uint16_t    m_lastAdc = 0;
    uint32_t    m_rng = 12345;
};

} // namespace wt
