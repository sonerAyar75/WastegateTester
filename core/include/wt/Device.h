// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Device.h
 * @brief   PC-side model of the tester device.
 * @ingroup core
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */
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

/**
 * @brief PC-side model of the tester device.
 *
 *  - Converts commands into protocol frames and writes them to the transport.
 *  - Decodes incoming bytes and fires the event callbacks.
 *  - Times out unanswered commands and monitors whether the link is alive.
 *
 * The class is single-threaded: all calls must come from the same thread
 * (the main thread in Qt). Time is supplied from outside through tick(), so
 * the core does not depend on a clock or timer library and tests can
 * control time.
 *
 * @par Example
 * @code
 * wt::SimulatorTransport transport;
 * wt::Device device(transport);
 * device.onTelemetry = [](const wt::Telemetry& t) { ... };
 * transport.open();
 * device.startTest(wt::TestMode::Manual);
 * // call transport.advance() / device.tick() periodically
 * @endcode
 */
class Device {
public:
    /** @brief Attach to a transport; the transport must outlive the Device. @param transport Byte channel. */
    explicit Device(ITransport& transport);
    /** @brief Detach the receive handler from the transport. */
    ~Device();

    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;

    /**
     * @name Commands
     * Each function sends one command and returns its SEQ number. The result
     * arrives later through #onCommandResult (Ok, an error, or Timeout).
     * @{
     */
    uint8_t ping();                             ///< Send #WT_CMD_PING. @return SEQ of the command.
    uint8_t requestInfo();                      ///< Send #WT_CMD_GET_INFO; the answer arrives via #onInfo. @return SEQ.
    uint8_t startTest(TestMode mode);           ///< Send #WT_CMD_START_TEST. @param mode Test mode. @return SEQ.
    uint8_t stopTest();                         ///< Send #WT_CMD_STOP_TEST. @return SEQ.
    uint8_t setTarget(double percent);          ///< Send #WT_CMD_SET_TARGET. @param percent Target, 20..95 %. @return SEQ.
    uint8_t setPid(const PidGains& gains);      ///< Send #WT_CMD_SET_PID. @param gains New gains. @return SEQ.
    uint8_t requestPid();                       ///< Send #WT_CMD_GET_PID; the answer arrives via #onPid. @return SEQ.
    uint8_t setTelemetryPeriod(uint16_t ms);    ///< Send #WT_CMD_SET_TELEMETRY. @param ms Period, 0 = off. @return SEQ.
    /** @} */

    /**
     * @brief Advance time: handles command timeouts and keep-alive pings.
     *
     * Call periodically, e.g. every 20-50 ms.
     * @param nowMs Current time in milliseconds (any monotonic origin).
     */
    void tick(uint64_t nowMs);

    /** @brief Clear the parser, pending commands and cached state; call when the transport is (re)opened or closed. */
    void reset();

    /**
     * @name State
     * @{
     */
    bool isLinkUp() const { return m_linkUp; }                                              ///< True while the device answers.
    DeviceState state() const { return m_state; }                                           ///< Last reported device state.
    TestMode mode() const { return m_mode; }                                                ///< Last reported test mode.
    const std::optional<DeviceInfo>& info() const { return m_info; }                       ///< Device info, if received.
    const std::optional<Telemetry>& lastTelemetry() const { return m_lastTelemetry; }      ///< Latest telemetry sample, if any.
    uint16_t crcErrors() const { return m_parser.crcErrors; }                               ///< Received frames dropped because of a CRC error.
    size_t pendingCommands() const { return m_pending.size(); }                             ///< Number of commands waiting for an ACK.
    /** @} */

    /**
     * @name Settings
     * @{
     */
    void setCommandTimeoutMs(uint32_t ms) { m_commandTimeoutMs = ms; }  ///< Time to wait for an ACK. @param ms Milliseconds.
    void setLinkTimeoutMs(uint32_t ms) { m_linkTimeoutMs = ms; }        ///< Silence after which the link is considered down. @param ms Milliseconds.
    void setKeepAliveMs(uint32_t ms) { m_keepAliveMs = ms; }            ///< Idle time after which a PING is sent. @param ms Milliseconds.
    /** @} */

    /**
     * @name Events
     * Optional callbacks; leave empty to ignore an event.
     * @{
     */
    std::function<void(const Telemetry&)>           onTelemetry;        ///< A telemetry sample arrived.
    std::function<void(DeviceState, TestMode)>      onStateChanged;     ///< Device state or mode changed.
    std::function<void(const DeviceInfo&)>          onInfo;             ///< Device info arrived.
    std::function<void(const PidGains&)>            onPid;              ///< PID gains arrived.
    std::function<void(uint8_t cmd, AckStatus)>     onCommandResult;    ///< A command was acknowledged or timed out.
    std::function<void(uint8_t errorCode)>          onDeviceError;      ///< The device reported a #wt_error_t.
    std::function<void(bool up)>                    onLinkChanged;      ///< The link went up or down.
    /** @} */

private:
    /** @brief A command waiting for its ACK. */
    struct Pending {
        uint8_t  seq;       ///< Sequence number of the command.
        uint8_t  type;      ///< Command type.
        uint64_t sentAt;    ///< Send time, ms.
    };

    /** @brief Encode and send a command and register it as pending. @param type Command. @param payload Payload. @param len Payload length. @return SEQ used. */
    uint8_t send(uint8_t type, const uint8_t* payload = nullptr, uint8_t len = 0);
    /** @brief Receive handler registered with the transport. @param data Bytes. @param len Number of bytes. */
    void onBytes(const uint8_t* data, size_t len);
    /** @brief Process one decoded frame. @param f Frame. */
    void handleFrame(const wt_frame_t& f);
    /** @brief Update the link state and fire #onLinkChanged on change. @param up New link state. */
    void setLink(bool up);
    /** @brief Update state and mode and fire #onStateChanged on change. @param s State. @param m Mode. */
    void setState(DeviceState s, TestMode m);

    ITransport&             m_transport;            ///< Byte channel.
    wt_parser_t             m_parser;               ///< Frame parser.
    uint8_t                 m_seq = 0;              ///< Next sequence number.

    uint64_t                m_now = 0;              ///< Time of the last tick(), ms.
    uint64_t                m_lastRx = 0;           ///< Time of the last received frame, ms.
    uint64_t                m_lastTx = 0;           ///< Time of the last sent command, ms.
    bool                    m_linkUp = false;       ///< Link state.

    DeviceState             m_state = DeviceState::Idle;    ///< Last reported state.
    TestMode                m_mode = TestMode::None;        ///< Last reported mode.
    std::optional<DeviceInfo> m_info;                       ///< Cached device info.
    std::optional<Telemetry>  m_lastTelemetry;              ///< Cached latest telemetry.

    std::vector<Pending>    m_pending;              ///< Commands awaiting an ACK.

    uint32_t                m_commandTimeoutMs = 500;   ///< ACK timeout, ms.
    uint32_t                m_linkTimeoutMs = 1500;     ///< Link timeout, ms.
    uint32_t                m_keepAliveMs = 500;        ///< Keep-alive interval, ms.
};

} // namespace wt
