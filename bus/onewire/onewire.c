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


/* ======================= Adressage des esclaves ======================= */

void ONEWIRE_SkipRom(ONEWIRE_PINOUT* p)
{
	ONEWIRE_WriteByte(p, ONEWIRE_SKIP_ROM);			// s'adresse a tous les esclaves
}

void ONEWIRE_MatchRom(ONEWIRE_PINOUT* p, const uint8_t rom[8])
{
	ONEWIRE_WriteByte(p, ONEWIRE_MATCH_ROM);		// seul l'esclave de ce ROM repondra
	for (uint8_t i = 0; i < 8; i++)
		ONEWIRE_WriteByte(p, rom[i]);
}

/* SEARCH ROM (algorithme Maxim, note d'application 187).
 * Pour chacun des 64 bits, les esclaves envoient leur bit puis son complement :
 *   0/1 ou 1/0 : tous les esclaves ont le meme bit ;
 *   0/0        : conflit (des 0 et des 1) -> on choisit une branche ;
 *   1/1        : plus aucun esclave ne repond.
 * Un appel = un ROM trouve (dans s->rom). On rappelle pour trouver le suivant. */
uint8_t ONEWIRE_Search(ONEWIRE_PINOUT* p, ONEWIRE_SEARCH* s)
{
	int bitNum = 1, lastZero = 0, byteNum = 0;
	uint8_t mask = 1, found = 0;

	if (!s->lastDevice) {
		if (!ONEWIRE_Reset(p)) { s->lastDiscrepancy = 0; s->lastDevice = 0; return 0; }
		ONEWIRE_WriteByte(p, ONEWIRE_SEARCH_ROM);

		do {
			uint8_t idBit  = ONEWIRE_ReadBit(p);	// bit des esclaves
			uint8_t cmpBit = ONEWIRE_ReadBit(p);	// complement de ce bit
			uint8_t dir;

			if (idBit && cmpBit) break;

			if (idBit != cmpBit) {
				dir = idBit;
			} else {
				if (bitNum < s->lastDiscrepancy) dir = (s->rom[byteNum] & mask) ? 1 : 0;
				else                             dir = (bitNum == s->lastDiscrepancy) ? 1 : 0;
				if (dir == 0) lastZero = bitNum;
			}

			if (dir) { s->rom[byteNum] |= mask;            ONEWIRE_WriteBit1(p); }
			else     { s->rom[byteNum] &= (uint8_t)~mask;  ONEWIRE_WriteBit0(p); }

			bitNum++;
			mask <<= 1;
			if (mask == 0) { byteNum++; mask = 1; }
		} while (byteNum < 8);

		if (bitNum > 64 && ONEWIRE_CRC8(s->rom, 7) == s->rom[7]) {
			s->lastDiscrepancy = lastZero;
			if (s->lastDiscrepancy == 0) s->lastDevice = 1;
			found = 1;
		}
	}
	if (!found || s->rom[0] == 0) { s->lastDiscrepancy = 0; s->lastDevice = 0; found = 0; }
	return found;
}


/* ============================== Divers ============================== */

/* Pull-up forte : la broche passe en push-pull a 1 pendant "ms" millisecondes
 * pour alimenter les esclaves en mode parasite (ex. conversion du DS18B20). */
void ONEWIRE_StrongPullUp(ONEWIRE_PINOUT* p, uint32_t ms)
{
	GPIO_SetPin(p->port, p->pin);
	GPIO_SetOpenDrain(p->port, p->pin, 0);			// push-pull
	SYSTICK_Delay(ms);
	GPIO_SetOpenDrain(p->port, p->pin, 1);			// retour en open-drain
}

/* CRC-8 Maxim (polynome x^8 + x^5 + x^4 + 1) */
uint8_t ONEWIRE_CRC8(const uint8_t* data, uint8_t len)
{
	uint8_t crc = 0;
	while (len--) {
		uint8_t b = *data++;
		for (uint8_t i = 0; i < 8; i++) {
			uint8_t mix = (crc ^ b) & 0x01;
			crc >>= 1;
			if (mix) crc ^= 0x8C;
			b >>= 1;
		}
	}
	return crc;
}
