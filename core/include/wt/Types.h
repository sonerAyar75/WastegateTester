// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    Types.h
 * @brief   Common C++ types of the core library.
 * @ingroup core
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * Integer wire values (percent x10, millivolts, ...) are stored here already
 * converted to physical units.
 */
#pragma once

#include <cstdint>

/** @brief PC-side core library: device access, test sessions and simulation. */
namespace wt {

/** @brief Test mode (mirrors #wt_mode_t). */
enum class TestMode : uint8_t {
    None   = 0,     ///< No test selected.
    Manual = 1,     ///< Target set by the host or the encoder.
    Auto   = 2,     ///< The device sweeps the target automatically.
    Sensor = 3      ///< Like manual; the sensor voltage is monitored.
};

/** @brief Device state (mirrors #wt_state_t). */
enum class DeviceState : uint8_t {
    Idle    = 0,    ///< No test running.
    Running = 1,    ///< Test running.
    Parking = 2,    ///< Moving to the lowest position before stopping.
    Fault   = 3     ///< A fault was detected.
};

/** @brief H-bridge drive state (mirrors #wt_drive_t). */
enum class Drive : uint8_t {
    Coast = 0,   ///< Motor free-wheels.
    CW    = 1,   ///< Position increases.
    CCW   = 2,   ///< Position decreases.
    Brake = 3    ///< Active brake.
};

/** @brief Result of a command (mirrors #wt_ack_status_t plus a core-only timeout). */
enum class AckStatus : uint8_t {
    Ok         = 0,     ///< Command accepted.
    UnknownCmd = 1,     ///< Unknown command type.
    BadLength  = 2,     ///< Wrong payload length.
    BadState   = 3,     ///< Not allowed in the current state.
    BadValue   = 4,     ///< Value out of range.
    Timeout    = 0xFE   ///< Core only: the device did not answer in time.
};

/** @brief One telemetry sample converted to physical units. */
struct Telemetry {
    uint32_t    timeMs      = 0;                    ///< Device time stamp, ms.
    double      target      = 0;                    ///< Target position, %.
    double      position    = 0;                    ///< Measured position, %.
    uint16_t    adcRaw      = 0;                    ///< Raw position ADC value, 0..1023.
    double      sensorVolt  = 0;                    ///< Position sensor voltage, V.
    uint8_t     pwmPercent  = 0;                    ///< Motor PWM duty cycle, %.
    Drive       drive       = Drive::Coast;         ///< Drive state.
    DeviceState state       = DeviceState::Idle;    ///< Device state.
    TestMode    mode        = TestMode::None;       ///< Test mode.

    /** @brief Tracking error. @return position - target, in %. */
    double error() const { return position - target; }
};

/** @brief Device identification reported by #WT_MSG_INFO. */
struct DeviceInfo {
    int protocolVersion = 0;    ///< Protocol version implemented by the firmware.
    int fwMajor         = 0;    ///< Firmware major version.
    int fwMinor         = 0;    ///< Firmware minor version.
    int fwBuild         = 0;    ///< Firmware build number.
    int pwmFreqKHz      = 0;    ///< Motor PWM frequency, kHz.
};

/** @brief PID gains of the position controller. */
struct PidGains {
    float kp = 0;   ///< Proportional gain.
    float ki = 0;   ///< Integral gain.
    float kd = 0;   ///< Derivative gain.
};

/** @brief Display name of a test mode (Turkish UI text). @param m Mode. @return Static UTF-8 string. */
const char* toString(TestMode m);
/** @brief Display name of a device state (Turkish UI text). @param s State. @return Static UTF-8 string. */
const char* toString(DeviceState s);
/** @brief Display name of a drive state (Turkish UI text). @param d Drive state. @return Static UTF-8 string. */
const char* toString(Drive d);
/** @brief Display text of a command result (Turkish UI text). @param s Status. @return Static UTF-8 string. */
const char* toString(AckStatus s);
/** @brief Protocol name of a command, e.g. "START_TEST". @param cmd Command type (@c WT_CMD_*). @return Static string, "?" if unknown. */
const char* commandName(uint8_t cmd);

} // namespace wt
