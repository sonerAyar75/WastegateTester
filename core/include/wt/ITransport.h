// ITransport.h - bayt tasiyan herhangi bir kanal (seri port, simulator, test mock'u).
//
// Core, hangi platformda calistigini bilmez: Qt tarafinda QSerialPort,
// testlerde ve "Simulator" secildiginde SimulatorTransport kullanilir.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>

namespace wt {

class ITransport {
public:
    using ReceiveHandler = std::function<void(const uint8_t* data, size_t len)>;

    virtual ~ITransport() = default;

    virtual bool isOpen() const = 0;
    virtual bool write(const uint8_t* data, size_t len) = 0;

    // Device bu fonksiyonla kendini baglar.
    void setReceiveHandler(ReceiveHandler handler) { m_receive = std::move(handler); }

protected:
    // Gerceklestirmeler gelen baytlari bununla iletir.
    void deliver(const uint8_t* data, size_t len) {
        if (m_receive && len) m_receive(data, len);
    }

private:
    ReceiveHandler m_receive;
};

} // namespace wt
