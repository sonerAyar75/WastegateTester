// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    TestSession.cpp
 * @brief   Implementation of wt::TestSession.
 * @ingroup core
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "wt/TestSession.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>

namespace wt {

void TestSession::begin(TestMode mode) {
    m_samples.clear();
    m_mode = mode;
    m_active = true;
}

void TestSession::add(const Telemetry& t) {
    if (!m_active || t.state != DeviceState::Running) return;
    m_samples.push_back(t);
}

void TestSession::end() {
    m_active = false;
}

TestStats TestSession::stats(double ignoreFirstS) const {
    TestStats s;
    if (m_samples.empty()) return s;

    const uint32_t t0 = m_samples.front().timeMs;
    const uint32_t skipMs = static_cast<uint32_t>(ignoreFirstS * 1000.0);
    s.durationS = (m_samples.back().timeMs - t0) / 1000.0;

    double sum = 0, sumSq = 0;
    s.minSensorV = std::numeric_limits<double>::max();
    s.maxSensorV = std::numeric_limits<double>::lowest();

    for (const auto& t : m_samples) {
        if (t.timeMs - t0 < skipMs) continue;
        const double e = t.error();
        sum += e;
        sumSq += e * e;
        s.maxAbsError = std::max(s.maxAbsError, std::fabs(e));
        s.minSensorV = std::min(s.minSensorV, t.sensorVolt);
        s.maxSensorV = std::max(s.maxSensorV, t.sensorVolt);
        s.maxPwm = std::max(s.maxPwm, double(t.pwmPercent));
        ++s.samples;
    }

    if (s.samples) {
        s.meanError = sum / s.samples;
        s.rmsError = std::sqrt(sumSq / s.samples);
    } else {
        s.minSensorV = s.maxSensorV = 0;
    }
    return s;
}

TestResult TestSession::evaluate(const TestCriteria& c) const {
    TestResult r;
    r.stats = stats(c.ignoreFirstS);

    auto fmt = [](double v) {
        std::ostringstream o;
        o << std::fixed << std::setprecision(2) << v;
        return o.str();
    };

    if (r.stats.samples == 0) {
        r.reasons.push_back("Değerlendirilecek örnek yok");
    } else {
        if (r.stats.maxAbsError > c.maxAbsError)
            r.reasons.push_back("Maks. hata " + fmt(r.stats.maxAbsError) + " % > " + fmt(c.maxAbsError) + " %");
        if (r.stats.rmsError > c.maxRmsError)
            r.reasons.push_back("RMS hata " + fmt(r.stats.rmsError) + " % > " + fmt(c.maxRmsError) + " %");
        if (r.stats.minSensorV < c.minSensorV)
            r.reasons.push_back("Sensör min " + fmt(r.stats.minSensorV) + " V < " + fmt(c.minSensorV) + " V");
        if (r.stats.maxSensorV > c.maxSensorV)
            r.reasons.push_back("Sensör maks " + fmt(r.stats.maxSensorV) + " V > " + fmt(c.maxSensorV) + " V");
    }
    r.passed = r.reasons.empty();
    return r;
}

void TestSession::writeCsv(std::ostream& os) const {
    // ';' separator: opens directly in Excel with Turkish regional settings
    os << "time_ms;target_pct;position_pct;error_pct;adc_raw;sensor_v;pwm_pct;drive;state;mode\n";
    os << std::fixed;
    for (const auto& t : m_samples) {
        os << t.timeMs << ';'
           << std::setprecision(1) << t.target << ';'
           << t.position << ';'
           << t.error() << ';'
           << t.adcRaw << ';'
           << std::setprecision(3) << t.sensorVolt << ';'
           << int(t.pwmPercent) << ';'
           << toString(t.drive) << ';'
           << toString(t.state) << ';'
           << toString(t.mode) << '\n';
    }
}

bool TestSession::saveCsv(const std::string& path) const {
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f << "\xEF\xBB\xBF";   // UTF-8 BOM so that Excel shows Turkish characters correctly
    writeCsv(f);
    return bool(f);
}

} // namespace wt
