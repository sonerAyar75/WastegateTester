/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file    wt_protocol.h
 * @brief   Serial communication protocol of the Wastegate & Sensor Tester.
 * @ingroup protocol
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * This header and wt_protocol.c are compiled unchanged into both the AVR
 * firmware and the PC/Qt core library. They are therefore written so that:
 *  - they are plain C99 (and also compile as C++),
 *  - they use no dynamic memory and no platform-specific code,
 *  - every multi-byte field is serialized explicitly as little-endian.
 *    Structures are never written to the wire directly, so the encoding does
 *    not depend on compiler alignment or padding.
 *
 * @par Frame layout
 * @verbatim
   +------+-----+------+-----+-------------+--------+--------+
   | SOF  | LEN | TYPE | SEQ | PAYLOAD ... | CRC_LO | CRC_HI |
   | 0xA5 |  n  |      |     |   n bytes   |        |        |
   +------+-----+------+-----+-------------+--------+--------+
   @endverbatim
 *
 *  - @b LEN  : payload length (0 .. #WT_MAX_PAYLOAD).
 *  - @b TYPE : message type (@c WT_CMD_* host to device, @c WT_MSG_* device to host).
 *  - @b SEQ  : sequence number. In the ACK for a command the device echoes the
 *              command's SEQ unchanged.
 *  - @b CRC  : CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF) over LEN up to the
 *              end of PAYLOAD, transmitted low byte first.
 *
 * See docs/PROTOKOL.md for the full message reference.
 */

#ifndef WT_PROTOCOL_H_
#define WT_PROTOCOL_H_

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @name Protocol constants
 * @{
 */
#define WT_PROTOCOL_VERSION		1			/**< Protocol version reported in #wt_info_t. */

#define WT_SOF					0xA5		/**< Start-of-frame marker byte. */
#define WT_MAX_PAYLOAD			32			/**< Maximum payload length in bytes. */
#define WT_HEADER_SIZE			4			/**< Header size in bytes: SOF, LEN, TYPE, SEQ. */
#define WT_CRC_SIZE				2			/**< Size of the trailing CRC in bytes. */
#define WT_MAX_FRAME			(WT_HEADER_SIZE + WT_MAX_PAYLOAD + WT_CRC_SIZE)	/**< Largest possible encoded frame in bytes. */

#define WT_DEFAULT_BAUD			115200UL	/**< Default UART baud rate. */
/** @} */

/**
 * @name Percentage scaling
 * Percentages are transported as fixed-point values multiplied by ten,
 * e.g. 57.5 % is sent as 575.
 * @{
 */
#define WT_PCT_SCALE			10			/**< Fixed-point scale factor for percentages. */
#define WT_TARGET_MIN_X10		200			/**< Lowest allowed target: 20.0 % (encoder minimum). */
#define WT_TARGET_MAX_X10		950			/**< Highest allowed target: 95.0 % (encoder maximum). */
/** @} */

/**
 * @name Commands (host to device)
 * Every command is answered with a #WT_MSG_ACK frame carrying the same SEQ.
 * @{
 */
#define WT_CMD_PING				0x01	/**< No payload. Reply: ACK. */
#define WT_CMD_GET_INFO			0x02	/**< No payload. Reply: ACK + #WT_MSG_INFO. */
#define WT_CMD_START_TEST		0x10	/**< Payload: u8 mode (#wt_mode_t). Reply: ACK + #WT_MSG_STATE. */
#define WT_CMD_STOP_TEST		0x11	/**< No payload. Reply: ACK + #WT_MSG_STATE. */
#define WT_CMD_SET_TARGET		0x12	/**< Payload: i16 target_x10. Reply: ACK. */
#define WT_CMD_SET_PID			0x13	/**< Payload: f32 kp, f32 ki, f32 kd. Reply: ACK. */
#define WT_CMD_GET_PID			0x14	/**< No payload. Reply: ACK + #WT_MSG_PID. */
#define WT_CMD_SET_TELEMETRY	0x15	/**< Payload: u16 period_ms (0 = off). Reply: ACK. */
/** @} */

/**
 * @name Messages (device to host)
 * @{
 */
#define WT_MSG_ACK				0x80	/**< Payload: u8 cmd, u8 status (#wt_ack_t). */
#define WT_MSG_INFO				0x81	/**< Payload: #wt_info_t. */
#define WT_MSG_TELEMETRY		0x82	/**< Payload: #wt_telemetry_t (sent periodically). */
#define WT_MSG_STATE			0x83	/**< Payload: u8 state, u8 mode (sent on every state change). */
#define WT_MSG_PID				0x84	/**< Payload: f32 kp, f32 ki, f32 kd (#wt_pid_t). */
#define WT_MSG_ERROR			0x85	/**< Payload: u8 code (#wt_error_t). */
/** @} */

/*----------------------------------------------------------------------------
 * Enumerations (transmitted as u8)
 *--------------------------------------------------------------------------*/

/** @brief Test mode requested with #WT_CMD_START_TEST. */
typedef enum {
	WT_MODE_NONE	= 0,	/**< No test selected. */
	WT_MODE_MANUAL	= 1,	/**< Target comes from the host (SET_TARGET) or the encoder. */
	WT_MODE_AUTO	= 2,	/**< The device sweeps the target between MIN and MAX. */
	WT_MODE_SENSOR	= 3		/**< Like manual; the sensor voltage is monitored. */
} wt_mode_t;

/** @brief Operating state of the device. */
typedef enum {
	WT_STATE_IDLE		= 0,	/**< No test running, motor released. */
	WT_STATE_RUNNING	= 1,	/**< Test running, position loop active. */
	WT_STATE_PARKING	= 2,	/**< Stopping: the motor is driven to the lowest position. */
	WT_STATE_FAULT		= 3		/**< A fault was detected; see #wt_error_t. */
} wt_state_t;

/** @brief H-bridge drive state reported in telemetry. */
typedef enum {
	WT_DRIVE_COAST	= 0,	/**< EN low, motor free-wheels. */
	WT_DRIVE_CW		= 1,	/**< Clockwise: position increases. */
	WT_DRIVE_CCW	= 2,	/**< Counter-clockwise: position decreases. */
	WT_DRIVE_BRAKE	= 3		/**< Both IN pins equal with EN high (active brake). */
} wt_drive_t;

/** @brief Result code carried in an ACK. */
typedef enum {
	WT_ACK_OK			= 0,	/**< Command accepted. */
	WT_ACK_UNKNOWN_CMD	= 1,	/**< Unknown command type. */
	WT_ACK_BAD_LENGTH	= 2,	/**< Payload length does not match the command. */
	WT_ACK_BAD_STATE	= 3,	/**< Not allowed in the current state, e.g. START_TEST while a test is running. */
	WT_ACK_BAD_VALUE	= 4		/**< A payload value is out of range. */
} wt_ack_status_t;

/** @brief Fault code carried in #WT_MSG_ERROR. */
typedef enum {
	WT_ERR_NONE				= 0,	/**< No error. */
	WT_ERR_SENSOR_RANGE		= 1,	/**< Sensor reading is outside the expected range. */
	WT_ERR_TRACKING			= 2,	/**< The target could not be reached for too long. */
	WT_ERR_RX_OVERFLOW		= 3		/**< The receive buffer overflowed. */
} wt_error_t;

/*----------------------------------------------------------------------------
 * Message contents (in-memory form; serialized field by field)
 *--------------------------------------------------------------------------*/

/** @brief Payload of #WT_MSG_ACK. */
typedef struct {
	uint8_t		cmd;		/**< Type of the acknowledged command. */
	uint8_t		status;		/**< Result, see #wt_ack_status_t. */
} wt_ack_t;
#define WT_ACK_SIZE			2	/**< Encoded size of #wt_ack_t in bytes. */

/** @brief Payload of #WT_MSG_INFO: device identification. */
typedef struct {
	uint8_t		protocolVersion;	/**< #WT_PROTOCOL_VERSION implemented by the device. */
	uint8_t		fwMajor;			/**< Firmware major version. */
	uint8_t		fwMinor;			/**< Firmware minor version. */
	uint16_t	fwBuild;			/**< Firmware build number. */
	uint8_t		pwmFreqKHz;			/**< Motor PWM frequency in kHz. */
} wt_info_t;
#define WT_INFO_SIZE		6	/**< Encoded size of #wt_info_t in bytes. */

/** @brief Payload of #WT_MSG_TELEMETRY: one periodic measurement sample. */
typedef struct {
	uint32_t	timeMs;			/**< Device time stamp in milliseconds. */
	int16_t		targetX10;		/**< Target position in percent x10. */
	int16_t		positionX10;	/**< Measured position in percent x10. */
	uint16_t	adcRaw;			/**< Raw position ADC value, 0..1023. */
	uint16_t	sensorMilliVolt;/**< Position sensor voltage in mV, 0..5000. */
	uint8_t		pwmPercent;		/**< Motor PWM duty cycle in percent, 0..100. */
	uint8_t		drive;			/**< Drive state, see #wt_drive_t. */
	uint8_t		state;			/**< Device state, see #wt_state_t. */
	uint8_t		mode;			/**< Test mode, see #wt_mode_t. */
} wt_telemetry_t;
#define WT_TELEMETRY_SIZE	16	/**< Encoded size of #wt_telemetry_t in bytes. */

/** @brief Payload of #WT_MSG_STATE. */
typedef struct {
	uint8_t		state;	/**< New state, see #wt_state_t. */
	uint8_t		mode;	/**< Active mode, see #wt_mode_t. */
} wt_state_msg_t;
#define WT_STATE_SIZE		2	/**< Encoded size of #wt_state_msg_t in bytes. */

/** @brief PID gains, payload of #WT_CMD_SET_PID and #WT_MSG_PID. */
typedef struct {
	float		kp;		/**< Proportional gain. */
	float		ki;		/**< Integral gain. */
	float		kd;		/**< Derivative gain. */
} wt_pid_t;
#define WT_PID_SIZE			12	/**< Encoded size of #wt_pid_t in bytes. */

/*----------------------------------------------------------------------------
 * CRC
 *--------------------------------------------------------------------------*/

/**
 * @brief  Feed one byte into a running CRC-16/CCITT-FALSE computation.
 * @param  crc   Current CRC value (start with 0xFFFF).
 * @param  data  Next data byte.
 * @return Updated CRC value.
 */
uint16_t wt_crc16_update(uint16_t crc, uint8_t data);

/**
 * @brief  Compute the CRC-16/CCITT-FALSE of a buffer.
 * @param  data  Data to check.
 * @param  len   Number of bytes in @p data.
 * @return CRC value (initial value 0xFFFF, polynomial 0x1021, no final XOR).
 */
uint16_t wt_crc16(const uint8_t* data, size_t len);

/*----------------------------------------------------------------------------
 * Frame encoding
 *--------------------------------------------------------------------------*/

/**
 * @brief  Build a complete frame (header, payload and CRC).
 * @param  type     Message type (@c WT_CMD_* or @c WT_MSG_*).
 * @param  seq      Sequence number.
 * @param  payload  Payload bytes; may be NULL when @p len is 0.
 * @param  len      Payload length, at most #WT_MAX_PAYLOAD.
 * @param  out      Output buffer of at least #WT_MAX_FRAME bytes.
 * @return Number of bytes written to @p out, or 0 if @p len is too large.
 */
size_t wt_frame_encode(uint8_t type, uint8_t seq,
					   const uint8_t* payload, uint8_t len,
					   uint8_t* out);

/*----------------------------------------------------------------------------
 * Streaming parser
 *--------------------------------------------------------------------------*/

/** @brief A decoded frame. */
typedef struct {
	uint8_t		type;						/**< Message type. */
	uint8_t		seq;						/**< Sequence number. */
	uint8_t		len;						/**< Payload length. */
	uint8_t		payload[WT_MAX_PAYLOAD];	/**< Payload bytes. */
} wt_frame_t;

/**
 * @brief Byte-oriented frame parser state.
 *
 * The parser is fed one byte at a time and is safe to use from an interrupt
 * handler. After a CRC error or an invalid length it resynchronizes by
 * searching for the next #WT_SOF byte.
 */
typedef struct {
	uint8_t		state;			/**< Internal state machine state. */
	uint8_t		index;			/**< Write index into the payload. */
	uint16_t	crc;			/**< CRC accumulated so far. */
	uint8_t		crcLo;			/**< Received low byte of the CRC. */
	wt_frame_t	frame;			/**< Frame being received / last complete frame. */
	/* statistics */
	uint16_t	crcErrors;		/**< Number of frames dropped because of a CRC mismatch. */
	uint16_t	lengthErrors;	/**< Number of frames dropped because LEN exceeded #WT_MAX_PAYLOAD. */
} wt_parser_t;

/**
 * @brief Reset a parser to its initial state and clear its statistics.
 * @param p Parser to initialize.
 */
void wt_parser_init(wt_parser_t* p);

/**
 * @brief  Feed one received byte into the parser.
 * @param  p     Parser state.
 * @param  byte  Received byte.
 * @return 1 when a complete frame with a valid CRC is available in
 *         @c p->frame, otherwise 0.
 */
int wt_parser_feed(wt_parser_t* p, uint8_t byte);

/*----------------------------------------------------------------------------
 * Payload encoding / decoding
 *--------------------------------------------------------------------------*/

/**
 * @name Payload encoding and decoding
 * Encoders write the little-endian wire form to @p out and return the number
 * of bytes written. Decoders return 1 on success and 0 if @p len does not
 * match the expected payload size.
 * @{
 */
uint8_t wt_encode_ack(const wt_ack_t* m, uint8_t* out);					/**< Encode an ACK payload. */
int     wt_decode_ack(const uint8_t* in, uint8_t len, wt_ack_t* m);		/**< Decode an ACK payload. */

uint8_t wt_encode_info(const wt_info_t* m, uint8_t* out);					/**< Encode an INFO payload. */
int     wt_decode_info(const uint8_t* in, uint8_t len, wt_info_t* m);	/**< Decode an INFO payload. */

uint8_t wt_encode_telemetry(const wt_telemetry_t* m, uint8_t* out);					/**< Encode a TELEMETRY payload. */
int     wt_decode_telemetry(const uint8_t* in, uint8_t len, wt_telemetry_t* m);	/**< Decode a TELEMETRY payload. */

uint8_t wt_encode_state(const wt_state_msg_t* m, uint8_t* out);					/**< Encode a STATE payload. */
int     wt_decode_state(const uint8_t* in, uint8_t len, wt_state_msg_t* m);	/**< Decode a STATE payload. */

uint8_t wt_encode_pid(const wt_pid_t* m, uint8_t* out);					/**< Encode a PID payload. */
int     wt_decode_pid(const uint8_t* in, uint8_t len, wt_pid_t* m);	/**< Decode a PID payload. */

uint8_t wt_encode_i16(int16_t v, uint8_t* out);							/**< Encode a signed 16-bit value. */
int     wt_decode_i16(const uint8_t* in, uint8_t len, int16_t* v);		/**< Decode a signed 16-bit value. */

uint8_t wt_encode_u16(uint16_t v, uint8_t* out);						/**< Encode an unsigned 16-bit value. */
int     wt_decode_u16(const uint8_t* in, uint8_t len, uint16_t* v);	/**< Decode an unsigned 16-bit value. */
/** @} */

#ifdef __cplusplus
}
#endif

#endif /* WT_PROTOCOL_H_ */
