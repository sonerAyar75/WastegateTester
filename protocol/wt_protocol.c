/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file    wt_protocol.c
 * @brief   Implementation of the serial protocol (CRC, framing, parser, payloads).
 * @ingroup protocol
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * Shared by the firmware and the PC core. See wt_protocol.h for the frame
 * format and the public API.
 */

#include "wt_protocol.h"
#include <string.h>

/*----------------------------------------------------------------------------
 * Little-endian helpers
 *--------------------------------------------------------------------------*/

/** @brief Store @p v at @p p as little-endian u16. */
static void put_u16(uint8_t* p, uint16_t v) {
	p[0] = (uint8_t)(v & 0xFF);
	p[1] = (uint8_t)(v >> 8);
}

/** @brief Read a little-endian u16 from @p p. */
static uint16_t get_u16(const uint8_t* p) {
	return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

/** @brief Store @p v at @p p as little-endian u32. */
static void put_u32(uint8_t* p, uint32_t v) {
	p[0] = (uint8_t)(v);
	p[1] = (uint8_t)(v >> 8);
	p[2] = (uint8_t)(v >> 16);
	p[3] = (uint8_t)(v >> 24);
}

/** @brief Read a little-endian u32 from @p p. */
static uint32_t get_u32(const uint8_t* p) {
	return (uint32_t)p[0]
		| ((uint32_t)p[1] << 8)
		| ((uint32_t)p[2] << 16)
		| ((uint32_t)p[3] << 24);
}

/**
 * @brief Store a float at @p p.
 *
 * Floats are IEEE-754 binary32 on AVR, x86 and ARM alike, so the bit pattern
 * is copied into a u32 and transmitted little-endian.
 */
static void put_f32(uint8_t* p, float v) {
	uint32_t u;
	memcpy(&u, &v, 4);
	put_u32(p, u);
}

/** @brief Read a float stored by put_f32(). */
static float get_f32(const uint8_t* p) {
	uint32_t u = get_u32(p);
	float v;
	memcpy(&v, &u, 4);
	return v;
}

/*----------------------------------------------------------------------------
 * CRC-16/CCITT-FALSE
 *--------------------------------------------------------------------------*/
uint16_t wt_crc16_update(uint16_t crc, uint8_t data) {
	uint8_t i;
	crc ^= (uint16_t)data << 8;
	for (i = 0; i < 8; i++) {
		if (crc & 0x8000) crc = (uint16_t)((crc << 1) ^ 0x1021);
		else              crc = (uint16_t)(crc << 1);
	}
	return crc;
}

uint16_t wt_crc16(const uint8_t* data, size_t len) {
	uint16_t crc = 0xFFFF;
	size_t i;
	for (i = 0; i < len; i++) crc = wt_crc16_update(crc, data[i]);
	return crc;
}

/*----------------------------------------------------------------------------
 * Framing
 *--------------------------------------------------------------------------*/
size_t wt_frame_encode(uint8_t type, uint8_t seq,
					   const uint8_t* payload, uint8_t len,
					   uint8_t* out) {
	uint16_t crc;
	if (len > WT_MAX_PAYLOAD) return 0;

	out[0] = WT_SOF;
	out[1] = len;
	out[2] = type;
	out[3] = seq;
	if (len) memcpy(&out[WT_HEADER_SIZE], payload, len);

	crc = wt_crc16(&out[1], (size_t)(WT_HEADER_SIZE - 1 + len));
	put_u16(&out[WT_HEADER_SIZE + len], crc);

	return (size_t)(WT_HEADER_SIZE + len + WT_CRC_SIZE);
}

/** @brief Parser state machine states (stored in wt_parser_t::state). */
enum {
	PS_SOF = 0,		/**< Waiting for the SOF byte. */
	PS_LEN,		/**< Expecting LEN. */
	PS_TYPE,		/**< Expecting TYPE. */
	PS_SEQ,		/**< Expecting SEQ. */
	PS_PAYLOAD,		/**< Receiving payload bytes. */
	PS_CRC_LO,		/**< Expecting the CRC low byte. */
	PS_CRC_HI		/**< Expecting the CRC high byte. */
};

void wt_parser_init(wt_parser_t* p) {
	memset(p, 0, sizeof(*p));
	p->state = PS_SOF;
}

int wt_parser_feed(wt_parser_t* p, uint8_t b) {
	switch (p->state) {
	case PS_SOF:
		if (b == WT_SOF) {
			p->crc = 0xFFFF;
			p->state = PS_LEN;
		}
		break;

	case PS_LEN:
		if (b > WT_MAX_PAYLOAD) {
			p->lengthErrors++;
			/* this byte might be the start of a new frame */
			p->state = PS_SOF;
			if (b == WT_SOF) { p->crc = 0xFFFF; p->state = PS_LEN; }
			break;
		}
		p->frame.len = b;
		p->crc = wt_crc16_update(p->crc, b);
		p->state = PS_TYPE;
		break;

	case PS_TYPE:
		p->frame.type = b;
		p->crc = wt_crc16_update(p->crc, b);
		p->state = PS_SEQ;
		break;

	case PS_SEQ:
		p->frame.seq = b;
		p->crc = wt_crc16_update(p->crc, b);
		p->index = 0;
		p->state = p->frame.len ? PS_PAYLOAD : PS_CRC_LO;
		break;

	case PS_PAYLOAD:
		p->frame.payload[p->index++] = b;
		p->crc = wt_crc16_update(p->crc, b);
		if (p->index >= p->frame.len) p->state = PS_CRC_LO;
		break;

	case PS_CRC_LO:
		p->crcLo = b;
		p->state = PS_CRC_HI;
		break;

	case PS_CRC_HI:
		p->state = PS_SOF;
		if ((uint16_t)(p->crcLo | ((uint16_t)b << 8)) == p->crc) {
			return 1;
		}
		p->crcErrors++;
		break;

	default:
		p->state = PS_SOF;
		break;
	}
	return 0;
}

/*----------------------------------------------------------------------------
 * Payloads
 *--------------------------------------------------------------------------*/
uint8_t wt_encode_ack(const wt_ack_t* m, uint8_t* out) {
	out[0] = m->cmd;
	out[1] = m->status;
	return WT_ACK_SIZE;
}

int wt_decode_ack(const uint8_t* in, uint8_t len, wt_ack_t* m) {
	if (len != WT_ACK_SIZE) return 0;
	m->cmd = in[0];
	m->status = in[1];
	return 1;
}

uint8_t wt_encode_info(const wt_info_t* m, uint8_t* out) {
	out[0] = m->protocolVersion;
	out[1] = m->fwMajor;
	out[2] = m->fwMinor;
	put_u16(&out[3], m->fwBuild);
	out[5] = m->pwmFreqKHz;
	return WT_INFO_SIZE;
}

int wt_decode_info(const uint8_t* in, uint8_t len, wt_info_t* m) {
	if (len != WT_INFO_SIZE) return 0;
	m->protocolVersion = in[0];
	m->fwMajor = in[1];
	m->fwMinor = in[2];
	m->fwBuild = get_u16(&in[3]);
	m->pwmFreqKHz = in[5];
	return 1;
}

uint8_t wt_encode_telemetry(const wt_telemetry_t* m, uint8_t* out) {
	put_u32(&out[0], m->timeMs);
	put_u16(&out[4], (uint16_t)m->targetX10);
	put_u16(&out[6], (uint16_t)m->positionX10);
	put_u16(&out[8], m->adcRaw);
	put_u16(&out[10], m->sensorMilliVolt);
	out[12] = m->pwmPercent;
	out[13] = m->drive;
	out[14] = m->state;
	out[15] = m->mode;
	return WT_TELEMETRY_SIZE;
}

int wt_decode_telemetry(const uint8_t* in, uint8_t len, wt_telemetry_t* m) {
	if (len != WT_TELEMETRY_SIZE) return 0;
	m->timeMs = get_u32(&in[0]);
	m->targetX10 = (int16_t)get_u16(&in[4]);
	m->positionX10 = (int16_t)get_u16(&in[6]);
	m->adcRaw = get_u16(&in[8]);
	m->sensorMilliVolt = get_u16(&in[10]);
	m->pwmPercent = in[12];
	m->drive = in[13];
	m->state = in[14];
	m->mode = in[15];
	return 1;
}

uint8_t wt_encode_state(const wt_state_msg_t* m, uint8_t* out) {
	out[0] = m->state;
	out[1] = m->mode;
	return WT_STATE_SIZE;
}

int wt_decode_state(const uint8_t* in, uint8_t len, wt_state_msg_t* m) {
	if (len != WT_STATE_SIZE) return 0;
	m->state = in[0];
	m->mode = in[1];
	return 1;
}

uint8_t wt_encode_pid(const wt_pid_t* m, uint8_t* out) {
	put_f32(&out[0], m->kp);
	put_f32(&out[4], m->ki);
	put_f32(&out[8], m->kd);
	return WT_PID_SIZE;
}

int wt_decode_pid(const uint8_t* in, uint8_t len, wt_pid_t* m) {
	if (len != WT_PID_SIZE) return 0;
	m->kp = get_f32(&in[0]);
	m->ki = get_f32(&in[4]);
	m->kd = get_f32(&in[8]);
	return 1;
}

uint8_t wt_encode_i16(int16_t v, uint8_t* out) {
	put_u16(out, (uint16_t)v);
	return 2;
}

int wt_decode_i16(const uint8_t* in, uint8_t len, int16_t* v) {
	if (len != 2) return 0;
	*v = (int16_t)get_u16(in);
	return 1;
}

uint8_t wt_encode_u16(uint16_t v, uint8_t* out) {
	put_u16(out, v);
	return 2;
}

int wt_decode_u16(const uint8_t* in, uint8_t len, uint16_t* v) {
	if (len != 2) return 0;
	*v = get_u16(in);
	return 1;
}
