#include <stdint.h>
#include <string.h>
#include "onewire.h"
#include "ds18b20.h"

/* Cette librairie n'utilise QUE la couche bus One-Wire (onewire.h). */

/* Lit les 9 octets du scratchpad (apres SKIP ROM ou MATCH ROM) */
static uint8_t readScratchpad(ONEWIRE_PINOUT* p, uint8_t sp[9])
{
	ONEWIRE_WriteByte(p, DS18B20_READ_SCRATCHPAD);
	for (uint8_t i = 0; i < 9; i++)
		sp[i] = ONEWIRE_ReadByte(p);
	/* sp[0]=Temp LSB, sp[1]=Temp MSB, sp[2]=TH, sp[3]=TL, sp[4]=config, sp[8]=CRC */
	return (ONEWIRE_CRC8(sp, 8) == sp[8]);
}

static float rawToCelsius(const uint8_t sp[9])
{
	int16_t raw = (int16_t)((sp[1] << 8) | sp[0]);		// complement a 2, 1 LSB = 1/16 degC
	return (float)raw / 16.0f;
}


void DS18B20_Init(ONEWIRE_PINOUT* p)
{
	ONEWIRE_Init(p);
}


/* ===================== Un seul capteur (SKIP ROM) ===================== */

uint8_t DS18B20_TestPresence(ONEWIRE_PINOUT* p)
{
	return ONEWIRE_Reset(p);
}

uint8_t DS18B20_ReadAllMemory(ONEWIRE_PINOUT* p, uint8_t sp[9])
{
	if (!ONEWIRE_Reset(p)) return 0;
	ONEWIRE_SkipRom(p);
	return readScratchpad(p, sp);
}

/* Sequence du sujet : Reset / SKIP_ROM / CONVERT_T / attente / Reset / SKIP_ROM / READ_SCRATCHPAD.
 * Attente de 750 ms (conversion 12 bits) et non 10 ms. */
float DS18B20_GetTemperature(ONEWIRE_PINOUT* p)
{
	uint8_t sp[9];

	if (!ONEWIRE_Reset(p)) return DS18B20_ERROR_TEMP;
	ONEWIRE_SkipRom(p);
	ONEWIRE_WriteByte(p, DS18B20_CONVERT_T);
	ONEWIRE_StrongPullUp(p, DS18B20_CONVERSION_MS);

	if (!DS18B20_ReadAllMemory(p, sp)) return DS18B20_ERROR_TEMP;
	return rawToCelsius(sp);
}


/* ================== Plusieurs capteurs (adressage ROM) ================== */

uint8_t DS18B20_Scan(ONEWIRE_PINOUT* p, uint8_t roms[][8], uint8_t max)
{
	ONEWIRE_SEARCH s;
	uint8_t n = 0;

	memset(&s, 0, sizeof(s));
	while (n < max && ONEWIRE_Search(p, &s)) {
		if (s.rom[0] == DS18B20_FAMILY_CODE) {		// on ne garde que les DS18B20
			memcpy(roms[n], s.rom, 8);
			n++;
		}
		if (s.lastDevice) break;
	}
	return n;
}

/* Tous les capteurs convertissent en meme temps (SKIP ROM + CONVERT_T) */
void DS18B20_StartConversionAll(ONEWIRE_PINOUT* p)
{
	if (ONEWIRE_Reset(p)) {
		ONEWIRE_SkipRom(p);
		ONEWIRE_WriteByte(p, DS18B20_CONVERT_T);
	}
	ONEWIRE_StrongPullUp(p, DS18B20_CONVERSION_MS);	// attente de la conversion
}

DS18B20_Status DS18B20_ReadTemperature(ONEWIRE_PINOUT* p, const uint8_t rom[8], float* t)
{
	uint8_t sp[9];

	if (!ONEWIRE_Reset(p)) return DS18B20_ABSENT;
	ONEWIRE_MatchRom(p, rom);							// seul ce capteur repond
	if (!readScratchpad(p, sp)) return DS18B20_ABSENT;
	if (sp[0] == 0 && sp[1] == 0 && sp[4] == 0) return DS18B20_ABSENT;	// ligne bloquee a 0
	if (sp[1] == 0x05 && sp[0] == 0x50) return DS18B20_POWER_ON;		// 85 degC

	*t = rawToCelsius(sp);
	return DS18B20_OK;
}
