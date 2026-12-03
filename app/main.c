#include <stdint.h>
#include <stm32f446xx.h>
#include <stdio.h>
#include "main.h"
#include "gpio.h"
#include "usart.h"
#include "timer.h"
#include "util.h"
#include "test_onewire.h"


int main(void)
{
	FPU_Init();
	GPIO_Init();
	USART2_Init();
	SYSTICK_Init();
	DWT_Init();				// necessaire pour DWT_Delay (bus One-Wire)

	TEST_OneWireReset();	// etape 2 : validation du bus One-Wire

	while(1){
	}
}
