// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    App.cpp
 * @brief   Implementation of wtfw::App.
 * @ingroup firmware_app
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "App.h"

#include <math.h>

namespace wtfw {

/*============================================================================
 * Command table - a new command is a new row
 *==========================================================================*/
const App::CommandEntry App::kCommands[] = {
	{ WT_CMD_PING,          0,           &App::cmdPing },
	{ WT_CMD_GET_INFO,      0,           &App::cmdGetInfo },
	{ WT_CMD_START_TEST,    1,           &App::cmdStartTest },
	{ WT_CMD_STOP_TEST,     0,           &App::cmdStopTest },
	{ WT_CMD_SET_TARGET,    2,           &App::cmdSetTarget },
	{ WT_CMD_SET_PID,       WT_PID_SIZE, &App::cmdSetPid },
	{ WT_CMD_GET_PID,       0,           &App::cmdGetPid },
	{ WT_CMD_SET_TELEMETRY, 2,           &App::cmdSetTelemetry },
};
const uint8_t App::kCommandCount = sizeof(App::kCommands) / sizeof(App::kCommands[0]);

/*============================================================================*/
App::App(Hal& hal)
	: m_hal(hal)
	, m_txSeq(0)
	, m_state(WT_STATE_IDLE)
	, m_mode(WT_MODE_NONE)
	, m_target(WT_FW_TARGET_MID)
	, m_autoPos(WT_FW_TARGET_MIN)
	, m_autoDir(1)
	, m_powered(false)
	, m_drive(WT_DRIVE_COAST)
	, m_pwm(0)
	, m_adc(0)
	, m_position(0)
	, m_telemetryPeriod(WT_FW_TELEMETRY_DEFAULT_MS)
	, m_lastControl(0)
	, m_lastAutoStep(0)
	, m_lastParkStep(0)
	, m_lastTelemetry(0)
{
	wt_parser_init(&m_parser);
}

void App::begin() {
	const uint32_t now = m_hal.millis();
	m_lastControl = m_lastAutoStep = m_lastParkStep = m_lastTelemetry = now;
	m_hal.setMotor(WT_DRIVE_COAST, 0);
	m_hal.takeEncoderSteps();	/* discard stale steps */
	sampleSensor();
}

/*============================================================================
 * Main loop
 *==========================================================================*/
void App::onSerialByte(uint8_t b) {
	if (wt_parser_feed(&m_parser, b)) dispatch(m_parser.frame);
}

void App::poll() {
	const uint32_t now = m_hal.millis();

	sampleSensor();
	applyEncoder();

	// Automatic test: sweep the target between MIN and MAX in 1 % steps
	if (m_state == WT_STATE_RUNNING && m_mode == WT_MODE_AUTO
		&& (uint32_t)(now - m_lastAutoStep) >= WT_FW_AUTO_STEP_MS) {
		m_lastAutoStep = now;
		m_target = m_autoPos;
		m_autoPos += m_autoDir;
		if (m_autoPos >= WT_FW_TARGET_MAX) m_autoDir = -1;
		if (m_autoPos <= WT_FW_TARGET_MIN) m_autoDir = 1;
	}

	// Parking: ramp the target down to MIN in 1 % steps, then switch off
	if (m_state == WT_STATE_PARKING
		&& (uint32_t)(now - m_lastParkStep) >= WT_FW_PARK_STEP_MS) {
		m_lastParkStep = now;
		if (m_target > WT_FW_TARGET_MIN) {
			float t = ceilf(m_target) - 1;
			m_target = (t < WT_FW_TARGET_MIN) ? (float)WT_FW_TARGET_MIN : t;
		} else {
			shutdown(false);
		}
	}

	// Position control loop
	if (m_powered && (uint32_t)(now - m_lastControl) >= WT_FW_CONTROL_PERIOD_MS) {
		m_lastControl = now;
		controlStep();
	}

	// Periodic telemetry (disabled when the period is 0)
	if (m_telemetryPeriod && (uint32_t)(now - m_lastTelemetry) >= m_telemetryPeriod) {
		m_lastTelemetry = now;
		sendTelemetry();
	}
}

void App::sampleSensor() {
	m_adc = m_hal.readPositionAdc();
	float p = (float)m_adc / WT_FW_ADC_FULL_SCALE * 100.0f;
	if (p > WT_FW_POSITION_CLAMP_MAX) p = WT_FW_POSITION_CLAMP_MAX;
	if (p < WT_FW_POSITION_CLAMP_MIN) p = WT_FW_POSITION_CLAMP_MIN;
	m_position = p;
}

void App::applyEncoder() {
	const int8_t steps = m_hal.takeEncoderSteps();
	if (!steps || !targetFromUser()) return;
	float t = m_target + steps * WT_FW_ENCODER_STEP_PCT;
	if (t < WT_FW_TARGET_MIN) t = WT_FW_TARGET_MIN;
	if (t > WT_FW_TARGET_MAX) t = WT_FW_TARGET_MAX;
	m_target = t;
}

void App::controlStep() {
	m_controller.update(m_position, m_target, &m_drive, &m_pwm);
	m_hal.setMotor(m_drive, m_pwm);
}

/*============================================================================
 * Operations
 *==========================================================================*/
bool App::targetFromUser() const {
	return m_state == WT_STATE_RUNNING
		&& (m_mode == WT_MODE_MANUAL || m_mode == WT_MODE_SENSOR);
}

uint8_t App::startTest(uint8_t mode) {
	if (mode < WT_MODE_MANUAL || mode > WT_MODE_SENSOR) return WT_ACK_BAD_VALUE;
	if (m_state != WT_STATE_IDLE) return WT_ACK_BAD_STATE;

	m_controller.reset();
	m_target = WT_FW_TARGET_MID;
	m_autoPos = WT_FW_TARGET_MIN;
	m_autoDir = 1;
	m_hal.takeEncoderSteps();
	const uint32_t now = m_hal.millis();
	m_lastControl = m_lastAutoStep = now;
	m_powered = true;
	setState(WT_STATE_RUNNING, mode);
	return WT_ACK_OK;
}

uint8_t App::stopTest() {
	if (m_state == WT_STATE_IDLE) return WT_ACK_OK;
	if (m_mode == WT_MODE_AUTO) {
		shutdown(true);                             /* automatic: brake at once */
	} else if (m_state == WT_STATE_RUNNING) {
		m_lastParkStep = m_hal.millis();
		setState(WT_STATE_PARKING, m_mode);         /* manual/sensor: move to the bottom */
	}
	return WT_ACK_OK;
}

uint8_t App::setTargetX10(int16_t x10) {
	if (x10 < WT_TARGET_MIN_X10 || x10 > WT_TARGET_MAX_X10) return WT_ACK_BAD_VALUE;
	if (!targetFromUser()) return WT_ACK_BAD_STATE;
	m_target = x10 / (float)WT_PCT_SCALE;
	return WT_ACK_OK;
}

uint8_t App::setGains(const Gains& g) {
	/* NaN is not equal to itself */
	if (g.kp != g.kp || g.ki != g.ki || g.kd != g.kd) return WT_ACK_BAD_VALUE;
	if (g.kp < 0 || g.ki < 0 || g.kd < 0) return WT_ACK_BAD_VALUE;
	if (isinf(g.kp) || isinf(g.ki) || isinf(g.kd)) return WT_ACK_BAD_VALUE;
	m_controller.setGains(g);
	return WT_ACK_OK;
}

uint8_t App::setTelemetryPeriod(uint16_t ms) {
	if (ms != 0 && (ms < WT_FW_TELEMETRY_MIN_MS || ms > WT_FW_TELEMETRY_MAX_MS)) return WT_ACK_BAD_VALUE;
	m_telemetryPeriod = ms;
	m_lastTelemetry = m_hal.millis();
	return WT_ACK_OK;
}

void App::shutdown(bool brake) {
	m_powered = false;
	m_pwm = 0;
	m_drive = brake ? WT_DRIVE_BRAKE : WT_DRIVE_COAST;
	m_hal.setMotor(m_drive, brake ? WT_FW_PWM_MAX : 0);
	setState(WT_STATE_IDLE, WT_MODE_NONE);
}

void App::setState(uint8_t state, uint8_t mode) {
	if (state == m_state && mode == m_mode) return;
	m_state = state;
	m_mode = mode;
	sendState();
}

int16_t App::targetX10() const {
	return (int16_t)lroundf(m_target * WT_PCT_SCALE);
}

int16_t App::positionX10() const {
	return (int16_t)lroundf(m_position * WT_PCT_SCALE);
}

uint16_t App::sensorMilliVolt() const {
	return (uint16_t)(((uint32_t)m_adc * WT_FW_ADC_VREF_MV + WT_FW_ADC_FULL_SCALE / 2) / WT_FW_ADC_FULL_SCALE);
}

/*============================================================================
 * Commands
 *==========================================================================*/
void App::dispatch(const wt_frame_t& f) {
	for (uint8_t i = 0; i < kCommandCount; ++i) {
		if (kCommands[i].type != f.type) continue;
		if (kCommands[i].length != f.len) {
			sendAck(f.type, f.seq, WT_ACK_BAD_LENGTH);
			return;
		}
		(this->*kCommands[i].handler)(f);
		return;
	}
	sendAck(f.type, f.seq, WT_ACK_UNKNOWN_CMD);
}

void App::cmdPing(const wt_frame_t& f) {
	sendAck(f.type, f.seq, WT_ACK_OK);
}

void App::cmdGetInfo(const wt_frame_t& f) {
	sendAck(f.type, f.seq, WT_ACK_OK);
	wt_info_t i;
	i.protocolVersion = WT_PROTOCOL_VERSION;
	i.fwMajor = WT_FW_VERSION_MAJOR;
	i.fwMinor = WT_FW_VERSION_MINOR;
	i.fwBuild = WT_FW_VERSION_BUILD;
	i.pwmFreqKHz = WT_FW_PWM_FREQ_KHZ;
	uint8_t p[WT_INFO_SIZE];
	sendFrame(WT_MSG_INFO, f.seq, p, wt_encode_info(&i, p));
}

void App::cmdStartTest(const wt_frame_t& f) {
	/* the ACK must be sent before the state message */
	const uint8_t mode = f.payload[0];
	if (mode < WT_MODE_MANUAL || mode > WT_MODE_SENSOR) { sendAck(f.type, f.seq, WT_ACK_BAD_VALUE); return; }
	if (m_state != WT_STATE_IDLE) { sendAck(f.type, f.seq, WT_ACK_BAD_STATE); return; }
	sendAck(f.type, f.seq, WT_ACK_OK);
	startTest(mode);
}

void App::cmdStopTest(const wt_frame_t& f) {
	sendAck(f.type, f.seq, WT_ACK_OK);
	stopTest();
}

void App::cmdSetTarget(const wt_frame_t& f) {
	int16_t x10;
	wt_decode_i16(f.payload, f.len, &x10);
	sendAck(f.type, f.seq, setTargetX10(x10));
}

void App::cmdSetPid(const wt_frame_t& f) {
	wt_pid_t p;
	wt_decode_pid(f.payload, f.len, &p);
	Gains g;
	g.kp = p.kp;
	g.ki = p.ki;
	g.kd = p.kd;
	sendAck(f.type, f.seq, setGains(g));
}

void App::cmdGetPid(const wt_frame_t& f) {
	sendAck(f.type, f.seq, WT_ACK_OK);
	wt_pid_t p;
	p.kp = gains().kp;
	p.ki = gains().ki;
	p.kd = gains().kd;
	uint8_t buf[WT_PID_SIZE];
	sendFrame(WT_MSG_PID, f.seq, buf, wt_encode_pid(&p, buf));
}

void App::cmdSetTelemetry(const wt_frame_t& f) {
	uint16_t ms;
	wt_decode_u16(f.payload, f.len, &ms);
	sendAck(f.type, f.seq, setTelemetryPeriod(ms));
}

/*============================================================================
 * Transmission
 *==========================================================================*/
void App::sendFrame(uint8_t type, uint8_t seq, const uint8_t* payload, uint8_t len) {
	uint8_t buf[WT_MAX_FRAME];
	const size_t n = wt_frame_encode(type, seq, payload, len, buf);
	if (n) m_hal.serialWrite(buf, (uint8_t)n);
}

void App::sendAck(uint8_t cmd, uint8_t seq, uint8_t status) {
	wt_ack_t a;
	a.cmd = cmd;
	a.status = status;
	uint8_t p[WT_ACK_SIZE];
	sendFrame(WT_MSG_ACK, seq, p, wt_encode_ack(&a, p));
}

void App::sendState() {
	wt_state_msg_t s;
	s.state = m_state;
	s.mode = m_mode;
	uint8_t p[WT_STATE_SIZE];
	sendFrame(WT_MSG_STATE, m_txSeq++, p, wt_encode_state(&s, p));
}

void App::sendTelemetry() {
	wt_telemetry_t t;
	t.timeMs = m_hal.millis();
	t.targetX10 = targetX10();
	t.positionX10 = positionX10();
	t.adcRaw = m_adc;
	t.sensorMilliVolt = sensorMilliVolt();
	t.pwmPercent = pwmPercent();
	t.drive = m_drive;
	t.state = m_state;
	t.mode = m_mode;
	uint8_t p[WT_TELEMETRY_SIZE];
	sendFrame(WT_MSG_TELEMETRY, m_txSeq++, p, wt_encode_telemetry(&t, p));
}

} /* namespace wtfw */
