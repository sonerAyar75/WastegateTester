// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    TestSession.h
 * @brief   Recording, statistics and pass/fail evaluation of a test run.
 * @ingroup core
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */
#pragma once

#include "wt/Types.h"

#include <iosfwd>
#include <string>
#include <vector>

namespace wt {

/** @brief Statistics computed over the recorded samples. */
struct TestStats {
    size_t samples      = 0;    ///< Number of samples included in the evaluation.
    double durationS    = 0;    ///< Duration covered by the samples, s.
    double meanError    = 0;    ///< Mean of position - target, %.
    double rmsError     = 0;    ///< RMS tracking error, %.
    double maxAbsError  = 0;    ///< Largest absolute tracking error, %.
    double minSensorV   = 0;    ///< Lowest sensor voltage, V.
    double maxSensorV   = 0;    ///< Highest sensor voltage, V.
    double maxPwm       = 0;    ///< Highest PWM duty cycle, %.
};

/** @brief Pass/fail limits for TestSession::evaluate(). */
struct TestCriteria {
    double maxAbsError  = 5.0;  ///< Maximum allowed absolute error, %.
    double maxRmsError  = 2.0;  ///< Maximum allowed RMS error, %.
    double ignoreFirstS = 1.0;  ///< Initial settling time excluded from the evaluation, s.
    double minSensorV   = 0.2;  ///< Lower sensor voltage limit; going below it fails the test, V.
    double maxSensorV   = 4.8;  ///< Upper sensor voltage limit; going above it fails the test, V.
};

/** @brief Outcome of TestSession::evaluate(). */
struct TestResult {
    bool                     passed = false;    ///< true if all criteria were met.
    TestStats                stats;             ///< Statistics used for the decision.
    std::vector<std::string> reasons;           ///< Reasons for a FAIL (empty when passed).
};

/**
 * @brief Records the telemetry of one test run.
 *
 * Computes statistics, evaluates pass/fail criteria and exports the samples
 * as CSV.
 */
class TestSession {
public:
    /** @brief Start recording a new test; previous samples are discarded. @param mode Test mode. */
    void begin(TestMode mode);
    /** @brief Add a sample. Recorded only while active and when @c t.state is DeviceState::Running. @param t Sample. */
    void add(const Telemetry& t);
    /** @brief Stop recording; the samples are kept. */
    void end();

    /** @brief Whether recording is in progress. @return true between begin() and end(). */
    bool active() const { return m_active; }
    /** @brief Mode passed to begin(). @return Test mode. */
    TestMode mode() const { return m_mode; }
    /** @brief Recorded samples. @return Reference to the sample list. */
    const std::vector<Telemetry>& samples() const { return m_samples; }

    /**
     * @brief  Compute statistics.
     * @param  ignoreFirstS  Seconds at the start of the run to exclude.
     * @return Statistics of the remaining samples.
     */
    TestStats stats(double ignoreFirstS = 0) const;
    /**
     * @brief  Evaluate the run against pass/fail limits.
     * @param  c  Criteria.
     * @return Result with statistics and, on failure, the reasons.
     */
    TestResult evaluate(const TestCriteria& c) const;

    /** @brief Write all samples as CSV (with a header row). @param os Output stream. */
    void writeCsv(std::ostream& os) const;
    /** @brief Save all samples to a CSV file. @param path File path. @return true on success. */
    bool saveCsv(const std::string& path) const;

private:
    bool                   m_active = false;            ///< Recording flag.
    TestMode               m_mode = TestMode::None;     ///< Mode of the recorded test.
    std::vector<Telemetry> m_samples;                   ///< Recorded samples.
};

} // namespace wt
