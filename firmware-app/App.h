// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    App.h
 * @brief   Hardware-independent application layer of the tester.
 * @ingroup firmware_app
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#ifndef WT_FW_APP_H_
#define WT_FW_APP_H_

#include <stdint.h>

#include "Hal.h"
#include "PositionController.h"
#include "wt_fw_config.h"
#include "../protocol/wt_protocol.h"

namespace wtfw {

/**
 * @brief Hardware-independent application of the Wastegate & Sensor Tester.
 *
 * Responsibilities:
 *  - Serial protocol: frame parsing, command table, ACK / telemetry / state messages.
 *  - Test flow: IDLE -> RUNNING -> (PARKING) -> IDLE in manual, automatic or sensor mode.
 *  - Timing: control loop, automatic sweep, parking and telemetry, all based on Hal::millis().
 *
 * Commands received over the serial port and the local user interface (the
 * LCD menu) call the @b same functions (startTest(), stopTest(),
 * setTargetX10(), ...), so the device state is kept in one place no matter
 * which side controls it.
 *
 * Written in C++98 and uses no dynamic memory.
 *
 * @par Usage (main loop)
 * @code
 * App app(hal);
 * app.begin();
 * for (;;) {
 *     while (serial byte available) app.onSerialByte(b);
 *     app.poll();
 * }
 * @endcode
 *
 * @par Adding a new command
 *  1. protocol/wt_protocol.h: define a @c WT_CMD_xxx code.
 *  2. App.h: declare a private @c cmdXxx(const wt_frame_t&) handler.
 *  3. App.cpp: add a <tt>{ WT_CMD_xxx, length, &App::cmdXxx }</tt> row to
 *     #kCommands and implement the handler.
 *  4. core/Device: add the function that sends the command from the PC.
 */
class App {
public:
	/**
	 * @brief Construct the application.
	 * @param hal Hardware abstraction; must outlive the App.
	 */
	explicit App(Hal& hal);

	/** @brief Initialize timers, release the motor, discard stale encoder steps and take a first sensor sample. */
	void begin();
	/**
	 * @brief Feed one byte received from the serial port.
	 *
	 * A complete, valid frame is dispatched to its command handler immediately.
	 * @param b Received byte.
	 */
	void onSerialByte(uint8_t b);
	/**
	 * @brief Run all periodic work; call as often as possible from the main loop.
	 *
	 * Samples the sensor, applies encoder steps, advances the automatic sweep
	 * and parking ramps, runs the control loop and sends telemetry when due.
	 */
	void poll();

	/**
	 * @name Operations
	 * Shared by the serial commands and the local menu.
	 * Each returns a #wt_ack_status_t value.
	 * @{
	 */
	/**
	 * @brief  Start a test.
	 * @param  mode  #WT_MODE_MANUAL, #WT_MODE_AUTO or #WT_MODE_SENSOR.
	 * @return #WT_ACK_OK, #WT_ACK_BAD_VALUE for an invalid mode or
	 *         #WT_ACK_BAD_STATE if the device is not idle.
	 */
	uint8_t startTest(uint8_t mode);
	/**
	 * @brief  Stop the running test.
	 *
	 * Automatic mode brakes immediately. Manual and sensor modes enter
	 * #WT_STATE_PARKING and ramp the target down to the minimum first.
	 * @return Always #WT_ACK_OK.
	 */
	uint8_t stopTest();
	/**
	 * @brief  Set the target position.
	 * @param  targetX10  Target in percent x10, #WT_TARGET_MIN_X10..#WT_TARGET_MAX_X10.
	 * @return #WT_ACK_OK, #WT_ACK_BAD_VALUE if out of range or
	 *         #WT_ACK_BAD_STATE if no manual/sensor test is running.
	 */
	uint8_t setTargetX10(int16_t targetX10);
	/**
	 * @brief  Set the PID gains.
	 * @param  g  New gains; must be finite and non-negative.
	 * @return #WT_ACK_OK or #WT_ACK_BAD_VALUE.
	 */
	uint8_t setGains(const Gains& g);
	/**
	 * @brief  Set the telemetry period.
	 * @param  ms  Period in milliseconds, #WT_FW_TELEMETRY_MIN_MS..#WT_FW_TELEMETRY_MAX_MS, or 0 to disable.
	 * @return #WT_ACK_OK or #WT_ACK_BAD_VALUE.
	 */
	uint8_t setTelemetryPeriod(uint16_t ms);
	/** @} */

	/**
	 * @name State accessors
	 * Used by the LCD display.
	 * @{
	 */
	uint8_t  state() const          { return m_state; }		/**< Current #wt_state_t. */
	uint8_t  mode() const           { return m_mode; }		/**< Current #wt_mode_t. */
	int16_t  targetX10() const;								/**< Target position in percent x10. */
	int16_t  positionX10() const;							/**< Measured (clamped) position in percent x10. */
	uint16_t adcRaw() const         { return m_adc; }		/**< Last raw position ADC value. */
	uint16_t sensorMilliVolt() const;						/**< Position sensor voltage in mV. */
	uint8_t  drive() const          { return m_drive; }		/**< Last drive decision, see #wt_drive_t. */
	uint8_t  pwmPercent() const     { return m_powered ? m_pwm : 0; }	/**< PWM duty cycle; 0 when the motor is not powered. */
	const Gains& gains() const      { return m_controller.gains(); }	/**< Active PID gains. */
	bool     targetFromUser() const;	/**< True while a manual or sensor test is running (target set by the user). */

	/** @brief Communication statistics. @return Number of received frames dropped because of a CRC error. */
	uint16_t rxCrcErrors() const    { return m_parser.crcErrors; }
	/** @} */

private:
	/** @brief Pointer to a command handler member function. */
	typedef void (App::*CommandHandler)(const wt_frame_t& f);
	/** @brief One row of the command table. */
	struct CommandEntry {
		uint8_t        type;		/**< Command type (@c WT_CMD_*). */
		uint8_t        length;      /**< Expected payload length. */
		CommandHandler handler;		/**< Handler called for a frame of this type. */
	};
	static const CommandEntry kCommands[];	/**< Command table; one row per supported command. */
	static const uint8_t      kCommandCount;	/**< Number of rows in #kCommands. */

	/**
	 * @brief Look up a frame in the command table and call its handler.
	 *
	 * Replies with #WT_ACK_BAD_LENGTH or #WT_ACK_UNKNOWN_CMD when appropriate.
	 * @param f Received frame.
	 */
	void dispatch(const wt_frame_t& f);

	/**
	 * @name Command handlers
	 * Each handler receives a frame whose payload length has already been checked.
	 * @param f Received command frame.
	 * @{
	 */
	void cmdPing(const wt_frame_t& f);			/**< #WT_CMD_PING: reply with ACK. */
	void cmdGetInfo(const wt_frame_t& f);		/**< #WT_CMD_GET_INFO: reply with ACK and #WT_MSG_INFO. */
	void cmdStartTest(const wt_frame_t& f);		/**< #WT_CMD_START_TEST: ACK first, then start the test. */
	void cmdStopTest(const wt_frame_t& f);		/**< #WT_CMD_STOP_TEST: ACK, then stop the test. */
	void cmdSetTarget(const wt_frame_t& f);		/**< #WT_CMD_SET_TARGET: set the target position. */
	void cmdSetPid(const wt_frame_t& f);		/**< #WT_CMD_SET_PID: set the PID gains. */
	void cmdGetPid(const wt_frame_t& f);		/**< #WT_CMD_GET_PID: reply with ACK and #WT_MSG_PID. */
	void cmdSetTelemetry(const wt_frame_t& f);	/**< #WT_CMD_SET_TELEMETRY: set the telemetry period. */
	/** @} */

	/**
	 * @name Transmission
	 * @{
	 */
	/** @brief Encode and send a frame. @param type Message type. @param seq Sequence number. @param payload Payload bytes. @param len Payload length. */
	void sendFrame(uint8_t type, uint8_t seq, const uint8_t* payload, uint8_t len);
	/** @brief Send an ACK. @param cmd Acknowledged command. @param seq Sequence number of the command. @param status #wt_ack_status_t. */
	void sendAck(uint8_t cmd, uint8_t seq, uint8_t status);
	/** @brief Send #WT_MSG_STATE with the current state and mode. */
	void sendState();
	/** @brief Send one #WT_MSG_TELEMETRY sample. */
	void sendTelemetry();
	/** @} */

	/**
	 * @name Test flow
	 * @{
	 */
	/** @brief Change state and mode; sends #WT_MSG_STATE if either changed. @param state New #wt_state_t. @param mode New #wt_mode_t. */
	void setState(uint8_t state, uint8_t mode);
	/** @brief Switch the motor off and return to idle. @param brake true to brake, false to coast. */
	void shutdown(bool brake);
	/** @brief Read the position ADC and update the clamped position. */
	void sampleSensor();
	/** @brief Run one controller step and apply its output to the motor. */
	void controlStep();
	/** @brief Apply pending encoder steps to the target (manual and sensor modes only). */
	void applyEncoder();
	/** @} */

	Hal&                m_hal;			/**< Hardware abstraction. */
	wt_parser_t         m_parser;		/**< Receive frame parser. */
	uint8_t             m_txSeq;		/**< Sequence number for unsolicited messages. */
	PositionController  m_controller;	/**< Position PID controller. */

	uint8_t  m_state;		/**< Current #wt_state_t. */
	uint8_t  m_mode;		/**< Current #wt_mode_t. */
	float    m_target;      /**< Target position, %. */
	int16_t  m_autoPos;		/**< Next target of the automatic sweep, %. */
	int8_t   m_autoDir;		/**< Sweep direction: +1 up, -1 down. */
	bool     m_powered;		/**< true while the control loop drives the motor. */
	uint8_t  m_drive;		/**< Last drive decision. */
	uint8_t  m_pwm;			/**< Last PWM duty cycle, %. */

	uint16_t m_adc;			/**< Last raw position ADC value. */
	float    m_position;    /**< Measured position, % (clamped). */

	uint16_t m_telemetryPeriod;	/**< Telemetry period in ms; 0 = disabled. */
	uint32_t m_lastControl;		/**< Time of the last control step, ms. */
	uint32_t m_lastAutoStep;	/**< Time of the last sweep step, ms. */
	uint32_t m_lastParkStep;	/**< Time of the last parking step, ms. */
	uint32_t m_lastTelemetry;	/**< Time of the last telemetry message, ms. */
};

} /* namespace wtfw */

#endif /* WT_FW_APP_H_ */
