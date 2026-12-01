/*
 * gpio_2560.cpp
 *
 * Created: 21.03.2024 00:49:53
 *  Author: Soner
 */ 

#include "gpio_2560.h"

const s_gpio_dev gpioA ={
	.pin  = (volatile u_gpio*)__reg_addr_PINA,
	.ddr  = (volatile u_gpio*)__reg_addr_DDRA,
	.port = (volatile u_gpio*)__reg_addr_PORTA,
};

const s_gpio_dev gpioB ={
	.pin  = (volatile u_gpio*)__reg_addr_PINB,
	.ddr  = (volatile u_gpio*)__reg_addr_DDRB,
	.port = (volatile u_gpio*)__reg_addr_PORTB,
};

const s_gpio_dev gpioC ={
	.pin  = (volatile u_gpio*)__reg_addr_PINC,
	.ddr  = (volatile u_gpio*)__reg_addr_DDRC,
	.port = (volatile u_gpio*)__reg_addr_PORTC,
};

const s_gpio_dev gpioD ={
	.pin  = (volatile u_gpio*)__reg_addr_PIND,
	.ddr  = (volatile u_gpio*)__reg_addr_DDRD,
	.port = (volatile u_gpio*)__reg_addr_PORTD,
};

const s_gpio_dev gpioE ={
	.pin  = (volatile u_gpio*)__reg_addr_PINE,
	.ddr  = (volatile u_gpio*)__reg_addr_DDRE,
	.port = (volatile u_gpio*)__reg_addr_PORTE,
};

const s_gpio_dev gpioF ={
	.pin  = (volatile u_gpio*)__reg_addr_PINF,
	.ddr  = (volatile u_gpio*)__reg_addr_DDRF,
	.port = (volatile u_gpio*)__reg_addr_PORTF,
};

const s_gpio_dev gpioG ={
	.pin  = (volatile u_gpio*)__reg_addr_PING,
	.ddr  = (volatile u_gpio*)__reg_addr_DDRG,
	.port = (volatile u_gpio*)__reg_addr_PORTG,
};

const s_gpio_dev gpioH ={
	.pin  = (volatile u_gpio*)__reg_addr_PINH,
	.ddr  = (volatile u_gpio*)__reg_addr_DDRH,
	.port = (volatile u_gpio*)__reg_addr_PORTH,
};

const s_gpio_dev gpioJ ={
	.pin  = (volatile u_gpio*)__reg_addr_PINJ,
	.ddr  = (volatile u_gpio*)__reg_addr_DDRJ,
	.port = (volatile u_gpio*)__reg_addr_PORTJ,
};

const s_gpio_dev gpioK ={
	.pin  = (volatile u_gpio*)__reg_addr_PINK,
	.ddr  = (volatile u_gpio*)__reg_addr_DDRK,
	.port = (volatile u_gpio*)__reg_addr_PORTK,
};

const s_gpio_dev gpioL ={
	.pin  = (volatile u_gpio*)__reg_addr_PINL,
	.ddr  = (volatile u_gpio*)__reg_addr_DDRL,
	.port = (volatile u_gpio*)__reg_addr_PORTL,
};