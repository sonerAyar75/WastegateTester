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
 * @note The display strings are Turkish and UTF-8 encoded; MSVC is switched
 *       to /utf-8 in the top-level CMakeLists.txt.
 */
#include "wt/Types.h"

extern "C" {
#include "wt_protocol.h"
}

namespace wt {

const char* toString(TestMode m) {
    switch (m) {
    case TestMode::None:   return "Yok";
    case TestMode::Manual: return "Manuel";
    case TestMode::Auto:   return "Otomatik";
    case TestMode::Sensor: return "Sensör";
    }
    return "?";
}

const char* toString(DeviceState s) {
    switch (s) {
    case DeviceState::Idle:    return "Bekliyor";
    case DeviceState::Running: return "Çalışıyor";
    case DeviceState::Parking: return "Park ediliyor";
    case DeviceState::Fault:   return "Hata";
    }
    return "?";
}

const char* toString(Drive d) {
    switch (d) {
    case Drive::Coast: return "Serbest";
    case Drive::CW:    return "CW";
    case Drive::CCW:   return "CCW";
    case Drive::Brake: return "Fren";
    }
    return "?";
}

const char* toString(AckStatus s) {
    switch (s) {
    case AckStatus::Ok:         return "OK";
    case AckStatus::UnknownCmd: return "Bilinmeyen komut";
    case AckStatus::BadLength:  return "Hatalı uzunluk";
    case AckStatus::BadState:   return "Bu durumda geçersiz";
    case AckStatus::BadValue:   return "Geçersiz değer";
    case AckStatus::Timeout:    return "Zaman aşımı";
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
