#ifndef DS18B20_H_
#define DS18B20_H_

#include <stdint.h>
#include "onewire.h"

#define DS18B20_FAMILY_CODE			0x28
#define DS18B20_CONVERT_T			0x44
#define DS18B20_READ_SCRATCHPAD		0xBE
#define DS18B20_CONVERSION_MS		750			// conversion 12 bits

#define DS18B20_ERROR_TEMP			(-999.0f)

typedef enum {
	DS18B20_OK = 0,
	DS18B20_ABSENT,			// pas de reponse ou CRC faux
	DS18B20_POWER_ON		// 85 degC : valeur de demarrage, mesure non valide
} DS18B20_Status;

void	DS18B20_Init(ONEWIRE_PINOUT* oneWire_Pinout);		// configure le bus du capteur

/* Un seul capteur sur le bus (fonctions du sujet, SKIP ROM) */
uint8_t	DS18B20_TestPresence(ONEWIRE_PINOUT* oneWire_Pinout);
float	DS18B20_GetTemperature(ONEWIRE_PINOUT* oneWire_Pinout);
uint8_t	DS18B20_ReadAllMemory(ONEWIRE_PINOUT* oneWire_Pinout, uint8_t scratchpad[9]);	// 1 = CRC OK

/* Plusieurs capteurs sur le meme bus (adressage par ROM) */
uint8_t	DS18B20_Scan(ONEWIRE_PINOUT* oneWire_Pinout, uint8_t roms[][8], uint8_t max);	// nb trouves
void	DS18B20_StartConversionAll(ONEWIRE_PINOUT* oneWire_Pinout);					// dure 750 ms
DS18B20_Status DS18B20_ReadTemperature(ONEWIRE_PINOUT* oneWire_Pinout, const uint8_t rom[8], float* temperature);

#endif
