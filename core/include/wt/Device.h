// Device.h - test cihazinin PC tarafindaki modeli.
//
// - Komutlari protokol cercevesine cevirip transport'a yazar
// - Gelen baytlari cozer, olaylari (callback) tetikler
// - Cevapsiz komutlari zaman asimina dusurur, baglanti canliligini izler
//
// Tek is parcacikli (single-threaded) calisir: tum cagrilar ayni thread'den
// (Qt'de ana thread) yapilmalidir. Zaman, tick(nowMs) ile disaridan verilir;
// boylece core saat/timer kutuphanesine bagli degildir ve testte zaman kontrol edilebilir.
#pragma once

#include "wt/ITransport.h"
#include "wt/Types.h"

#include <functional>
#include <optional>
#include <vector>

extern "C" {
#include "wt_protocol.h"
}

namespace wt {

class Device {
public:
    explicit Device(ITransport& transport);
    ~Device();

    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;

    //------------------------------------------------------------------
    // Komutlar. Donus: gonderilen komutun SEQ numarasi.
    // Sonuc onCommandResult ile gelir (Ok / hata / Timeout).
    //------------------------------------------------------------------
    uint8_t ping();
    uint8_t requestInfo();
    uint8_t startTest(TestMode mode);
    uint8_t stopTest();
    uint8_t setTarget(double percent);          // %20..%95
    uint8_t setPid(const PidGains& gains);
    uint8_t requestPid();
    uint8_t setTelemetryPeriod(uint16_t ms);    // 0 = kapali

    // Periyodik cagrilmali (ornek: 20-50 ms'de bir). Zaman asimi ve keep-alive.
    void tick(uint64_t nowMs);

    // Transport yeniden acildiginda / kapatildiginda cagir.
    void reset();

    //------------------------------------------------------------------
    // Durum
    //------------------------------------------------------------------
    bool isLinkUp() const { return m_linkUp; }
    DeviceState state() const { return m_state; }
    TestMode mode() const { return m_mode; }
    const std::optional<DeviceInfo>& info() const { return m_info; }
    const std::optional<Telemetry>& lastTelemetry() const { return m_lastTelemetry; }
    uint16_t crcErrors() const { return m_parser.crcErrors; }
    size_t pendingCommands() const { return m_pending.size(); }

    //------------------------------------------------------------------
    // Ayarlar
    //------------------------------------------------------------------
    void setCommandTimeoutMs(uint32_t ms) { m_commandTimeoutMs = ms; }
    void setLinkTimeoutMs(uint32_t ms) { m_linkTimeoutMs = ms; }
    void setKeepAliveMs(uint32_t ms) { m_keepAliveMs = ms; }

    //------------------------------------------------------------------
    // Olaylar
    //------------------------------------------------------------------
    std::function<void(const Telemetry&)>           onTelemetry;
    std::function<void(DeviceState, TestMode)>      onStateChanged;
    std::function<void(const DeviceInfo&)>          onInfo;
    std::function<void(const PidGains&)>            onPid;
    std::function<void(uint8_t cmd, AckStatus)>     onCommandResult;
    std::function<void(uint8_t errorCode)>          onDeviceError;
    std::function<void(bool up)>                    onLinkChanged;

private:
    struct Pending {
        uint8_t  seq;
        uint8_t  type;
        uint64_t sentAt;
    };

    uint8_t send(uint8_t type, const uint8_t* payload = nullptr, uint8_t len = 0);
    void onBytes(const uint8_t* data, size_t len);
    void handleFrame(const wt_frame_t& f);
    void setLink(bool up);
    void setState(DeviceState s, TestMode m);

    ITransport&             m_transport;
    wt_parser_t             m_parser;
    uint8_t                 m_seq = 0;

    uint64_t                m_now = 0;
    uint64_t                m_lastRx = 0;
    uint64_t                m_lastTx = 0;
    bool                    m_linkUp = false;

    DeviceState             m_state = DeviceState::Idle;
    TestMode                m_mode = TestMode::None;
    std::optional<DeviceInfo> m_info;
    std::optional<Telemetry>  m_lastTelemetry;

    std::vector<Pending>    m_pending;

    uint32_t                m_commandTimeoutMs = 500;
    uint32_t                m_linkTimeoutMs = 1500;
    uint32_t                m_keepAliveMs = 500;
};

} // namespace wt
