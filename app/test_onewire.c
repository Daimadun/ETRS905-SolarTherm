#include <stdint.h>
#include <stdio.h>
#include <stm32f446xx.h>
#include "timer.h"
#include "onewire.h"
#include "test_onewire.h"

/* Bus One-Wire sur PA10 (D2) */
static ONEWIRE_PINOUT oneWire_Pinout = { GPIOA, 10 };

/* Attendu : "capteur present" avec les sondes branchees, "aucun capteur" sans. */
void TEST_OneWireReset(void)
{
	ONEWIRE_Init(&oneWire_Pinout);
	printf("\r\n=== Test bus One-Wire : Reset et presence ===\r\n");

	while (1) {
		SYSTICK_Delay(1000);

		if (ONEWIRE_Reset(&oneWire_Pinout))
			printf("Reset : capteur present\r\n");
		else
			printf("Reset : aucun capteur\r\n");
	}
}
