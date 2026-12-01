// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    SimulatorTransport.h
 * @brief   Transport that connects wt::Device to a wt::SimulatedDevice.
 * @ingroup core
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */
#pragma once

#include "wt/ITransport.h"
#include "wt/SimulatedDevice.h"

namespace wt {

/**
 * @brief Connects a wt::Device to a simulated device instead of a real serial port.
 *
 * Replies are held back until advance() is called, so wt::Device never gets
 * an answer within the same call that sends a command, just like with a real
 * serial port.
 */
class SimulatorTransport : public ITransport {
public:
    /** @brief Create a simulator with default parameters. */
    SimulatorTransport() = default;
    /** @brief Create a simulator with the given parameters. @param p Simulation parameters. */
    explicit SimulatorTransport(const SimulatedDevice::Params& p) : m_sim(p) {}

    /** @brief Open the channel. */
    void open()  { m_open = true; }
    /** @brief Close the channel; writes fail and output is discarded. */
    void close() { m_open = false; }

    bool isOpen() const override { return m_open; }

    /** @brief Pass bytes to the simulated device. @param data Bytes. @param len Number of bytes. @return false if closed. */
    bool write(const uint8_t* data, size_t len) override {
        if (!m_open) return false;
        m_sim.receive(data, len);
        return true;
    }

    /**
     * @brief Advance the simulation and deliver the bytes the device produced.
     * @param ms Simulated time to advance, in milliseconds.
     */
    void advance(uint32_t ms) {
        m_sim.advance(ms);
        auto out = m_sim.takeOutput();
        if (m_open) deliver(out.data(), out.size());
    }

    /** @brief Access the simulated device. @return Reference to the simulator. */
    SimulatedDevice& device() { return m_sim; }

private:
    SimulatedDevice m_sim;      ///< The simulated device.
    bool m_open = false;        ///< Channel open flag.
};

} // namespace wt
