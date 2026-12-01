
#ifndef IO_DATA_H_
#define IO_DATA_H_

#include "gpio_2560.h"

#define DEBOUNCING_DELAY	100

//Button press condition
#define BUTTON_PRESSED(x)		(BUTTONS_NAV_PIN_REG->x == __pin_LOW) //pullup to down

// NAVIGATION BUTTONS - NORMAL INPUT
#define BUTTONS_NAV_PIN_REG		gpioA.pin
#define BUTTONS_NAV_DDR_REG		gpioA.ddr
#define BUTTONS_NAV_PORT_REG	gpioA.port

#define BUTTON_LEFT			pins.pin0 //22
#define BUTTON_RIGHT		pins.pin1 //23
#define BUTTON_UP			pins.pin2 //24
#define BUTTON_DOWN			pins.pin3 //25

//**********************************************************
//START BUTTON - INT0
#define BUTTON_START_PIN_REG		gpioD.pin
#define BUTTON_START_DDR_REG		gpioD.ddr
#define BUTTON_START_PORT_REG		gpioD.port

#define BUTTON_START				pins.pin0 //21

//**********************************************************
//ENCODER - CLK - INT1
//ENCODER - DT - INT2
#define ENCODER_PIN_REG		gpioD.pin
#define ENCODER_DDR_REG		gpioD.ddr
#define ENCODER_PORT_REG	gpioD.port

#define ENCODER_CLK			pins.pin1 //20
#define ENCODER_DT			pins.pin2 //19

//**********************************************************
//L298 - IN1 - IN2 - NORMAL - OUTPUT
#define L298_DDR_REG			gpioK.ddr
#define L298_PORT_REG			gpioK.port

#define L298_IN1				pins.pin1
#define L298_IN2				pins.pin2

//**********************************************************


void init_io();

//L298 - EN_A - OUTPUT - PWM - 0C1A

#define PWM_DDR_REG				gpioH.ddr
#define PWM_PORT_REG			gpioH.port
#define MOTOR_SIGNAL_PIN   		pins.pin4

#define MOTOR_POTANS_DDR_REG	gpioF.ddr
#define MOTOR_POTANS			pins.pin0
#define MOTOR_POTANS_CHANNEL	0





#endif /* IO_DATA_H_ */