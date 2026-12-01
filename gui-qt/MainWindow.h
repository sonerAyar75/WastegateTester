// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    MainWindow.h
 * @brief   Main window of the desktop application.
 * @ingroup gui
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */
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

/**
 * @brief Main window: connection, test control, live values, PID, results and log.
 *
 * The business logic is in the core (wt::Device, wt::TestSession); this
 * class only handles user interaction and display. The device can be a real
 * board on a serial port or the built-in simulator (wt::SimulatorTransport).
 *
 * @headerfile MainWindow.h "MainWindow.h"
 */
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    /** @brief Build the user interface and start the timers. @param parent Parent widget. */
    explicit MainWindow(QWidget* parent = nullptr);
    /** @brief Disconnect and release the device. */
    ~MainWindow() override;

private:
    /**
     * @name UI construction
     * Each function builds one group box and returns it.
     * @{
     */
    QWidget* buildConnectionBar();      ///< Port / baud selection, connect button, link state.
    QWidget* buildTestPanel();          ///< Test start/stop buttons and target controls.
    QWidget* buildValuesPanel();        ///< Live measurement values.
    QWidget* buildPidPanel();           ///< PID gain editor.
    QWidget* buildResultPanel();        ///< Pass/fail criteria, result and CSV export.
    /** @} */

    /**
     * @name Connection
     * @{
     */
    void refreshPorts();                ///< Fill the port list (serial ports plus "Simulator").
    void watchPorts();          ///< Watch for ports being plugged in or removed while disconnected.
    void toggleConnection();            ///< Connect or disconnect, depending on the current state.
    void connectDevice();               ///< Open the selected port or the simulator and attach a wt::Device.
    void disconnectDevice();            ///< Stop any recording, close the transport and release the device.
    void attachDevice(wt::ITransport& transport);   ///< Create a wt::Device on @p transport and connect its callbacks. @param transport Open transport.
    /** @} */

    /**
     * @name Core events
     * @{
     */
    void onTelemetry(const wt::Telemetry& t);                   ///< Update values, plot and session. @param t Sample.
    void onStateChanged(wt::DeviceState s, wt::TestMode m);     ///< Start/stop recording and update controls. @param s State. @param m Mode.
    void onCommandResult(uint8_t cmd, wt::AckStatus status);    ///< Log failed commands. @param cmd Command. @param status Result.
    void onLinkChanged(bool up);                                ///< Update the link indicator; on link-up set the telemetry period and read the PID gains. @param up Link state.
    /** @} */

    void tick();                ///< Periodic timer: advance the simulator and call wt::Device::tick().
    void sendTargetFromUi();    ///< Send the target from the slider / spin box (debounced).
    void finishSession();       ///< End the recording and show the statistics; PASS/FAIL is judged for automatic tests only.
    void saveCsv();             ///< Ask for a file name and save the recorded samples.
    void updateControls();      ///< Enable or disable controls according to the link and device state.
    void log(const QString& text);  ///< Append a time-stamped line to the log. @param text Message.

    /**
     * @name Core objects
     * @{
     */
    std::unique_ptr<SerialTransport>         m_serial;   ///< Serial transport; always empty without WT_HAS_SERIALPORT.
    std::unique_ptr<wt::SimulatorTransport>  m_sim;      ///< Simulator transport, when "Simulator" is selected.
    std::unique_ptr<wt::Device>              m_device;   ///< Device model of the active connection.
    wt::TestSession                          m_session;  ///< Recording of the current / last test.
    bool                                     m_hasResult = false;   ///< true when a finished test can be exported.

    QTimer        m_tickTimer;          ///< Drives tick().
    QTimer        m_targetDebounce;     ///< Delays sending the target while the slider moves.
    QTimer        m_portWatch;          ///< Drives watchPorts().
    QStringList   m_knownPorts;         ///< Ports seen at the last check.
    QElapsedTimer m_clock;              ///< Time base for wt::Device::tick().
    qint64        m_lastSimMs = 0;      ///< Last time the simulator was advanced, ms.
    /** @} */

    /**
     * @name Widgets
     * @{
     */
    // Connection
    QComboBox*   m_portCombo = nullptr;         ///< Port selection.
    QComboBox*   m_baudCombo = nullptr;         ///< Baud rate selection.
    QPushButton* m_connectButton = nullptr;     ///< Connect / disconnect.
    QLabel*      m_linkLabel = nullptr;         ///< Link state indicator.
    QLabel*      m_infoLabel = nullptr;         ///< Firmware info.

    // Test
    QPushButton* m_manualButton = nullptr;      ///< Start manual test.
    QPushButton* m_autoButton = nullptr;        ///< Start automatic test.
    QPushButton* m_sensorButton = nullptr;      ///< Start sensor test.
    QPushButton* m_stopButton = nullptr;        ///< Stop test.
    QSlider*        m_targetSlider = nullptr;   ///< Target slider.
    QDoubleSpinBox* m_targetSpin = nullptr;     ///< Target spin box.

    // Values
    QLabel* m_valTarget = nullptr;      ///< Target value.
    QLabel* m_valPosition = nullptr;    ///< Position value.
    QLabel* m_valError = nullptr;       ///< Error value.
    QLabel* m_valSensor = nullptr;      ///< Sensor voltage.
    QLabel* m_valAdc = nullptr;         ///< Raw ADC value.
    QLabel* m_valPwm = nullptr;         ///< PWM duty cycle.
    QLabel* m_valDrive = nullptr;       ///< Drive state.
    QLabel* m_valState = nullptr;       ///< Device state and mode.

    // PID
    QDoubleSpinBox* m_kp = nullptr;         ///< Kp editor.
    QDoubleSpinBox* m_ki = nullptr;         ///< Ki editor.
    QDoubleSpinBox* m_kd = nullptr;         ///< Kd editor.
    QPushButton*    m_pidRead = nullptr;    ///< Read gains from the device.
    QPushButton*    m_pidWrite = nullptr;   ///< Write gains to the device.

    // Result
    QDoubleSpinBox* m_critMaxErr = nullptr;     ///< Maximum absolute error criterion.
    QDoubleSpinBox* m_critRms = nullptr;        ///< Maximum RMS error criterion.
    QLabel*         m_resultLabel = nullptr;    ///< PASS / FAIL display.
    QPushButton*    m_csvButton = nullptr;      ///< Save CSV.

    PlotWidget*     m_plot = nullptr;   ///< Live plot.
    QPlainTextEdit* m_log = nullptr;    ///< Event log.
    /** @} */
};
