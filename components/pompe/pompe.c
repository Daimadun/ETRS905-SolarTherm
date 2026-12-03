#include <stdint.h>
#include <stm32f446xx.h>
#include "main.h"
#include "gpio.h"
#include "pompe.h"

/* La pompe n'utilise pas de bus : elle est commandee directement par une
 * sortie GPIO (couche low_level). Ici, la LED LD2 represente la pompe. */

#define POMPE_PORT	GPIOA
#define POMPE_PIN	5			// LED LD2

static uint8_t etat = 0;

void POMPE_Init(void)
{
	GPIO_SetMode(POMPE_PORT, POMPE_PIN, OUTPUT_MODE);
	POMPE_Set(0);
}

void POMPE_Set(uint8_t on)
{
	etat = on ? 1 : 0;
	if (etat)	GPIO_SetPin(POMPE_PORT, POMPE_PIN);
	else		GPIO_ResetPin(POMPE_PORT, POMPE_PIN);
}

uint8_t POMPE_Get(void)
{
	return etat;
}
