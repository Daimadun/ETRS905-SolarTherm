#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "ds18b20.h"
#include "pompe.h"
#include "app.h"

/* L'application n'utilise QUE les librairies des composants (ds18b20, pompe). */

#define NB_SONDES	2
#define PANNEAU		0			// sonde 1 = panneau solaire
#define BALLON		1			// sonde 2 = ballon d'eau

/* Regulation differentielle avec hysteresis */
#define SEUIL_ON	5.0f		// ecart panneau - ballon pour demarrer la pompe
#define SEUIL_OFF	2.0f		// ecart pour arreter la pompe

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
		printf("  %s : ", (i == PANNEAU) ? "Panneau" : "Ballon ");
		printRom(rom[i]);
		printf("\r\n");
		present[i] = 0;
	}
	printf("%u sonde(s) trouvee(s)\r\n\r\n", nbSondes);
}

static void mesurer(void)
{
	DS18B20_StartConversionAll(&bus);				// les sondes mesurent en meme temps

	for (uint8_t i = 0; i < nbSondes; i++) {
		float t;
		DS18B20_Status st = DS18B20_ReadTemperature(&bus, rom[i], &t);
		if (st == DS18B20_OK)          { temp[i] = t; present[i] = 1; }
		else if (st == DS18B20_ABSENT) { present[i] = 0; }
		/* DS18B20_POWER_ON (85 degC) : mesure ignoree, on garde la precedente */
	}
}

/* Pompe ON si ecart >= 5 degC, OFF si ecart < 2 degC, sinon on ne change rien */
static void reguler(void)
{
	if (nbSondes < NB_SONDES || !present[PANNEAU] || !present[BALLON]) {
		POMPE_Set(0);								// securite : sonde manquante
		return;
	}

	float ecart = temp[PANNEAU] - temp[BALLON];
	if (!POMPE_Get() && ecart >= SEUIL_ON)  POMPE_Set(1);
	if ( POMPE_Get() && ecart <  SEUIL_OFF) POMPE_Set(0);
}

static void afficher(void)
{
	if (nbSondes < NB_SONDES || !present[PANNEAU] || !present[BALLON]) {
		printf("Sonde absente (%u/2) - POMPE OFF\r\n", nbSondes);
		return;
	}
	printf("Panneau ");  printTemp(temp[PANNEAU]);
	printf(" C | Ballon ");  printTemp(temp[BALLON]);
	printf(" C | Ecart ");   printTemp(temp[PANNEAU] - temp[BALLON]);
	printf(" | POMPE %s\r\n", POMPE_Get() ? "ON" : "OFF");
}


void APP_Init(void)
{
	DS18B20_Init(&bus);
	POMPE_Init();
	printf("\r\n===== SolarTherm - regulateur de chauffe-eau solaire =====\r\n");
	printf("Pompe ON si ecart >= 5 C, OFF si ecart < 2 C\r\n");
	detecterSondes();
}

void APP_Run(void)
{
	if (nbSondes < NB_SONDES)
		detecterSondes();

	mesurer();
	reguler();
	afficher();
}
