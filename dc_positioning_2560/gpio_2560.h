
#ifndef GPIO_2560_H
#define GPIO_2560_H

#include <stdint.h>

#define __pin_INPUT		0
#define __pin_OUTPUT	1
#define __port_INPUT	0x00
#define __port_OUTPUT	0xFF
#define __pin_LOW		0
#define __pin_HIGH		1
#define __port_LOW		0x00
#define __port_HIGH		0xFF
#define __pin_PULLDOWN	0
#define __pin_PULLUP	1
		

// GPIO A
#define __reg_addr_PINA		0x20
#define __reg_addr_DDRA   	0x21
#define __reg_addr_PORTA   	0x22

//GPIO B
#define __reg_addr_PINB   	0x23
#define __reg_addr_DDRB   	0x24
#define __reg_addr_PORTB   	0x25

//GPIO C
#define __reg_addr_PINC   	0x26
#define __reg_addr_DDRC   	0x27
#define __reg_addr_PORTC   	0x28

//GPIO D
#define __reg_addr_PIND   	0x29
#define __reg_addr_DDRD   	0x2A
#define __reg_addr_PORTD   	0x2B

//GPIO E
#define __reg_addr_PINE   	0x2C
#define __reg_addr_DDRE   	0x2D
#define __reg_addr_PORTE   	0x2E

//GPIO F
#define __reg_addr_PINF   	0x2F
#define __reg_addr_DDRF   	0x30
#define __reg_addr_PORTF   	0x31

//GPIO G - 6th and 7th bits -> reserved
#define __reg_addr_PING   	0x32
#define __reg_addr_DDRG   	0x33
#define __reg_addr_PORTG   	0x34

//GPIO H
#define __reg_addr_PINH   	0x100
#define __reg_addr_DDRH   	0x101
#define __reg_addr_PORTH   	0x102

//GPIO J
#define __reg_addr_PINJ   	0x103
#define __reg_addr_DDRJ   	0x104
#define __reg_addr_PORTJ   	0x105

//GPIO K
#define __reg_addr_PINK   	0x106
#define __reg_addr_DDRK   	0x107
#define __reg_addr_PORTK   	0x108

//GPIO L
#define __reg_addr_PINL   	0x109
#define __reg_addr_DDRL   	0x10A
#define __reg_addr_PORTL   	0x10B


typedef struct{
	uint8_t pin0:1;
	uint8_t pin1:1;
	uint8_t pin2:1;
	uint8_t pin3:1;
	uint8_t pin4:1;
	uint8_t pin5:1;
	uint8_t pin6:1;
	uint8_t pin7:1;
}s_pin;

typedef union{
	s_pin pins;
	uint8_t value;
}u_gpio;

typedef struct{
	volatile u_gpio* pin;
	volatile u_gpio* ddr;
	volatile u_gpio* port;
}s_gpio_dev;

void _init(void);

extern const s_gpio_dev gpioA;
extern const s_gpio_dev gpioB;
extern const s_gpio_dev gpioC;
extern const s_gpio_dev gpioD;
extern const s_gpio_dev gpioE;
extern const s_gpio_dev gpioF;
extern const s_gpio_dev gpioG;
extern const s_gpio_dev gpioH;
extern const s_gpio_dev gpioJ;
extern const s_gpio_dev gpioK;
extern const s_gpio_dev gpioL;

void init_gpio();



#endif /* GPIO_2560_H_ */

