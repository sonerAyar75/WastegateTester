
#ifndef ADC_H_
#define ADC_H_

#include <stdint.h>

/*

(0x7F) DIDR1 - - - - - - AIN1D AIN0D
(0x7E) DIDR0 ADC7D ADC6D ADC5D ADC4D ADC3D ADC2D ADC1D ADC0D
(0x7D) DIDR2 ADC15D ADC14D ADC13D ADC12D ADC11D ADC10D ADC9D ADC8D
(0x7C) ADMUX REFS1 REFS0 ADLAR MUX4 MUX3 MUX2 MUX1 MUX0
(0x7B) ADCSRB - ACME - - MUX5 ADTS2 ADTS1 ADTS0
(0x7A) ADCSRA ADEN ADSC ADATE ADIF ADIE ADPS2 ADPS1 ADPS0
(0x79) ADCH
(0x78) ADCL
(0x50) ACSR ACD ACBG ACO ACI ACIE ACIC ACIS1 ACIS0

*/

//ADC
#define	reg_addr_ACSR	(0X50)
#define	reg_addr_ADCL	(0x78)
#define	reg_addr_ADCH	(0x79)
#define	reg_addr_ADCSRA	(0x7A)
#define	reg_addr_ADCSRB	(0x7B)
#define	reg_addr_ADMUX	(0x7C)
#define	reg_addr_DIDR2	(0x7D)
#define	reg_addr_DIDR0	(0x7E)
#define	reg_addr_DIDR1	(0x7F)


#define	__adc_prescale__DIV_2	0
#define	__adc_prescale__DIV_4	2
#define	__adc_prescale__DIV_8	3
#define	__adc_prescale__DIV_16	4
#define	__adc_prescale__DIV_32	5
#define	__adc_prescale__DIV_64	6
#define	__adc_prescale__DIV_128	7

#define	__adc_autoTriggerSource__FREE_RUNNING_MODE		0
#define	__adc_autoTriggerSource__ANALOG_COMPARATOR		1
#define	__adc_autoTriggerSource__EXTERNAL_INTERRUPT_0	2
#define	__adc_autoTriggerSource__TIMER0_COMP_A			3
#define	__adc_autoTriggerSource__TIMER0_OVERFLOW			4
#define	__adc_autoTriggerSource__TIMER1_COMP_B			5
#define	__adc_autoTriggerSource__TIMER1_OVERFLOW			6
#define	__adc_autoTriggerSource__TIMER1_CAPTURE_EVENT	7

#define	__adc_channel__ADC0				0
#define	__adc_channel__ADC1				1
#define	__adc_channel__ADC2				2
#define	__adc_channel__ADC3				3
#define	__adc_channel__ADC4				4
#define	__adc_channel__ADC5				5
#define	__adc_channel__ADC6				6
#define	__adc_channel__ADC7				7
#define	__adc_channel__ADC8_TEMP_SENSOR	8
#define	__adc_channel__1v1V_VBG			14
#define	__adc_channel__0V_GND			15

#define	__adc_reference__AREF_AS_EXT_REF 	0
#define	__adc_reference__AREF_AS_AVcc		1
#define	__adc_reference__INTERNAL_1v1		3

#define __adc_leftAdjustment_OFF		0
#define __adc_leftAdjustment_ON		1

#define __DISSABLE		0
#define __ENABLE		1

class Adc{
	private:

	typedef struct{
		uint8_t low:8;
		uint8_t high:8;
	}s_adcDataReg_t;
	
	typedef union{
		s_adcDataReg_t data;
		uint16_t value;
	}u_adcDataReg_t;
	
	typedef struct{
		uint8_t prescale:3;
		uint8_t interrupt:1;
		uint8_t flag:1;
		uint8_t autoTrigger:1;
		uint8_t conversionStart:1;
		uint8_t enable:1;
		uint8_t autoTriggerSource:3;
		uint8_t _res00:3;
		uint8_t analogComperatorMultiplexer:1;
		uint8_t _res01:1;
		uint8_t channel:4;
		uint8_t _res02:1;
		uint8_t leftAdjustment:1;
		uint8_t reference:2;
	}s_adcCore_t;

	typedef struct{
		uint8_t digitalInputDisable : 6;
		uint8_t _res02:2;
	}s_adcDigitalInputDisableReg_t;
	
	typedef struct{
		uint8_t low:8;
		uint8_t high:8;
	}s_16data_t;

	typedef union{
		s_16data_t bytes;
		uint16_t value;
	}u_16data_t;

	public:
	volatile u_adcDataReg_t* dataReg;
	volatile s_adcCore_t* core;
	volatile s_adcDigitalInputDisableReg_t* digitalInputDisableReg;

	Adc();
	uint16_t readADC();

};


extern Adc adc;


#endif /* ADC_H_ */