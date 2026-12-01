// MainWindow.h - arayuz. Is mantigi core'da (wt::Device, wt::TestSession);
// burada sadece kullanici etkilesimi ve gosterim var.
#pragma once

#include "wt/Device.h"
#include "wt/SimulatorTransport.h"
#include "wt/TestSession.h"

#include <QElapsedTimer>
#include <QMainWindow>
#include <QStringList>
#include <QTimer>
#include <memory>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSlider;
class PlotWidget;
class SerialTransport;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    // Kurulum
    QWidget* buildConnectionBar();
    QWidget* buildTestPanel();
    QWidget* buildValuesPanel();
    QWidget* buildPidPanel();
    QWidget* buildResultPanel();

    // Baglanti
    void refreshPorts();
    void watchPorts();          // bagli degilken port takilip cikarilmasini izler
    void toggleConnection();
    void connectDevice();
    void disconnectDevice();
    void attachDevice(wt::ITransport& transport);

    // Core olaylari
    void onTelemetry(const wt::Telemetry& t);
    void onStateChanged(wt::DeviceState s, wt::TestMode m);
    void onCommandResult(uint8_t cmd, wt::AckStatus status);
    void onLinkChanged(bool up);

    void tick();
    void sendTargetFromUi();
    void finishSession();
    void saveCsv();
    void updateControls();
    void log(const QString& text);

    // Core
    std::unique_ptr<SerialTransport>         m_serial;   // WT_HAS_SERIALPORT yoksa hep bos
    std::unique_ptr<wt::SimulatorTransport>  m_sim;
    std::unique_ptr<wt::Device>              m_device;
    wt::TestSession                          m_session;
    bool                                     m_hasResult = false;

    QTimer        m_tickTimer;
    QTimer        m_targetDebounce;
    QTimer        m_portWatch;
    QStringList   m_knownPorts;
    QElapsedTimer m_clock;
    qint64        m_lastSimMs = 0;

    // Baglanti
    QComboBox*   m_portCombo = nullptr;
    QComboBox*   m_baudCombo = nullptr;
    QPushButton* m_connectButton = nullptr;
    QLabel*      m_linkLabel = nullptr;
    QLabel*      m_infoLabel = nullptr;

    // Test
    QPushButton* m_manualButton = nullptr;
    QPushButton* m_autoButton = nullptr;
    QPushButton* m_sensorButton = nullptr;
    QPushButton* m_stopButton = nullptr;
    QSlider*        m_targetSlider = nullptr;
    QDoubleSpinBox* m_targetSpin = nullptr;

    // Degerler
    QLabel* m_valTarget = nullptr;
    QLabel* m_valPosition = nullptr;
    QLabel* m_valError = nullptr;
    QLabel* m_valSensor = nullptr;
    QLabel* m_valAdc = nullptr;
    QLabel* m_valPwm = nullptr;
    QLabel* m_valDrive = nullptr;
    QLabel* m_valState = nullptr;

    // PID
    QDoubleSpinBox* m_kp = nullptr;
    QDoubleSpinBox* m_ki = nullptr;
    QDoubleSpinBox* m_kd = nullptr;
    QPushButton*    m_pidRead = nullptr;
    QPushButton*    m_pidWrite = nullptr;

    // Sonuc
    QDoubleSpinBox* m_critMaxErr = nullptr;
    QDoubleSpinBox* m_critRms = nullptr;
    QLabel*         m_resultLabel = nullptr;
    QPushButton*    m_csvButton = nullptr;

    PlotWidget*     m_plot = nullptr;
    QPlainTextEdit* m_log = nullptr;
};
