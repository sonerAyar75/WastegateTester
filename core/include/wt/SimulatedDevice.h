// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    SimulatedDevice.h
 * @brief   The tester device running on the PC with a simulated motor and sensor.
 * @ingroup core
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "Hal.h"
#include "App.h"

namespace wt {

/**
 * @brief The tester device running on the PC.
 *
 * The firmware application layer (firmware-app, wtfw::App) runs here with
 * @b exactly the same code; only the hardware (HAL) is replaced by a software
 * model of the motor and the sensor. The protocol and test-flow behaviour
 * seen in the simulator is therefore the behaviour of the code that is
 * flashed to the board.
 *
 * @note The motor model is made up. PID settings found with it cannot be
 *       transferred directly to real hardware; the simulator is meant for
 *       verifying the flow, the protocol and the user interface.
 */
class SimulatedDevice : private wtfw::Hal {
public:
    /** @brief Parameters of the motor and sensor model. */
    struct Params {
        double maxSpeedPctPerS  = 150.0;  ///< Speed at 100 % PWM, %/s.
        double driveTauS        = 0.03;   ///< Time constant while driving, s.
        double brakeTauS        = 0.01;   ///< Time constant while braking, s.
        double coastTauS        = 0.20;   ///< Time constant while coasting, s.
        double startPosition    = 20.0;   ///< Initial position, %.
        int    adcNoiseLsb      = 1;      ///< ADC noise amplitude, +/- LSB.
    };

    /** @brief Create a simulator with default parameters. */
    SimulatedDevice();
    /** @brief Create a simulator. @param p Model parameters. */
    explicit SimulatedDevice(const Params& p);
    ~SimulatedDevice();

    SimulatedDevice(const SimulatedDevice&) = delete;
    SimulatedDevice& operator=(const SimulatedDevice&) = delete;

    /** @brief Bytes from the host to the device. @param data Bytes. @param len Number of bytes. */
    void receive(const uint8_t* data, size_t len);

    /** @brief Advance time; simulated in 1 ms steps. @param ms Milliseconds to advance. */
    void advance(uint32_t ms);

    /** @brief Bytes from the device to the host; the buffer is cleared. @return Pending output bytes. */
    std::vector<uint8_t> takeOutput();

    /**
     * @name Test and development hooks
     * @{
     */
    void setResponsive(bool r) { m_responsive = r; }    ///< @param r false simulates an unplugged cable (no output).
    void turnEncoder(int steps) { m_encoderSteps += steps; }    ///< Simulate encoder rotation. @param steps Signed number of steps.
    double truePosition() const { return m_position; }      ///< Exact simulated position, %.
    double target() const { return m_app->targetX10() / 10.0; }     ///< Application target, %.
    uint8_t state() const { return m_app->state(); }        ///< Application #wt_state_t.
    uint8_t mode() const { return m_app->mode(); }          ///< Application #wt_mode_t.
    uint32_t timeMs() const { return m_timeMs; }            ///< Simulated time, ms.
    wtfw::App& app() { return *m_app; }                     ///< The application instance.
    /** @} */

private:
    /**
     * @name wtfw::Hal implementation
     * @{
     */
    uint32_t millis() override { return m_timeMs; }
    uint16_t readPositionAdc() override { return m_lastAdc; }
    void setMotor(uint8_t drive, uint8_t pwmPercent) override;
    int8_t takeEncoderSteps() override;
    void serialWrite(const uint8_t* data, uint8_t len) override;
    /** @} */

    /** @brief Integrate the motor model. @param dt Time step, s. */
    void physicsStep(double dt);
    /** @brief Convert the current position to a noisy ADC value. @return ADC value, 0..1023. */
    uint16_t sampleAdc();

    Params      m_p;                        ///< Model parameters.
    std::unique_ptr<wtfw::App> m_app;       ///< Application under simulation.

    std::vector<uint8_t> m_out;             ///< Output bytes not yet taken.
    bool        m_responsive = true;        ///< false: output is dropped.
    uint32_t    m_timeMs = 0;               ///< Simulated time, ms.
    int         m_encoderSteps = 0;         ///< Pending encoder steps.

    // motor driver input
    uint8_t     m_drive = 0;    ///< Current #wt_drive_t.
    uint8_t     m_pwm = 0;      ///< Current PWM duty cycle, %.

    // physics
    double      m_position = 20.0;  ///< Position, %.
    double      m_velocity = 0;     ///< Velocity, %/s.
    uint16_t    m_lastAdc = 0;      ///< Last sampled ADC value.
    uint32_t    m_rng = 12345;      ///< State of the noise generator.
};

} // namespace wt
