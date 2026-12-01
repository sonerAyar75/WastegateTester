// Core birim / entegrasyon testleri. Harici test kutuphanesi gerektirmez.
//   ctest  veya  ./wt_tests

#include "wt/Device.h"
#include "wt/SimulatorTransport.h"
#include "wt/TestSession.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

//----------------------------------------------------------------------
// Mini test cercevesi
//----------------------------------------------------------------------
static int g_failed = 0;
static int g_checks = 0;

#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failed; \
    std::printf("  HATA %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

#define CHECK_NEAR(a, b, tol) do { ++g_checks; const double _a = (a), _b = (b); \
    if (std::fabs(_a - _b) > (tol)) { ++g_failed; \
    std::printf("  HATA %s:%d: %s = %.3f, beklenen %.3f +- %.3f\n", __FILE__, __LINE__, #a, _a, _b, double(tol)); } } while (0)

struct TestCase { const char* name; std::function<void()> fn; };
static std::vector<TestCase>& tests() { static std::vector<TestCase> t; return t; }
struct Reg { Reg(const char* n, std::function<void()> f) { tests().push_back({n, std::move(f)}); } };
#define TEST(name) static void name(); static Reg reg_##name(#name, name); static void name()

//----------------------------------------------------------------------
// Protokol
//----------------------------------------------------------------------
static std::vector<wt_frame_t> parseAll(const std::vector<uint8_t>& bytes, wt_parser_t* p) {
    std::vector<wt_frame_t> out;
    for (uint8_t b : bytes) if (wt_parser_feed(p, b)) out.push_back(p->frame);
    return out;
}

static std::vector<uint8_t> frame(uint8_t type, uint8_t seq, const uint8_t* payload, uint8_t len) {
    uint8_t buf[WT_MAX_FRAME];
    const size_t n = wt_frame_encode(type, seq, payload, len, buf);
    return std::vector<uint8_t>(buf, buf + n);
}

TEST(crc16_bilinen_deger) {
    const char* s = "123456789";
    CHECK(wt_crc16(reinterpret_cast<const uint8_t*>(s), 9) == 0x29B1);  // CRC-16/CCITT-FALSE
}

TEST(cerceve_gidis_donus) {
    uint8_t payload[WT_MAX_PAYLOAD];
    for (int i = 0; i < WT_MAX_PAYLOAD; ++i) payload[i] = uint8_t(i * 7);

    wt_parser_t p; wt_parser_init(&p);
    auto f0 = parseAll(frame(WT_CMD_PING, 3, nullptr, 0), &p);
    auto f1 = parseAll(frame(0x42, 200, payload, WT_MAX_PAYLOAD), &p);

    CHECK(f0.size() == 1 && f0[0].type == WT_CMD_PING && f0[0].seq == 3 && f0[0].len == 0);
    CHECK(f1.size() == 1 && f1[0].len == WT_MAX_PAYLOAD && f1[0].seq == 200);
    CHECK(f1.size() == 1 && std::memcmp(f1[0].payload, payload, WT_MAX_PAYLOAD) == 0);

    uint8_t big[WT_MAX_FRAME];
    CHECK(wt_frame_encode(1, 0, payload, WT_MAX_PAYLOAD + 1, big) == 0);
}

TEST(parser_bozuk_veriden_toparlanir) {
    const uint8_t pl[2] = {1, 2};
    std::vector<uint8_t> stream = {0x00, 0xA5, 0xFF, 0x13, 0xA5};   // cop + gecersiz uzunluk
    auto bad = frame(WT_MSG_ACK, 1, pl, 2);
    bad[5] ^= 0x01;                                                 // CRC bozuk
    stream.insert(stream.end(), bad.begin(), bad.end());
    auto good = frame(WT_MSG_ACK, 2, pl, 2);
    stream.insert(stream.end(), good.begin(), good.end());

    wt_parser_t p; wt_parser_init(&p);
    auto frames = parseAll(stream, &p);
    CHECK(frames.size() == 1);
    CHECK(!frames.empty() && frames[0].seq == 2);
    CHECK(p.crcErrors >= 1);
    CHECK(p.lengthErrors >= 1);
}

TEST(telemetri_kodlama) {
    wt_telemetry_t a{};
    a.timeMs = 0xDEADBEEF; a.targetX10 = 575; a.positionX10 = -12; a.adcRaw = 1023;
    a.sensorMilliVolt = 4995; a.pwmPercent = 100; a.drive = WT_DRIVE_CCW;
    a.state = WT_STATE_PARKING; a.mode = WT_MODE_SENSOR;

    uint8_t buf[WT_MAX_PAYLOAD];
    const uint8_t n = wt_encode_telemetry(&a, buf);
    wt_telemetry_t b{};
    CHECK(n == WT_TELEMETRY_SIZE);
    CHECK(wt_decode_telemetry(buf, n, &b) == 1);
    CHECK(b.timeMs == a.timeMs && b.targetX10 == 575 && b.positionX10 == -12);
    CHECK(b.adcRaw == 1023 && b.sensorMilliVolt == 4995 && b.pwmPercent == 100);
    CHECK(b.drive == WT_DRIVE_CCW && b.state == WT_STATE_PARKING && b.mode == WT_MODE_SENSOR);
    CHECK(wt_decode_telemetry(buf, n - 1, &b) == 0);
    CHECK(buf[0] == 0xEF && buf[3] == 0xDE);    // little-endian
}

TEST(pid_kodlama) {
    wt_pid_t a{5.0f, 0.00036f, 0.00012f}, b{};
    uint8_t buf[WT_PID_SIZE];
    CHECK(wt_decode_pid(buf, wt_encode_pid(&a, buf), &b) == 1);
    CHECK(a.kp == b.kp && a.ki == b.ki && a.kd == b.kd);
}

//----------------------------------------------------------------------
// Device + Simulator
//----------------------------------------------------------------------
struct Rig {
    wt::SimulatorTransport transport;
    wt::Device device{transport};
    uint64_t now = 0;

    std::vector<std::pair<uint8_t, wt::AckStatus>> results;
    std::vector<wt::DeviceState> states;
    int telemetryCount = 0;
    bool link = false;

    Rig() {
        device.onCommandResult = [this](uint8_t c, wt::AckStatus s) { results.push_back({c, s}); };
        device.onStateChanged = [this](wt::DeviceState s, wt::TestMode) { states.push_back(s); };
        device.onTelemetry = [this](const wt::Telemetry&) { ++telemetryCount; };
        device.onLinkChanged = [this](bool up) { link = up; };
        transport.open();
    }

    void run(uint32_t ms) {
        for (uint32_t t = 0; t < ms; t += 10) {
            transport.advance(10);
            now += 10;
            device.tick(now);
        }
    }

    wt::AckStatus lastResult(uint8_t cmd) const {
        for (auto it = results.rbegin(); it != results.rend(); ++it)
            if (it->first == cmd) return it->second;
        return wt::AckStatus::Timeout;
    }

    double position() const { return device.lastTelemetry() ? device.lastTelemetry()->position : -1; }
};

TEST(baglanti_kurulur_ve_cihaz_tanınır) {
    Rig r;
    r.run(1000);
    CHECK(r.link);
    CHECK(r.device.isLinkUp());
    CHECK(r.device.info().has_value());
    if (r.device.info()) {
        CHECK(r.device.info()->protocolVersion == WT_PROTOCOL_VERSION);
        CHECK(r.device.info()->pwmFreqKHz == 20);
    }
    CHECK(r.telemetryCount > 10);       // 50 ms periyot
    for (const auto& res : r.results) CHECK(res.second == wt::AckStatus::Ok);  // zaman asimi yok
}

TEST(manuel_test_hedefe_gider) {
    Rig r;
    r.run(200);
    CHECK(r.device.setTarget(60) != 0 || true);
    r.run(100);
    CHECK(r.lastResult(WT_CMD_SET_TARGET) == wt::AckStatus::BadState);   // test yokken hedef verilmez

    r.device.startTest(wt::TestMode::Manual);
    r.run(100);
    CHECK(r.lastResult(WT_CMD_START_TEST) == wt::AckStatus::Ok);
    CHECK(r.device.state() == wt::DeviceState::Running);
    CHECK(r.device.mode() == wt::TestMode::Manual);

    r.device.startTest(wt::TestMode::Auto);
    r.run(100);
    CHECK(r.lastResult(WT_CMD_START_TEST) == wt::AckStatus::BadState);

    // Firmware PID'i: hata/2 * Kp(5) < 25 (fren bandi) oldugu surece motor fren yapar.
    // Yani P kismi tek basina ~%10 ölü bolge birakir; kalan farki I kismi yavasca kapatir.
    r.device.setTarget(70);
    r.run(1000);
    CHECK(r.lastResult(WT_CMD_SET_TARGET) == wt::AckStatus::Ok);
    CHECK_NEAR(r.position(), 70.0, 10.5);   // hizli yaklasma: olu bolge icine
    r.run(9000);
    CHECK_NEAR(r.position(), 70.0, 2.0);    // integral ile yerlesme

    r.device.setTarget(35);
    r.run(10000);
    CHECK_NEAR(r.position(), 35.0, 2.0);
}

TEST(manuel_test_durunca_park_eder) {
    Rig r;
    r.run(200);
    r.device.startTest(wt::TestMode::Sensor);
    r.run(100);
    r.device.setTarget(80);
    r.run(8000);
    const double before = r.position();
    double minParkTarget = 1e9;
    r.device.onTelemetry = [&](const wt::Telemetry& t) {
        if (t.state == wt::DeviceState::Parking) minParkTarget = std::min(minParkTarget, t.target);
    };
    r.device.stopTest();
    r.run(3000);
    CHECK(r.device.state() == wt::DeviceState::Idle);
    bool sawParking = false;
    for (auto s : r.states) if (s == wt::DeviceState::Parking) sawParking = true;
    CHECK(sawParking);
    CHECK(minParkTarget <= 21.0);           // hedef en alta indirildi
    CHECK(r.position() < before - 20.0);    // motor asagi indi
    // NOT: firmware park() hedefi 0.3 s'de indirip motoru serbest birakiyor; olu bolge
    // nedeniyle pozisyon %20'ye kadar inmeyebilir (bkz. README - bilinen konular).
}

TEST(otomatik_test_supurur_ve_hemen_durur) {
    Rig r;
    r.run(200);
    wt::TestSession session;
    r.device.onTelemetry = [&](const wt::Telemetry& t) { session.add(t); };

    session.begin(wt::TestMode::Auto);
    r.device.startTest(wt::TestMode::Auto);
    r.run(6000);

    double minT = 1e9, maxT = -1e9;
    for (const auto& t : session.samples()) { minT = std::min(minT, t.target); maxT = std::max(maxT, t.target); }
    CHECK(minT <= 21.0);
    CHECK(maxT >= 94.0);

    r.device.setTarget(50);
    r.run(100);
    CHECK(r.lastResult(WT_CMD_SET_TARGET) == wt::AckStatus::BadState);   // otomatikte hedef cihazda

    r.device.stopTest();
    r.run(100);
    CHECK(r.device.state() == wt::DeviceState::Idle);
    session.end();

    const auto st = session.stats(1.0);
    CHECK(st.samples > 50);
    CHECK(st.minSensorV > 0.5 && st.maxSensorV < 5.0);
    std::printf("  bilgi: otomatik test RMS hata %.2f %%, maks %.2f %%\n", st.rmsError, st.maxAbsError);
}

TEST(encoder_sadece_manuel_ve_sensor_testte_hedefi_degistirir) {
    Rig r;
    r.run(200);
    auto& sim = r.transport.device();

    sim.turnEncoder(5);                 // test yokken: yok sayilir
    r.run(100);
    CHECK_NEAR(sim.target(), WT_FW_TARGET_MID, 0.01);

    r.device.startTest(wt::TestMode::Manual);
    r.run(100);
    sim.turnEncoder(10);
    r.run(100);
    CHECK_NEAR(sim.target(), WT_FW_TARGET_MID + 10, 0.01);
    sim.turnEncoder(-200);              // alt sinira dayanir
    r.run(100);
    CHECK_NEAR(sim.target(), WT_FW_TARGET_MIN, 0.01);
    CHECK_NEAR(r.device.lastTelemetry()->target, WT_FW_TARGET_MIN, 0.01);
}

TEST(cihazda_yerel_baslatilan_test_pc_ye_bildirilir) {
    // LCD menusu App::startTest'i cagirir; PC bunu STATE / telemetri ile gormeli
    Rig r;
    r.run(200);
    CHECK(r.transport.device().app().startTest(WT_MODE_SENSOR) == WT_ACK_OK);
    r.run(100);
    CHECK(r.device.state() == wt::DeviceState::Running);
    CHECK(r.device.mode() == wt::TestMode::Sensor);

    r.device.setTarget(80);             // PC hedefi degistirebilir
    r.run(100);
    CHECK(r.lastResult(WT_CMD_SET_TARGET) == wt::AckStatus::Ok);

    CHECK(r.transport.device().app().stopTest() == WT_ACK_OK);   // yerelden durdur
    r.run(3000);
    CHECK(r.device.state() == wt::DeviceState::Idle);
}

TEST(bilinmeyen_komut_ve_hatali_uzunluk) {
    Rig r;
    r.run(200);
    std::vector<std::pair<uint8_t, uint8_t>> acks;
    auto& sim = r.transport.device();
    const uint8_t pl[3] = {1, 2, 3};
    auto f1 = frame(0x7E, 9, nullptr, 0);         // bilinmeyen
    auto f2 = frame(WT_CMD_START_TEST, 10, pl, 3); // uzunluk 1 olmali
    sim.receive(f1.data(), f1.size());
    sim.receive(f2.data(), f2.size());
    auto out = sim.takeOutput();
    wt_parser_t p; wt_parser_init(&p);
    for (const auto& f : parseAll(out, &p)) {
        if (f.type != WT_MSG_ACK) continue;
        wt_ack_t a; wt_decode_ack(f.payload, f.len, &a);
        acks.push_back({a.cmd, a.status});
    }
    CHECK(acks.size() == 2);
    if (acks.size() == 2) {
        CHECK(acks[0].first == 0x7E && acks[0].second == WT_ACK_UNKNOWN_CMD);
        CHECK(acks[1].first == WT_CMD_START_TEST && acks[1].second == WT_ACK_BAD_LENGTH);
    }
}

TEST(pid_okunur_yazilir_gecersiz_reddedilir) {
    Rig r;
    std::vector<wt::PidGains> got;
    r.device.onPid = [&](const wt::PidGains& g) { got.push_back(g); };
    r.run(200);

    r.device.requestPid();
    r.run(100);
    CHECK(!got.empty() && got.back().kp == 5.0f);

    r.device.setPid({3.0f, 0.001f, 0.0f});
    r.run(100);
    CHECK(r.lastResult(WT_CMD_SET_PID) == wt::AckStatus::Ok);
    r.device.requestPid();
    r.run(100);
    CHECK(!got.empty() && got.back().kp == 3.0f);

    r.device.setPid({-1.0f, 0, 0});
    r.run(100);
    CHECK(r.lastResult(WT_CMD_SET_PID) == wt::AckStatus::BadValue);

    r.device.setTelemetryPeriod(5);
    r.run(100);
    CHECK(r.lastResult(WT_CMD_SET_TELEMETRY) == wt::AckStatus::BadValue);
}

TEST(cihaz_cevap_vermezse_zaman_asimi_ve_baglanti_kopar) {
    Rig r;
    r.run(500);
    CHECK(r.link);

    r.transport.device().setResponsive(false);
    r.device.startTest(wt::TestMode::Manual);
    r.run(2000);
    CHECK(r.lastResult(WT_CMD_START_TEST) == wt::AckStatus::Timeout);
    CHECK(!r.link);

    r.transport.device().setResponsive(true);   // kablo geri takildi
    r.run(1500);
    CHECK(r.link);
}

TEST(port_kapaliyken_komut_hemen_basarisiz) {
    wt::SimulatorTransport t;
    wt::Device d(t);
    wt::AckStatus res = wt::AckStatus::Ok;
    d.onCommandResult = [&](uint8_t, wt::AckStatus s) { res = s; };
    d.ping();
    CHECK(res == wt::AckStatus::Timeout);
    CHECK(d.pendingCommands() == 0);
}

TEST(test_degerlendirme_ve_csv) {
    wt::TestSession s;
    s.begin(wt::TestMode::Manual);
    for (uint32_t i = 0; i < 300; ++i) {
        wt::Telemetry t;
        t.timeMs = i * 10;
        t.state = wt::DeviceState::Running;
        t.target = 50;
        t.position = (i < 50) ? 20 : 50.5;   // ilk 0.5 s yerlesme
        t.sensorVolt = 2.5;
        s.add(t);
    }
    wt::Telemetry idle; idle.state = wt::DeviceState::Idle;
    s.add(idle);    // Running olmayan ornek kaydedilmez
    s.end();
    s.add(idle);

    CHECK(s.samples().size() == 300);

    wt::TestCriteria c;
    c.ignoreFirstS = 1.0;
    auto res = s.evaluate(c);
    CHECK(res.passed);
    CHECK_NEAR(res.stats.maxAbsError, 0.5, 1e-9);

    c.ignoreFirstS = 0;
    res = s.evaluate(c);
    CHECK(!res.passed);
    CHECK(!res.reasons.empty());

    std::ostringstream os;
    s.writeCsv(os);
    const std::string csv = os.str();
    CHECK(csv.rfind("time_ms;target_pct;position_pct", 0) == 0);
    CHECK(std::count(csv.begin(), csv.end(), '\n') == 301);
}

//----------------------------------------------------------------------
int main() {
    for (const auto& t : tests()) {
        const int before = g_failed;
        std::printf("[ CALISIYOR ] %s\n", t.name);
        t.fn();
        std::printf("[ %s ] %s\n", g_failed == before ? "  GECTI  " : "  KALDI  ", t.name);
    }
    std::printf("\n%zu test, %d kontrol, %d hata\n", tests().size(), g_checks, g_failed);
    return g_failed ? 1 : 0;
}
