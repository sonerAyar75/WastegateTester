// SimulatorTransport.h - Device'i gercek seri port yerine SimulatedDevice'a baglar.
//
// Cevaplar advance() cagrilana kadar bekletilir; boylece Device bir komut
// gonderirken ayni cagri icinde cevap almaz (gercek seri porttaki gibi).
#pragma once

#include "wt/ITransport.h"
#include "wt/SimulatedDevice.h"

namespace wt {

class SimulatorTransport : public ITransport {
public:
    SimulatorTransport() = default;
    explicit SimulatorTransport(const SimulatedDevice::Params& p) : m_sim(p) {}

    void open()  { m_open = true; }
    void close() { m_open = false; }

    bool isOpen() const override { return m_open; }

    bool write(const uint8_t* data, size_t len) override {
        if (!m_open) return false;
        m_sim.receive(data, len);
        return true;
    }

    // Simulasyonu ilerlet ve cihazin urettigi baytlari teslim et.
    void advance(uint32_t ms) {
        m_sim.advance(ms);
        auto out = m_sim.takeOutput();
        if (m_open) deliver(out.data(), out.size());
    }

    SimulatedDevice& device() { return m_sim; }

private:
    SimulatedDevice m_sim;
    bool m_open = false;
};

} // namespace wt
