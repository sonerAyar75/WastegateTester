// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    ITransport.h
 * @brief   Abstract byte channel between wt::Device and a device.
 * @ingroup core
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>

namespace wt {

/**
 * @brief Any channel that carries bytes: serial port, simulator or test mock.
 *
 * The core does not know which platform it runs on. The Qt application uses
 * a QSerialPort-based transport; the tests and the "Simulator" choice in the
 * GUI use wt::SimulatorTransport.
 */
class ITransport {
public:
    /** @brief Callback that receives incoming bytes. */
    using ReceiveHandler = std::function<void(const uint8_t* data, size_t len)>;

    virtual ~ITransport() = default;

    /** @brief Whether the channel is open. @return true if bytes can be written. */
    virtual bool isOpen() const = 0;
    /**
     * @brief  Send bytes.
     * @param  data  Bytes to send.
     * @param  len   Number of bytes.
     * @return true on success.
     */
    virtual bool write(const uint8_t* data, size_t len) = 0;

    /** @brief Register the receiver of incoming bytes (used by wt::Device). @param handler Callback. */
    void setReceiveHandler(ReceiveHandler handler) { m_receive = std::move(handler); }

protected:
    /** @brief Pass received bytes to the registered handler (called by implementations). @param data Bytes. @param len Number of bytes. */
    void deliver(const uint8_t* data, size_t len) {
        if (m_receive && len) m_receive(data, len);
    }

private:
    ReceiveHandler m_receive;   ///< Registered receive callback.
};

} // namespace wt
