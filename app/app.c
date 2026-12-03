#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "ds18b20.h"
#include "app.h"

/* L'application n'utilise QUE la librairie du composant (ds18b20.h). */

#define NB_SONDES	2

static ONEWIRE_PINOUT bus = { GPIOA, 10 };		// bus One-Wire sur PA10 (D2)
static uint8_t  rom[NB_SONDES][8];				// identifiants 64 bits des sondes
static uint8_t  nbSondes = 0;
static float    temp[NB_SONDES];
static uint8_t  present[NB_SONDES];


/* Affichage d'une temperature avec 1 decimale (sans printf %f) */
static void printTemp(float t)
{
	int d = (int)(t * 10.0f + (t >= 0 ? 0.5f : -0.5f));
	printf("%s%d.%d", (d < 0) ? "-" : "", abs(d) / 10, abs(d) % 10);
}

static void printRom(const uint8_t r[8])
{
	for (int i = 0; i < 8; i++)
		printf("%02X%s", r[i], (i < 7) ? "-" : "");
}

static void detecterSondes(void)
{
	printf("\r\nRecherche des sondes (SEARCH ROM)...\r\n");
	nbSondes = DS18B20_Scan(&bus, rom, NB_SONDES);

	for (uint8_t i = 0; i < nbSondes; i++) {
		printf("  Sonde %u : ", i + 1);
		printRom(rom[i]);
		printf("\r\n");
		present[i] = 0;
	}
	printf("%u sonde(s) trouvee(s)\r\n\r\n", nbSondes);
}


void APP_Init(void)
{
	ONEWIRE_Init(&bus);
	printf("\r\n===== SolarTherm - Test 1 : detection et mesure =====\r\n");
	detecterSondes();
}

void APP_Run(void)
{
	if (nbSondes < NB_SONDES)
		detecterSondes();

	DS18B20_StartConversionAll(&bus);				// les sondes mesurent en meme temps

	for (uint8_t i = 0; i < nbSondes; i++) {
		float t;
		DS18B20_Status st = DS18B20_ReadTemperature(&bus, rom[i], &t);
		if (st == DS18B20_OK)          { temp[i] = t; present[i] = 1; }
		else if (st == DS18B20_ABSENT) { present[i] = 0; }
		/* DS18B20_POWER_ON (85 degC) : mesure ignoree, on garde la precedente */
	}

	for (uint8_t i = 0; i < nbSondes; i++) {
		printf("Sonde %u : ", i + 1);
		if (present[i]) { printTemp(temp[i]); printf(" C"); }
		else            { printf("ABSENTE"); }
		printf((i < nbSondes - 1) ? "   |   " : "\r\n");
	}
	if (nbSondes == 0) printf("Aucune sonde detectee\r\n");
}
