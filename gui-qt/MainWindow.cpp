// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    MainWindow.cpp
 * @brief   Implementation of MainWindow.
 * @ingroup gui
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * @note User-visible texts are wrapped in tr() so that they can be translated.
 */

#include "MainWindow.h"
#include "PlotWidget.h"
#ifdef WT_HAS_SERIALPORT
#include "SerialTransport.h"
#include <QSerialPortInfo>
#else
// Without Qt Serial Port m_serial is never created, but unique_ptr needs a complete type.
class SerialTransport : public wt::ITransport {
public:
    bool isOpen() const override { return false; }
    bool write(const uint8_t*, size_t) override { return false; }
};
#endif

#include <QComboBox>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSlider>
#include <QSplitter>
#include <QStatusBar>
#include <QTime>
#include <QVBoxLayout>

namespace {
/// Port list entry that selects the built-in simulator.
const QString kSimulatorItem = QStringLiteral("Simulator (no device)");
constexpr int kTickMs = 20;                     ///< Period of MainWindow::tick(), ms.
constexpr uint16_t kTelemetryPeriodMs = 50;     ///< Telemetry period requested from the device, ms.

/// Convert a UTF-8 C string from the core to a QString.
QString qs(const char* s) { return QString::fromUtf8(s); }
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Wastegate & Sensor Tester"));

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->addWidget(buildConnectionBar());

    auto* left = new QWidget;
    auto* leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->addWidget(buildTestPanel());
    leftLayout->addWidget(buildValuesPanel());
    leftLayout->addWidget(buildPidPanel());
    leftLayout->addWidget(buildResultPanel());
    leftLayout->addStretch();
    left->setMaximumWidth(340);

    m_plot = new PlotWidget;
    m_log = new QPlainTextEdit;
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(2000);

    auto* rightSplit = new QSplitter(Qt::Vertical);
    rightSplit->addWidget(m_plot);
    rightSplit->addWidget(m_log);
    rightSplit->setStretchFactor(0, 3);
    rightSplit->setStretchFactor(1, 1);

    auto* body = new QHBoxLayout;
    body->addWidget(left);
    body->addWidget(rightSplit, 1);
    root->addLayout(body, 1);

    setCentralWidget(central);
    resize(1100, 720);

    m_clock.start();
    connect(&m_tickTimer, &QTimer::timeout, this, &MainWindow::tick);
    m_tickTimer.start(kTickMs);

    m_targetDebounce.setSingleShot(true);
    m_targetDebounce.setInterval(120);
    connect(&m_targetDebounce, &QTimer::timeout, this, &MainWindow::sendTargetFromUi);

    refreshPorts();
    connect(&m_portWatch, &QTimer::timeout, this, &MainWindow::watchPorts);
    m_portWatch.start(1500);
    updateControls();
#ifdef WT_HAS_SERIALPORT
    log(tr("Ready. Select a port and press Connect (choose Simulator if no device is attached)."));
#else
    log(tr("WARNING: built without the Qt Serial Port module - only the Simulator is available. "
           "For a real device install 'Qt Serial Port' with the Qt Maintenance Tool and rebuild."));
#endif
}

MainWindow::~MainWindow() {
    m_device.reset();   // before the transports
}

//======================================================================
// UI construction
//======================================================================
QWidget* MainWindow::buildConnectionBar() {
    auto* w = new QWidget;
    auto* l = new QHBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);

    m_portCombo = new QComboBox;
    m_portCombo->setMinimumWidth(220);
    auto* refresh = new QPushButton(tr("Refresh"));
    m_baudCombo = new QComboBox;
    for (int b : {115200, 57600, 38400, 9600}) m_baudCombo->addItem(QString::number(b), b);
    m_connectButton = new QPushButton(tr("Connect"));
    m_linkLabel = new QLabel;
    m_infoLabel = new QLabel;

    l->addWidget(new QLabel(tr("Port:")));
    l->addWidget(m_portCombo);
    l->addWidget(refresh);
    l->addWidget(new QLabel(tr("Baud:")));
    l->addWidget(m_baudCombo);
    l->addWidget(m_connectButton);
    l->addSpacing(16);
    l->addWidget(m_linkLabel);
    l->addWidget(m_infoLabel);
    l->addStretch();

    connect(refresh, &QPushButton::clicked, this, &MainWindow::refreshPorts);
    connect(m_connectButton, &QPushButton::clicked, this, &MainWindow::toggleConnection);
    return w;
}

QWidget* MainWindow::buildTestPanel() {
    auto* g = new QGroupBox(tr("Test"));
    auto* l = new QGridLayout(g);

    m_manualButton = new QPushButton(tr("Manual"));
    m_autoButton = new QPushButton(tr("Automatic"));
    m_sensorButton = new QPushButton(tr("Sensor"));
    m_stopButton = new QPushButton(tr("Stop"));
    m_stopButton->setStyleSheet("font-weight: bold;");

    l->addWidget(m_manualButton, 0, 0);
    l->addWidget(m_autoButton, 0, 1);
    l->addWidget(m_sensorButton, 0, 2);
    l->addWidget(m_stopButton, 1, 0, 1, 3);

    m_targetSlider = new QSlider(Qt::Horizontal);
    m_targetSlider->setRange(WT_TARGET_MIN_X10, WT_TARGET_MAX_X10);
    m_targetSlider->setSingleStep(5);
    m_targetSlider->setPageStep(50);
    m_targetSpin = new QDoubleSpinBox;
    m_targetSpin->setRange(WT_TARGET_MIN_X10 / 10.0, WT_TARGET_MAX_X10 / 10.0);
    m_targetSpin->setDecimals(1);
    m_targetSpin->setSingleStep(0.5);
    m_targetSpin->setSuffix(" %");

    l->addWidget(new QLabel(tr("Target:")), 2, 0);
    l->addWidget(m_targetSlider, 2, 1);
    l->addWidget(m_targetSpin, 2, 2);

    const int mid = (WT_TARGET_MIN_X10 + WT_TARGET_MAX_X10) / 2;
    m_targetSlider->setValue(mid);
    m_targetSpin->setValue(mid / 10.0);

    auto start = [this](wt::TestMode m) {
        if (!m_device) return;
        m_device->startTest(m);
    };
    connect(m_manualButton, &QPushButton::clicked, this, [=] { start(wt::TestMode::Manual); });
    connect(m_autoButton, &QPushButton::clicked, this, [=] { start(wt::TestMode::Auto); });
    connect(m_sensorButton, &QPushButton::clicked, this, [=] { start(wt::TestMode::Sensor); });
    connect(m_stopButton, &QPushButton::clicked, this, [this] { if (m_device) m_device->stopTest(); });

    connect(m_targetSlider, &QSlider::valueChanged, this, [this](int v) {
        QSignalBlocker b(m_targetSpin);
        m_targetSpin->setValue(v / 10.0);
        m_targetDebounce.start();
    });
    connect(m_targetSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double v) {
        QSignalBlocker b(m_targetSlider);
        m_targetSlider->setValue(int(qRound(v * 10)));
        m_targetDebounce.start();
    });
    return g;
}

QWidget* MainWindow::buildValuesPanel() {
    auto* g = new QGroupBox(tr("Live values"));
    auto* f = new QFormLayout(g);
    auto mk = [] {
        auto* l = new QLabel("-");
        l->setStyleSheet("font-family: monospace; font-size: 11pt;");
        return l;
    };
    m_valTarget = mk();   f->addRow(tr("Target:"), m_valTarget);
    m_valPosition = mk(); f->addRow(tr("Position:"), m_valPosition);
    m_valError = mk();    f->addRow(tr("Error:"), m_valError);
    m_valSensor = mk();   f->addRow(tr("Sensor:"), m_valSensor);
    m_valAdc = mk();      f->addRow(tr("ADC:"), m_valAdc);
    m_valPwm = mk();      f->addRow(tr("PWM:"), m_valPwm);
    m_valDrive = mk();    f->addRow(tr("Drive:"), m_valDrive);
    m_valState = mk();    f->addRow(tr("State:"), m_valState);
    return g;
}

QWidget* MainWindow::buildPidPanel() {
    auto* g = new QGroupBox(tr("PID"));
    auto* l = new QGridLayout(g);
    auto mk = [](double max) {
        auto* s = new QDoubleSpinBox;
        s->setDecimals(6);
        s->setRange(0, max);
        s->setSingleStep(0.0001);
        return s;
    };
    m_kp = mk(100); m_kp->setSingleStep(0.1);
    m_ki = mk(10);
    m_kd = mk(10);
    l->addWidget(new QLabel("Kp"), 0, 0); l->addWidget(m_kp, 0, 1);
    l->addWidget(new QLabel("Ki"), 1, 0); l->addWidget(m_ki, 1, 1);
    l->addWidget(new QLabel("Kd"), 2, 0); l->addWidget(m_kd, 2, 1);
    m_pidRead = new QPushButton(tr("Read from device"));
    m_pidWrite = new QPushButton(tr("Write to device"));
    l->addWidget(m_pidRead, 3, 0);
    l->addWidget(m_pidWrite, 3, 1);

    connect(m_pidRead, &QPushButton::clicked, this, [this] { if (m_device) m_device->requestPid(); });
    connect(m_pidWrite, &QPushButton::clicked, this, [this] {
        if (!m_device) return;
        m_device->setPid({float(m_kp->value()), float(m_ki->value()), float(m_kd->value())});
    });
    return g;
}

QWidget* MainWindow::buildResultPanel() {
    auto* g = new QGroupBox(tr("Test result"));
    auto* l = new QFormLayout(g);
    const wt::TestCriteria def;

    m_critMaxErr = new QDoubleSpinBox;
    m_critMaxErr->setRange(0.1, 50); m_critMaxErr->setSuffix(" %");
    m_critMaxErr->setValue(def.maxAbsError);
    m_critRms = new QDoubleSpinBox;
    m_critRms->setRange(0.1, 50); m_critRms->setSuffix(" %");
    m_critRms->setValue(def.maxRmsError);

    m_resultLabel = new QLabel("-");
    m_resultLabel->setWordWrap(true);
    m_csvButton = new QPushButton(tr("Save as CSV..."));

    l->addRow(tr("Max. error ≤"), m_critMaxErr);
    l->addRow(tr("RMS error ≤"), m_critRms);
    l->addRow(m_resultLabel);
    l->addRow(m_csvButton);

    connect(m_csvButton, &QPushButton::clicked, this, &MainWindow::saveCsv);
    return g;
}

//======================================================================
// Connection
//======================================================================
void MainWindow::refreshPorts() {
    const QString current = m_portCombo->currentText();
    m_portCombo->clear();
#ifdef WT_HAS_SERIALPORT
    for (const auto& info : QSerialPortInfo::availablePorts()) {
        QString text = info.portName();
        if (!info.description().isEmpty()) text += " - " + info.description();
        m_portCombo->addItem(text, info.portName());
    }
#endif
    m_portCombo->addItem(kSimulatorItem, QString());
    const int idx = m_portCombo->findText(current);
    if (idx >= 0) m_portCombo->setCurrentIndex(idx);

    m_knownPorts.clear();
#ifdef WT_HAS_SERIALPORT
    for (const auto& info : QSerialPortInfo::availablePorts()) m_knownPorts << info.portName();
#endif
}

void MainWindow::watchPorts() {
#ifdef WT_HAS_SERIALPORT
    if (m_device) return;   // do not touch the list while connected
    QStringList ports;
    for (const auto& info : QSerialPortInfo::availablePorts()) ports << info.portName();
    if (ports == m_knownPorts) return;

    QStringList added;
    for (const auto& p : ports) if (!m_knownPorts.contains(p)) added << p;
    const bool simulatorSelected = m_portCombo->currentData().toString().isEmpty();

    refreshPorts();
    if (!added.isEmpty()) {
        log(tr("New port: %1").arg(added.join(", ")));
        if (simulatorSelected) {    // if the user has not chosen a port, preselect the new one
            const int idx = m_portCombo->findData(added.first());
            if (idx >= 0) m_portCombo->setCurrentIndex(idx);
        }
    }
#endif
}

void MainWindow::toggleConnection() {
    if (m_device) disconnectDevice();
    else connectDevice();
}

void MainWindow::attachDevice(wt::ITransport& transport) {
    m_device = std::make_unique<wt::Device>(transport);
    m_device->onTelemetry = [this](const wt::Telemetry& t) { onTelemetry(t); };
    m_device->onStateChanged = [this](wt::DeviceState s, wt::TestMode m) { onStateChanged(s, m); };
    m_device->onCommandResult = [this](uint8_t c, wt::AckStatus s) { onCommandResult(c, s); };
    m_device->onLinkChanged = [this](bool up) { onLinkChanged(up); };
    m_device->onInfo = [this](const wt::DeviceInfo& i) {
        m_infoLabel->setText(tr("FW %1.%2 (build %3) · protocol v%4 · PWM %5 kHz")
            .arg(i.fwMajor).arg(i.fwMinor).arg(i.fwBuild).arg(i.protocolVersion).arg(i.pwmFreqKHz));
        if (i.protocolVersion != WT_PROTOCOL_VERSION)
            log(tr("WARNING: device protocol version is %1, the application expects %2.").arg(i.protocolVersion).arg(WT_PROTOCOL_VERSION));
    };
    m_device->onPid = [this](const wt::PidGains& g) {
        m_kp->setValue(g.kp); m_ki->setValue(g.ki); m_kd->setValue(g.kd);
        log(tr("PID read: Kp=%1 Ki=%2 Kd=%3").arg(g.kp).arg(g.ki).arg(g.kd));
    };
    m_device->onDeviceError = [this](uint8_t code) { log(tr("Device error: code %1").arg(code)); };
    m_device->tick(quint64(m_clock.elapsed()));
}

void MainWindow::connectDevice() {
    const QString portName = m_portCombo->currentData().toString();
    m_plot->clear();

    if (portName.isEmpty()) {
        m_sim = std::make_unique<wt::SimulatorTransport>();
        m_sim->open();
        m_lastSimMs = m_clock.elapsed();
        attachDevice(*m_sim);
        log(tr("Connected to the simulator."));
    } else {
#ifdef WT_HAS_SERIALPORT
        m_serial = std::make_unique<SerialTransport>();
        QString err;
        if (!m_serial->open(portName, m_baudCombo->currentData().toInt(), &err)) {
            log(tr("Could not open %1: %2").arg(portName, err));
            m_serial.reset();
            return;
        }
        connect(m_serial.get(), &SerialTransport::portLost, this, [this](const QString& reason) {
            log(tr("Port lost: %1").arg(reason));
            QTimer::singleShot(0, this, &MainWindow::disconnectDevice);
        });
        attachDevice(*m_serial);
        log(tr("%1 opened, waiting for the device...").arg(portName));
#endif
    }
    updateControls();
}

void MainWindow::disconnectDevice() {
    if (m_session.active()) finishSession();
    m_device.reset();
    m_serial.reset();
    m_sim.reset();
    m_infoLabel->clear();
    onLinkChanged(false);
    log(tr("Disconnected."));
    updateControls();
}

//======================================================================
// Core events
//======================================================================
void MainWindow::onLinkChanged(bool up) {
    m_linkLabel->setText(up ? tr("● Connected") : (m_device ? tr("● Waiting for device") : tr("● Not connected")));
    m_linkLabel->setStyleSheet(up ? "color: #1a8f1a; font-weight: bold;" : "color: #b03030; font-weight: bold;");
    if (up && m_device) {
        m_device->setTelemetryPeriod(kTelemetryPeriodMs);
        m_device->requestPid();
        log(tr("Link to the device established."));
    } else if (!up && m_device) {
        log(tr("The device is not responding."));
    }
    updateControls();
}

void MainWindow::onTelemetry(const wt::Telemetry& t) {
    m_valTarget->setText(QString::asprintf("%6.1f %%", t.target));
    m_valPosition->setText(QString::asprintf("%6.1f %%", t.position));
    m_valError->setText(QString::asprintf("%+6.1f %%", t.error()));
    m_valSensor->setText(QString::asprintf("%6.3f V", t.sensorVolt));
    m_valAdc->setText(QString::number(t.adcRaw));
    m_valPwm->setText(QString::asprintf("%3d %%", t.pwmPercent));
    m_valDrive->setText(qs(wt::toString(t.drive)));
    m_valState->setText(QString("%1 / %2").arg(qs(wt::toString(t.state)), qs(wt::toString(t.mode))));

    m_plot->addSample(t.timeMs / 1000.0, t.target, t.position);
    m_session.add(t);
}

void MainWindow::onStateChanged(wt::DeviceState s, wt::TestMode m) {
    log(tr("State: %1 (%2)").arg(qs(wt::toString(s)), qs(wt::toString(m))));

    if (s == wt::DeviceState::Running && !m_session.active()) {
        m_session.begin(m);
        m_resultLabel->setText(tr("Test running..."));
        m_resultLabel->setStyleSheet("");
        if (m != wt::TestMode::Auto) sendTargetFromUi();   // apply the target shown on screen
    } else if (s == wt::DeviceState::Idle && m_session.active()) {
        finishSession();
    }
    updateControls();
}

void MainWindow::onCommandResult(uint8_t cmd, wt::AckStatus status) {
    if (status == wt::AckStatus::Ok) return;
    if (cmd == WT_CMD_PING && status == wt::AckStatus::Timeout) return;  // the link state is already shown
    log(tr("%1: %2").arg(qs(wt::commandName(cmd)), qs(wt::toString(status))));
}

//======================================================================
void MainWindow::tick() {
    const qint64 now = m_clock.elapsed();
    if (m_sim) {
        const qint64 dt = now - m_lastSimMs;
        if (dt > 0) {
            m_sim->advance(uint32_t(qMin<qint64>(dt, 200)));
            m_lastSimMs = now;
        }
    }
    if (m_device) m_device->tick(quint64(now));
}

void MainWindow::sendTargetFromUi() {
    if (!m_device || m_device->state() != wt::DeviceState::Running) return;
    if (m_device->mode() == wt::TestMode::Auto) return;
    m_device->setTarget(m_targetSpin->value());
}

void MainWindow::finishSession() {
    m_session.end();
    wt::TestCriteria c;
    c.maxAbsError = m_critMaxErr->value();
    c.maxRmsError = m_critRms->value();
    const wt::TestResult r = m_session.evaluate(c);
    m_hasResult = !m_session.samples().empty();

    // PASS/FAIL is only meaningful for the automatic test: in manual/sensor
    // tests the user moves the target, so every step looks like an "error".
    const bool judged = m_session.mode() == wt::TestMode::Auto;
    const QString verdict = !judged ? tr("Completed")
                                    : (r.passed ? tr("PASS") : tr("FAIL"));

    QString text = tr("%1 — %2 samples, %3 s\nmax. error %4 %, RMS %5 %, sensor %6–%7 V")
        .arg(verdict)
        .arg(r.stats.samples)
        .arg(r.stats.durationS, 0, 'f', 1)
        .arg(r.stats.maxAbsError, 0, 'f', 2)
        .arg(r.stats.rmsError, 0, 'f', 2)
        .arg(r.stats.minSensorV, 0, 'f', 2)
        .arg(r.stats.maxSensorV, 0, 'f', 2);
    if (judged)
        for (const auto& reason : r.reasons) text += "\n• " + qs(reason.c_str());

    m_resultLabel->setText(text);
    m_resultLabel->setStyleSheet(!judged ? "" : (r.passed ? "color: #1a8f1a;" : "color: #b03030;"));
    log(tr("Test finished: %1").arg(text.section('\n', 0, 0)));
    updateControls();
}

void MainWindow::saveCsv() {
    const QString def = QString("test_%1_%2.csv")
        .arg(qs(wt::toString(m_session.mode())).toLower(),
             QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
    const QString path = QFileDialog::getSaveFileName(this, tr("Save CSV"), def, tr("CSV (*.csv)"));
    if (path.isEmpty()) return;
    if (m_session.saveCsv(path.toLocal8Bit().toStdString()))
        log(tr("Saved: %1").arg(path));
    else
        log(tr("Could not save: %1").arg(path));
}

void MainWindow::updateControls() {
    const bool connected = m_device != nullptr;
    const bool link = connected && m_device->isLinkUp();
    const bool idle = link && m_device->state() == wt::DeviceState::Idle;
    const bool running = link && m_device->state() == wt::DeviceState::Running;
    const bool hostTarget = running && m_device->mode() != wt::TestMode::Auto;

    m_connectButton->setText(connected ? tr("Disconnect") : tr("Connect"));
    m_portCombo->setEnabled(!connected);
    m_baudCombo->setEnabled(!connected);

    m_manualButton->setEnabled(idle);
    m_autoButton->setEnabled(idle);
    m_sensorButton->setEnabled(idle);
    m_stopButton->setEnabled(link && !idle);
    m_targetSlider->setEnabled(hostTarget);
    m_targetSpin->setEnabled(hostTarget);
    m_pidRead->setEnabled(link);
    m_pidWrite->setEnabled(link);
    m_csvButton->setEnabled(m_hasResult && !m_session.active());

    if (!connected) m_linkLabel->setText(tr("● Not connected"));
}

void MainWindow::log(const QString& text) {
    m_log->appendPlainText(QTime::currentTime().toString("HH:mm:ss.zzz") + "  " + text);
}
