// TestSession.h - bir test boyunca gelen telemetriyi kaydeder, istatistik ve
// gecti/kaldi degerlendirmesi yapar, CSV'ye yazar.
#pragma once

#include "wt/Types.h"

#include <iosfwd>
#include <string>
#include <vector>

namespace wt {

struct TestStats {
    size_t samples      = 0;    // degerlendirmeye giren ornek sayisi
    double durationS    = 0;
    double meanError    = 0;    // pozisyon - hedef (%)
    double rmsError     = 0;
    double maxAbsError  = 0;
    double minSensorV   = 0;
    double maxSensorV   = 0;
    double maxPwm       = 0;
};

struct TestCriteria {
    double maxAbsError  = 5.0;  // %
    double maxRmsError  = 2.0;  // %
    double ignoreFirstS = 1.0;  // ilk yerlesme suresi degerlendirmeye girmez
    double minSensorV   = 0.2;  // sensor bu araligin disina cikarsa KALDI
    double maxSensorV   = 4.8;
};

struct TestResult {
    bool                     passed = false;
    TestStats                stats;
    std::vector<std::string> reasons;   // KALDI ise nedenleri
};

class TestSession {
public:
    void begin(TestMode mode);
    void add(const Telemetry& t);   // sadece aktifken ve state==Running iken kaydeder
    void end();

    bool active() const { return m_active; }
    TestMode mode() const { return m_mode; }
    const std::vector<Telemetry>& samples() const { return m_samples; }

    TestStats stats(double ignoreFirstS = 0) const;
    TestResult evaluate(const TestCriteria& c) const;

    void writeCsv(std::ostream& os) const;
    bool saveCsv(const std::string& path) const;

private:
    bool                   m_active = false;
    TestMode               m_mode = TestMode::None;
    std::vector<Telemetry> m_samples;
};

} // namespace wt
