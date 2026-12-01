// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    SimulatedDevice.cpp
 * @brief   Implementation of wt::SimulatedDevice (motor and sensor model).
 * @ingroup core
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "wt/SimulatedDevice.h"

#include <algorithm>
#include <cmath>

namespace wt {

SimulatedDevice::SimulatedDevice() : SimulatedDevice(Params{}) {}

SimulatedDevice::SimulatedDevice(const Params& p)
    : m_p(p)
{
    m_position = p.startPosition;
    m_lastAdc = sampleAdc();
    m_app = std::make_unique<wtfw::App>(static_cast<wtfw::Hal&>(*this));
    m_app->begin();
}

SimulatedDevice::~SimulatedDevice() = default;

//----------------------------------------------------------------------
// Communication
//----------------------------------------------------------------------
void SimulatedDevice::receive(const uint8_t* data, size_t len) {
    if (!m_responsive) return;
    for (size_t i = 0; i < len; ++i) m_app->onSerialByte(data[i]);
}

std::vector<uint8_t> SimulatedDevice::takeOutput() {
    std::vector<uint8_t> out;
    out.swap(m_out);
    return out;
}

void SimulatedDevice::serialWrite(const uint8_t* data, uint8_t len) {
    if (!m_responsive) return;
    m_out.insert(m_out.end(), data, data + len);
}

//----------------------------------------------------------------------
// HAL
//----------------------------------------------------------------------
void SimulatedDevice::setMotor(uint8_t drive, uint8_t pwmPercent) {
    m_drive = drive;
    m_pwm = pwmPercent;
}

int8_t SimulatedDevice::takeEncoderSteps() {
    const int s = std::clamp(m_encoderSteps, -127, 127);
    m_encoderSteps -= s;
    return static_cast<int8_t>(s);
}

//----------------------------------------------------------------------
// Time
//----------------------------------------------------------------------
void SimulatedDevice::advance(uint32_t ms) {
    for (uint32_t i = 0; i < ms; ++i) {
        ++m_timeMs;
        physicsStep(0.001);
        m_lastAdc = sampleAdc();
        m_app->poll();
    }
}

// First-order motor model: the velocity approaches the PWM-dependent target
// velocity with the time constant of the current drive state.
void SimulatedDevice::physicsStep(double dt) {
    double vTarget = 0;
    double tau = m_p.coastTauS;

    switch (m_drive) {
    case WT_DRIVE_CW:    vTarget =  m_pwm / 100.0 * m_p.maxSpeedPctPerS; tau = m_p.driveTauS; break;
    case WT_DRIVE_CCW:   vTarget = -m_pwm / 100.0 * m_p.maxSpeedPctPerS; tau = m_p.driveTauS; break;
    case WT_DRIVE_BRAKE: tau = m_p.brakeTauS; break;
    default: break;
    }

    m_velocity += (vTarget - m_velocity) * std::min(1.0, dt / tau);
    m_position += m_velocity * dt;

    // mechanical end stops
    if (m_position < 0)   { m_position = 0;   m_velocity = 0; }
    if (m_position > 100) { m_position = 100; m_velocity = 0; }
}

// Position -> 10-bit ADC value with uniform +/- adcNoiseLsb noise from a
// small LCG, so runs are reproducible.
uint16_t SimulatedDevice::sampleAdc() {
    double adc = m_position / 100.0 * 1024.0;
    if (m_p.adcNoiseLsb > 0) {
        m_rng = m_rng * 1103515245u + 12345u;
        const int span = 2 * m_p.adcNoiseLsb + 1;
        adc += static_cast<int>((m_rng >> 16) % span) - m_p.adcNoiseLsb;
    }
    return static_cast<uint16_t>(std::clamp(adc, 0.0, 1023.0));
}

} // namespace wt
