#include <stdint.h>
#include <stm32f446xx.h>
#include <stdio.h>
#include "main.h"
#include "gpio.h"
#include "usart.h"
#include "timer.h"
#include "util.h"
#include "app.h"


int main(void)
{
	/* Initialisation des drivers bas niveau (base "from scratch") */
	FPU_Init();
	GPIO_Init();
	USART2_Init();
	SYSTICK_Init();
	DWT_Init();				// necessaire pour DWT_Delay (bus One-Wire)

	/* Application */
	APP_Init();

	while(1){
		APP_Run();
	}
}
