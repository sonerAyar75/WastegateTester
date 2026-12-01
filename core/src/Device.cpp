// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Device.cpp
 * @brief   Implementation of wt::Device.
 * @ingroup core
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "wt/Device.h"

#include <algorithm>
#include <cmath>

namespace wt {

Device::Device(ITransport& transport)
    : m_transport(transport)
{
    wt_parser_init(&m_parser);
    m_transport.setReceiveHandler([this](const uint8_t* d, size_t n) { onBytes(d, n); });
}

Device::~Device() {
    m_transport.setReceiveHandler(nullptr);
}

void Device::reset() {
    wt_parser_init(&m_parser);
    m_pending.clear();
    m_info.reset();
    m_lastTelemetry.reset();
    m_state = DeviceState::Idle;
    m_mode = TestMode::None;
    m_lastRx = m_now;
    m_lastTx = 0;
    setLink(false);
}

//----------------------------------------------------------------------
// Sending
//----------------------------------------------------------------------
uint8_t Device::send(uint8_t type, const uint8_t* payload, uint8_t len) {
    uint8_t frame[WT_MAX_FRAME];
    const uint8_t seq = m_seq++;
    const size_t n = wt_frame_encode(type, seq, payload, len, frame);

    if (n && m_transport.isOpen() && m_transport.write(frame, n)) {
        m_pending.push_back({seq, type, m_now});
        m_lastTx = m_now;
    } else if (onCommandResult) {
        onCommandResult(type, AckStatus::Timeout);
    }
    return seq;
}

uint8_t Device::ping()        { return send(WT_CMD_PING); }
uint8_t Device::requestInfo() { return send(WT_CMD_GET_INFO); }
uint8_t Device::stopTest()    { return send(WT_CMD_STOP_TEST); }
uint8_t Device::requestPid()  { return send(WT_CMD_GET_PID); }

uint8_t Device::startTest(TestMode mode) {
    const uint8_t m = static_cast<uint8_t>(mode);
    return send(WT_CMD_START_TEST, &m, 1);
}

uint8_t Device::setTarget(double percent) {
    double x10 = std::round(percent * WT_PCT_SCALE);
    x10 = std::clamp(x10, double(WT_TARGET_MIN_X10), double(WT_TARGET_MAX_X10));
    uint8_t buf[2];
    const uint8_t n = wt_encode_i16(static_cast<int16_t>(x10), buf);
    return send(WT_CMD_SET_TARGET, buf, n);
}

uint8_t Device::setPid(const PidGains& g) {
    wt_pid_t p{g.kp, g.ki, g.kd};
    uint8_t buf[WT_PID_SIZE];
    const uint8_t n = wt_encode_pid(&p, buf);
    return send(WT_CMD_SET_PID, buf, n);
}

uint8_t Device::setTelemetryPeriod(uint16_t ms) {
    uint8_t buf[2];
    const uint8_t n = wt_encode_u16(ms, buf);
    return send(WT_CMD_SET_TELEMETRY, buf, n);
}

//----------------------------------------------------------------------
// Time
//----------------------------------------------------------------------
void Device::tick(uint64_t nowMs) {
    m_now = nowMs;

    // Unanswered commands
    for (auto it = m_pending.begin(); it != m_pending.end();) {
        if (m_now - it->sentAt >= m_commandTimeoutMs) {
            const uint8_t type = it->type;
            it = m_pending.erase(it);
            if (onCommandResult) onCommandResult(type, AckStatus::Timeout);
        } else {
            ++it;
        }
    }

    // Link liveness
    if (m_linkUp && m_now - m_lastRx >= m_linkTimeoutMs) {
        setLink(false);
    }

    // Keep-alive: ping periodically whether the link is up or down
    // (while down: the link comes up by itself when the device is plugged in)
    if (m_transport.isOpen() && m_keepAliveMs && m_now - m_lastTx >= m_keepAliveMs) {
        const bool pingPending = std::any_of(m_pending.begin(), m_pending.end(),
            [](const Pending& p) { return p.type == WT_CMD_PING; });
        if (!pingPending) ping();
    }
}

//----------------------------------------------------------------------
// Receiving
//----------------------------------------------------------------------
void Device::onBytes(const uint8_t* data, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        if (wt_parser_feed(&m_parser, data[i])) {
            handleFrame(m_parser.frame);
        }
    }
}

void Device::setLink(bool up) {
    if (m_linkUp == up) return;
    m_linkUp = up;
    if (onLinkChanged) onLinkChanged(up);
}

void Device::setState(DeviceState s, TestMode m) {
    if (s == m_state && m == m_mode) return;
    m_state = s;
    m_mode = m;
    if (onStateChanged) onStateChanged(s, m);
}

void Device::handleFrame(const wt_frame_t& f) {
    m_lastRx = m_now;
    const bool wasUp = m_linkUp;
    setLink(true);
    if (!wasUp && !m_info) requestInfo();   // identify the device on a new link

    switch (f.type) {
    case WT_MSG_ACK: {
        wt_ack_t a;
        if (!wt_decode_ack(f.payload, f.len, &a)) break;
        auto it = std::find_if(m_pending.begin(), m_pending.end(),
            [&](const Pending& p) { return p.seq == f.seq && p.type == a.cmd; });
        if (it == m_pending.end()) break;   // late, or already timed out
        m_pending.erase(it);
        if (onCommandResult) onCommandResult(a.cmd, static_cast<AckStatus>(a.status));
        break;
    }

    case WT_MSG_INFO: {
        wt_info_t i;
        if (!wt_decode_info(f.payload, f.len, &i)) break;
        DeviceInfo info;
        info.protocolVersion = i.protocolVersion;
        info.fwMajor = i.fwMajor;
        info.fwMinor = i.fwMinor;
        info.fwBuild = i.fwBuild;
        info.pwmFreqKHz = i.pwmFreqKHz;
        m_info = info;
        if (onInfo) onInfo(info);
        break;
    }

    case WT_MSG_TELEMETRY: {
        wt_telemetry_t t;
        if (!wt_decode_telemetry(f.payload, f.len, &t)) break;
        Telemetry tm;
        tm.timeMs = t.timeMs;
        tm.target = t.targetX10 / double(WT_PCT_SCALE);
        tm.position = t.positionX10 / double(WT_PCT_SCALE);
        tm.adcRaw = t.adcRaw;
        tm.sensorVolt = t.sensorMilliVolt / 1000.0;
        tm.pwmPercent = t.pwmPercent;
        tm.drive = static_cast<Drive>(t.drive);
        tm.state = static_cast<DeviceState>(t.state);
        tm.mode = static_cast<TestMode>(t.mode);
        m_lastTelemetry = tm;
        setState(tm.state, tm.mode);    // keeps the state consistent even if a STATE message is lost
        if (onTelemetry) onTelemetry(tm);
        break;
    }

    case WT_MSG_STATE: {
        wt_state_msg_t s;
        if (!wt_decode_state(f.payload, f.len, &s)) break;
        setState(static_cast<DeviceState>(s.state), static_cast<TestMode>(s.mode));
        break;
    }

    case WT_MSG_PID: {
        wt_pid_t p;
        if (!wt_decode_pid(f.payload, f.len, &p)) break;
        if (onPid) onPid(PidGains{p.kp, p.ki, p.kd});
        break;
    }

    case WT_MSG_ERROR:
        if (f.len >= 1 && onDeviceError) onDeviceError(f.payload[0]);
        break;

    default:
        break;
    }
}

} // namespace wt
