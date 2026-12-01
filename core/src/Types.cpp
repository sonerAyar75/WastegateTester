// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Types.cpp
 * @brief   String conversions for the core types.
 * @ingroup core
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * The strings are used for display (GUI, log, CSV file names).
 */
#include "wt/Types.h"

extern "C" {
#include "wt_protocol.h"
}

namespace wt {

const char* toString(TestMode m) {
    switch (m) {
    case TestMode::None:   return "None";
    case TestMode::Manual: return "Manual";
    case TestMode::Auto:   return "Automatic";
    case TestMode::Sensor: return "Sensor";
    }
    return "?";
}

const char* toString(DeviceState s) {
    switch (s) {
    case DeviceState::Idle:    return "Idle";
    case DeviceState::Running: return "Running";
    case DeviceState::Parking: return "Parking";
    case DeviceState::Fault:   return "Fault";
    }
    return "?";
}

const char* toString(Drive d) {
    switch (d) {
    case Drive::Coast: return "Coast";
    case Drive::CW:    return "CW";
    case Drive::CCW:   return "CCW";
    case Drive::Brake: return "Brake";
    }
    return "?";
}

const char* toString(AckStatus s) {
    switch (s) {
    case AckStatus::Ok:         return "OK";
    case AckStatus::UnknownCmd: return "Unknown command";
    case AckStatus::BadLength:  return "Bad length";
    case AckStatus::BadState:   return "Not allowed in this state";
    case AckStatus::BadValue:   return "Invalid value";
    case AckStatus::Timeout:    return "Timeout";
    }
    return "?";
}

const char* commandName(uint8_t cmd) {
    switch (cmd) {
    case WT_CMD_PING:          return "PING";
    case WT_CMD_GET_INFO:      return "GET_INFO";
    case WT_CMD_START_TEST:    return "START_TEST";
    case WT_CMD_STOP_TEST:     return "STOP_TEST";
    case WT_CMD_SET_TARGET:    return "SET_TARGET";
    case WT_CMD_SET_PID:       return "SET_PID";
    case WT_CMD_GET_PID:       return "GET_PID";
    case WT_CMD_SET_TELEMETRY: return "SET_TELEMETRY";
    }
    return "?";
}

} // namespace wt
