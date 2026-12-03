#include <stdint.h>
#include <stm32f446xx.h>
#include "main.h"
#include "gpio.h"
#include "timer.h"
#include "onewire.h"

/* Le bus One-Wire n'utilise que la couche low_level (gpio, timer).
 * La broche est en sortie OPEN-DRAIN avec pull-up :
 *  - GPIO_ResetPin tire la ligne a 0 ;
 *  - GPIO_SetPin relache la ligne (la pull-up la ramene a 1) ;
 *  - GPIO_ReadPin lit l'etat reel de la ligne.
 * Durees : figure 2 du sujet, en microsecondes (DWT_Delay). */

void ONEWIRE_Init(ONEWIRE_PINOUT* p)
{
	GPIO_SetPin(p->port, p->pin);					// ligne relachee au repos
	GPIO_SetOpenDrain(p->port, p->pin, 1);
	GPIO_SetPullUp(p->port, p->pin);
	GPIO_SetMode(p->port, p->pin, OUTPUT_MODE);
}

uint8_t ONEWIRE_Reset(ONEWIRE_PINOUT* p)
{
	uint8_t presence;

	GPIO_ResetPin(p->port, p->pin);					// Drive bus low
	DWT_Delay(480);
	GPIO_SetPin(p->port, p->pin);					// Release bus
	DWT_Delay(70);
	presence = (GPIO_ReadPin(p->port, p->pin) == 0);	// 0 = device present
	DWT_Delay(410);

	return presence;
}

/* Les symboles de bit durent quelques microsecondes : les interruptions
 * (SysTick) sont masquees pendant le symbole pour ne pas l'allonger. */

void ONEWIRE_WriteBit0(ONEWIRE_PINOUT* p)
{
	uint32_t primask = __get_PRIMASK();
	__disable_irq();

	GPIO_ResetPin(p->port, p->pin);					// Drive bus low
	DWT_Delay(60);
	GPIO_SetPin(p->port, p->pin);					// Release bus
	DWT_Delay(10);

	__set_PRIMASK(primask);
}

void ONEWIRE_WriteBit1(ONEWIRE_PINOUT* p)
{
	uint32_t primask = __get_PRIMASK();
	__disable_irq();

	GPIO_ResetPin(p->port, p->pin);					// Drive bus low
	DWT_Delay(6);
	GPIO_SetPin(p->port, p->pin);					// Release bus
	DWT_Delay(64);

	__set_PRIMASK(primask);
}

uint8_t ONEWIRE_ReadBit(ONEWIRE_PINOUT* p)
{
	uint8_t bit;
	uint32_t primask = __get_PRIMASK();
	__disable_irq();

	GPIO_ResetPin(p->port, p->pin);					// Drive bus low
	DWT_Delay(6);
	GPIO_SetPin(p->port, p->pin);					// Release bus
	DWT_Delay(9);
	bit = (uint8_t)GPIO_ReadPin(p->port, p->pin);	// Sample bus
	DWT_Delay(55);

	__set_PRIMASK(primask);
	return bit;
}

void ONEWIRE_WriteByte(ONEWIRE_PINOUT* p, uint8_t data)
{
	for (uint8_t i = 0; i < 8; i++) {				// LSB en premier
		if (data & 0x01)	ONEWIRE_WriteBit1(p);
		else				ONEWIRE_WriteBit0(p);
		data >>= 1;
	}
}

uint8_t ONEWIRE_ReadByte(ONEWIRE_PINOUT* p)
{
	uint8_t data = 0;

	for (uint8_t i = 0; i < 8; i++) {				// LSB en premier
		if (ONEWIRE_ReadBit(p))
			data |= (uint8_t)(1U << i);
	}
	return data;
}
