/*
 * wt_fw_config.h - firmware uygulama katmaninin ayarlari.
 *
 * Bu dosya hem AVR firmware'inde hem de PC simulatorunde ayni sekilde kullanilir.
 * Bir davranisi degistirmek icin once buraya bakin.
 */

#ifndef WT_FW_CONFIG_H_
#define WT_FW_CONFIG_H_

/* Firmware surumu (WT_MSG_INFO ile PC'ye bildirilir) */
#define WT_FW_VERSION_MAJOR		2
#define WT_FW_VERSION_MINOR		0
#define WT_FW_VERSION_BUILD		1

/* PWM frekansi bilgisi (sadece INFO mesaji icin; asil ayar HAL'de) */
#define WT_FW_PWM_FREQ_KHZ		20

/* Hedef araligi, % (encoder ve SET_TARGET bu araliga sinirlanir) */
#define WT_FW_TARGET_MIN		20
#define WT_FW_TARGET_MAX		95
#define WT_FW_TARGET_MID		(WT_FW_TARGET_MIN + (WT_FW_TARGET_MAX - WT_FW_TARGET_MIN) / 2)

/* Olculen pozisyon bu araliga sinirlanir, % */
#define WT_FW_POSITION_CLAMP_MIN	5
#define WT_FW_POSITION_CLAMP_MAX	95

/* ADC */
#define WT_FW_ADC_FULL_SCALE	1024	/* 10 bit */
#define WT_FW_ADC_VREF_MV		5000	/* AVcc */

/* PID varsayilanlari (Hardware/Motor.cpp'deki ilk degerler) */
#define WT_FW_PID_KP			5.0f
#define WT_FW_PID_KI			0.00036f
#define WT_FW_PID_KD			0.00012f
#define WT_FW_PID_DELTA_TIME	10.0f	/* sabit dt varsayimi (orijinal kod) */
#define WT_FW_BRAKE_LIMIT		25.0f	/* |kontrol| <= bu deger -> fren */
#define WT_FW_PWM_MAX			100

/* Zamanlama, ms */
#define WT_FW_CONTROL_PERIOD_MS		2
#define WT_FW_AUTO_STEP_MS			20		/* otomatik testte hedef her adimda %1 */
#define WT_FW_PARK_STEP_MS			5		/* park: hedef her adimda %1 iner */
#define WT_FW_TELEMETRY_DEFAULT_MS	50
#define WT_FW_TELEMETRY_MIN_MS		10
#define WT_FW_TELEMETRY_MAX_MS		1000

/* Encoder: bir adim kac % hedef degistirir */
#define WT_FW_ENCODER_STEP_PCT	1

#endif /* WT_FW_CONFIG_H_ */
