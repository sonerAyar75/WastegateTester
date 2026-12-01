#include "adc.h"


	Adc::Adc(){
		dataReg = (volatile u_adcDataReg_t*) reg_addr_ADCL;
		core = (volatile s_adcCore_t*) reg_addr_ADCSRA;
		digitalInputDisableReg = (volatile s_adcDigitalInputDisableReg_t*) reg_addr_DIDR0;
	}
	
	uint16_t Adc::readADC(){
		u_16data_t data;
		data.bytes.low = dataReg->data.low;
		data.bytes.high = dataReg->data.high;
		return data.value;
	}
	
	Adc adc;

