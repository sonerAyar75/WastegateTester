/*
 * App.h - test cihazinin donanimdan bagimsiz uygulama katmani.
 *
 * Gorevleri:
 *   - seri protokol: cerceve cozme, komut tablosu, ACK / telemetri / durum mesajlari
 *   - test akisi: IDLE -> RUNNING -> (PARKING) -> IDLE, Manuel / Otomatik / Sensor
 *   - zamanlama: kontrol dongusu, otomatik supurme, park, telemetri (millis tabanli)
 *
 * Hem seri porttan gelen komutlar hem de yerel arayuz (LCD menusu) AYNI
 * fonksiyonlari (startTest, stopTest, setTargetX10 ...) kullanir; boylece cihaz
 * hangi taraftan kontrol edilirse edilsin durum tek yerde tutulur.
 *
 * Kullanim (ana dongu):
 *     App app(hal);
 *     app.begin();
 *     for (;;) {
 *         while (seri bayt var) app.onSerialByte(b);
 *         app.poll();
 *     }
 *
 * C++98 uyumlu; dinamik bellek kullanmaz.
 *
 * YENI KOMUT EKLEMEK:
 *   1. protocol/wt_protocol.h -> WT_CMD_xxx kodu
 *   2. App.h -> private bir cmdXxx(const wt_frame_t&) bildirimi
 *   3. App.cpp -> kCommands tablosuna { WT_CMD_xxx, uzunluk, &App::cmdXxx } satiri + fonksiyon
 *   4. core/Device -> PC tarafinda gonderen fonksiyon
 */

#ifndef WT_FW_APP_H_
#define WT_FW_APP_H_

#include <stdint.h>

#include "Hal.h"
#include "PositionController.h"
#include "wt_fw_config.h"
#include "../protocol/wt_protocol.h"

namespace wtfw {

class App {
public:
	explicit App(Hal& hal);

	void begin();
	void onSerialByte(uint8_t b);
	void poll();

	/*------------------------------------------------------------
	 * Islemler (seri komutlar ve yerel menu ortak kullanir)
	 * Donus: wt_ack_status_t
	 *----------------------------------------------------------*/
	uint8_t startTest(uint8_t mode);
	uint8_t stopTest();
	uint8_t setTargetX10(int16_t targetX10);
	uint8_t setGains(const Gains& g);
	uint8_t setTelemetryPeriod(uint16_t ms);

	/*------------------------------------------------------------
	 * Durum (LCD gostergesi icin)
	 *----------------------------------------------------------*/
	uint8_t  state() const          { return m_state; }
	uint8_t  mode() const           { return m_mode; }
	int16_t  targetX10() const;
	int16_t  positionX10() const;
	uint16_t adcRaw() const         { return m_adc; }
	uint16_t sensorMilliVolt() const;
	uint8_t  drive() const          { return m_drive; }
	uint8_t  pwmPercent() const     { return m_powered ? m_pwm : 0; }
	const Gains& gains() const      { return m_controller.gains(); }
	bool     targetFromUser() const;	/* manuel / sensor calisiyor mu */

	/* Iletisim istatistigi */
	uint16_t rxCrcErrors() const    { return m_parser.crcErrors; }

private:
	/* Komut tablosu */
	typedef void (App::*CommandHandler)(const wt_frame_t& f);
	struct CommandEntry {
		uint8_t        type;
		uint8_t        length;      /* beklenen payload uzunlugu */
		CommandHandler handler;
	};
	static const CommandEntry kCommands[];
	static const uint8_t      kCommandCount;

	void dispatch(const wt_frame_t& f);

	void cmdPing(const wt_frame_t& f);
	void cmdGetInfo(const wt_frame_t& f);
	void cmdStartTest(const wt_frame_t& f);
	void cmdStopTest(const wt_frame_t& f);
	void cmdSetTarget(const wt_frame_t& f);
	void cmdSetPid(const wt_frame_t& f);
	void cmdGetPid(const wt_frame_t& f);
	void cmdSetTelemetry(const wt_frame_t& f);

	/* Gonderme */
	void sendFrame(uint8_t type, uint8_t seq, const uint8_t* payload, uint8_t len);
	void sendAck(uint8_t cmd, uint8_t seq, uint8_t status);
	void sendState();
	void sendTelemetry();

	/* Akis */
	void setState(uint8_t state, uint8_t mode);
	void shutdown(bool brake);
	void sampleSensor();
	void controlStep();
	void applyEncoder();

	Hal&                m_hal;
	wt_parser_t         m_parser;
	uint8_t             m_txSeq;
	PositionController  m_controller;

	uint8_t  m_state;
	uint8_t  m_mode;
	float    m_target;      /* % */
	int16_t  m_autoPos;
	int8_t   m_autoDir;
	bool     m_powered;
	uint8_t  m_drive;
	uint8_t  m_pwm;

	uint16_t m_adc;
	float    m_position;    /* % (sinirlanmis) */

	uint16_t m_telemetryPeriod;
	uint32_t m_lastControl;
	uint32_t m_lastAutoStep;
	uint32_t m_lastParkStep;
	uint32_t m_lastTelemetry;
};

} /* namespace wtfw */

#endif /* WT_FW_APP_H_ */
