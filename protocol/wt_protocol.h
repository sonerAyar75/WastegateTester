/*
 * wt_protocol.h
 *
 * Wastegate & Sensor Test Cihazi - seri haberlesme protokolu.
 *
 * Bu dosya ve wt_protocol.c HEM AVR firmware'inde HEM de PC/Qt core'unda
 * ayni sekilde kullanilir. Bu yuzden:
 *   - saf C99 (C++ icinden de derlenir)
 *   - dinamik bellek yok, platforma ozel kod yok
 *   - cok baytli alanlar her zaman little-endian, elle paketlenir
 *     (struct'lar dogrudan hatta yazilmaz; derleyici hizalamasindan bagimsiz)
 *
 * Cerceve (frame):
 *
 *   +------+-----+------+-----+-------------+--------+--------+
 *   | SOF  | LEN | TYPE | SEQ | PAYLOAD ... | CRC_LO | CRC_HI |
 *   | 0xA5 |  n  |      |     |   n bayt    |        |        |
 *   +------+-----+------+-----+-------------+--------+--------+
 *
 *   LEN  : payload uzunlugu (0..WT_MAX_PAYLOAD)
 *   TYPE : mesaj tipi (WT_CMD_* host->cihaz, WT_MSG_* cihaz->host)
 *   SEQ  : sira numarasi. Cihaz, bir komuta verdigi ACK'te komutun SEQ'ini aynen dondurur.
 *   CRC  : CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF), LEN..PAYLOAD sonu uzerinden
 */

#ifndef WT_PROTOCOL_H_
#define WT_PROTOCOL_H_

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*----------------------------------------------------------------------------
 * Sabitler
 *--------------------------------------------------------------------------*/
#define WT_PROTOCOL_VERSION		1

#define WT_SOF					0xA5
#define WT_MAX_PAYLOAD			32
#define WT_HEADER_SIZE			4		/* SOF LEN TYPE SEQ */
#define WT_CRC_SIZE				2
#define WT_MAX_FRAME			(WT_HEADER_SIZE + WT_MAX_PAYLOAD + WT_CRC_SIZE)

#define WT_DEFAULT_BAUD			115200UL

/* Yuzde degerleri x10 olarak tasinir: 57.5 % -> 575 */
#define WT_PCT_SCALE			10
#define WT_TARGET_MIN_X10		200		/* %20.0 (ENCODER_MIN) */
#define WT_TARGET_MAX_X10		950		/* %95.0 (ENCODER_MAX) */

/*----------------------------------------------------------------------------
 * Mesaj tipleri
 *--------------------------------------------------------------------------*/
/* Host -> Cihaz (komutlar). Her komuta WT_MSG_ACK ile cevap verilir. */
#define WT_CMD_PING				0x01	/* payload yok            -> ACK              */
#define WT_CMD_GET_INFO			0x02	/* payload yok            -> ACK + WT_MSG_INFO */
#define WT_CMD_START_TEST		0x10	/* u8 mode (wt_mode_t)    -> ACK + WT_MSG_STATE */
#define WT_CMD_STOP_TEST		0x11	/* payload yok            -> ACK + WT_MSG_STATE */
#define WT_CMD_SET_TARGET		0x12	/* i16 target_x10         -> ACK              */
#define WT_CMD_SET_PID			0x13	/* f32 kp, f32 ki, f32 kd -> ACK              */
#define WT_CMD_GET_PID			0x14	/* payload yok            -> ACK + WT_MSG_PID  */
#define WT_CMD_SET_TELEMETRY	0x15	/* u16 period_ms (0=kapali) -> ACK            */

/* Cihaz -> Host */
#define WT_MSG_ACK				0x80	/* u8 cmd, u8 status                          */
#define WT_MSG_INFO				0x81	/* bkz. wt_info_t                             */
#define WT_MSG_TELEMETRY		0x82	/* bkz. wt_telemetry_t (periyodik)            */
#define WT_MSG_STATE			0x83	/* u8 state, u8 mode (durum degisince)        */
#define WT_MSG_PID				0x84	/* f32 kp, f32 ki, f32 kd                     */
#define WT_MSG_ERROR			0x85	/* u8 code (bkz. wt_error_t)                  */

/*----------------------------------------------------------------------------
 * Enum'lar (hatta u8 olarak gider)
 *--------------------------------------------------------------------------*/
typedef enum {
	WT_MODE_NONE	= 0,
	WT_MODE_MANUAL	= 1,	/* hedef: host (SET_TARGET) veya encoder */
	WT_MODE_AUTO	= 2,	/* hedef: cihaz MIN<->MAX supurur        */
	WT_MODE_SENSOR	= 3		/* manuel gibi, sensor voltaji izlenir    */
} wt_mode_t;

typedef enum {
	WT_STATE_IDLE		= 0,
	WT_STATE_RUNNING	= 1,
	WT_STATE_PARKING	= 2,	/* durdurma: motor en alt konuma iniyor */
	WT_STATE_FAULT		= 3
} wt_state_t;

typedef enum {
	WT_DRIVE_COAST	= 0,	/* EN LOW, motor serbest           */
	WT_DRIVE_CW		= 1,	/* pozisyon artar                  */
	WT_DRIVE_CCW	= 2,	/* pozisyon azalir                 */
	WT_DRIVE_BRAKE	= 3		/* IN'ler ayni, EN HIGH (fren)     */
} wt_drive_t;

typedef enum {
	WT_ACK_OK			= 0,
	WT_ACK_UNKNOWN_CMD	= 1,
	WT_ACK_BAD_LENGTH	= 2,
	WT_ACK_BAD_STATE	= 3,	/* ornek: test calisirken START_TEST */
	WT_ACK_BAD_VALUE	= 4
} wt_ack_status_t;

typedef enum {
	WT_ERR_NONE				= 0,
	WT_ERR_SENSOR_RANGE		= 1,	/* sensor beklenen araligin disinda */
	WT_ERR_TRACKING			= 2,	/* hedef uzun sure yakalanamadi      */
	WT_ERR_RX_OVERFLOW		= 3
} wt_error_t;

/*----------------------------------------------------------------------------
 * Mesaj icerikleri (bellekteki hali; hatta elle paketlenir)
 *--------------------------------------------------------------------------*/
typedef struct {
	uint8_t		cmd;
	uint8_t		status;		/* wt_ack_status_t */
} wt_ack_t;
#define WT_ACK_SIZE			2

typedef struct {
	uint8_t		protocolVersion;
	uint8_t		fwMajor;
	uint8_t		fwMinor;
	uint16_t	fwBuild;
	uint8_t		pwmFreqKHz;
} wt_info_t;
#define WT_INFO_SIZE		6

typedef struct {
	uint32_t	timeMs;			/* cihaz zamani                         */
	int16_t		targetX10;		/* hedef  %, x10                        */
	int16_t		positionX10;	/* olculen pozisyon %, x10              */
	uint16_t	adcRaw;			/* 0..1023                              */
	uint16_t	sensorMilliVolt;/* 0..5000                              */
	uint8_t		pwmPercent;		/* 0..100                               */
	uint8_t		drive;			/* wt_drive_t                           */
	uint8_t		state;			/* wt_state_t                           */
	uint8_t		mode;			/* wt_mode_t                            */
} wt_telemetry_t;
#define WT_TELEMETRY_SIZE	16

typedef struct {
	uint8_t		state;
	uint8_t		mode;
} wt_state_msg_t;
#define WT_STATE_SIZE		2

typedef struct {
	float		kp;
	float		ki;
	float		kd;
} wt_pid_t;
#define WT_PID_SIZE			12

/*----------------------------------------------------------------------------
 * CRC
 *--------------------------------------------------------------------------*/
uint16_t wt_crc16_update(uint16_t crc, uint8_t data);
uint16_t wt_crc16(const uint8_t* data, size_t len);

/*----------------------------------------------------------------------------
 * Cerceve olusturma
 * out en az WT_MAX_FRAME bayt olmali. Donus: yazilan bayt sayisi, hata: 0
 *--------------------------------------------------------------------------*/
size_t wt_frame_encode(uint8_t type, uint8_t seq,
					   const uint8_t* payload, uint8_t len,
					   uint8_t* out);

/*----------------------------------------------------------------------------
 * Akan veri cozucu (parser) - bayt bayt beslenir, kesme icinde de kullanilabilir.
 * Bozuk CRC / gecersiz uzunlukta kendini toparlar (SOF'u yeniden arar).
 *--------------------------------------------------------------------------*/
typedef struct {
	uint8_t		type;
	uint8_t		seq;
	uint8_t		len;
	uint8_t		payload[WT_MAX_PAYLOAD];
} wt_frame_t;

typedef struct {
	uint8_t		state;
	uint8_t		index;
	uint16_t	crc;
	uint8_t		crcLo;
	wt_frame_t	frame;
	/* istatistik */
	uint16_t	crcErrors;
	uint16_t	lengthErrors;
} wt_parser_t;

void wt_parser_init(wt_parser_t* p);

/* 1 donerse p->frame icinde gecerli bir cerceve hazirdir. */
int wt_parser_feed(wt_parser_t* p, uint8_t byte);

/*----------------------------------------------------------------------------
 * Payload kodlama / cozme
 * encode: yazilan bayt sayisi.  decode: 1 = basarili, 0 = uzunluk hatali
 *--------------------------------------------------------------------------*/
uint8_t wt_encode_ack(const wt_ack_t* m, uint8_t* out);
int     wt_decode_ack(const uint8_t* in, uint8_t len, wt_ack_t* m);

uint8_t wt_encode_info(const wt_info_t* m, uint8_t* out);
int     wt_decode_info(const uint8_t* in, uint8_t len, wt_info_t* m);

uint8_t wt_encode_telemetry(const wt_telemetry_t* m, uint8_t* out);
int     wt_decode_telemetry(const uint8_t* in, uint8_t len, wt_telemetry_t* m);

uint8_t wt_encode_state(const wt_state_msg_t* m, uint8_t* out);
int     wt_decode_state(const uint8_t* in, uint8_t len, wt_state_msg_t* m);

uint8_t wt_encode_pid(const wt_pid_t* m, uint8_t* out);
int     wt_decode_pid(const uint8_t* in, uint8_t len, wt_pid_t* m);

uint8_t wt_encode_i16(int16_t v, uint8_t* out);
int     wt_decode_i16(const uint8_t* in, uint8_t len, int16_t* v);

uint8_t wt_encode_u16(uint16_t v, uint8_t* out);
int     wt_decode_u16(const uint8_t* in, uint8_t len, uint16_t* v);

#ifdef __cplusplus
}
#endif

#endif /* WT_PROTOCOL_H_ */
