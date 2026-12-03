#include <stdint.h>
#include <stm32f446xx.h>
#include "main.h"
#include "gpio.h"

void GPIO_Init(void){
	/* Clock Init */
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN;

	/* GPIO Init */
	GPIOA->MODER |= OUTPUT_MODE <<10;		// PA5 Output LED
	GPIOC->MODER |= INPUT_MODE	<< 26;		// PC13 Input Push-Button


}


void GPIO_SetPin(GPIO_TypeDef* GPIO, uint16_t pin){
	GPIO->ODR |= 1 << pin ;
}

void GPIO_ResetPin(GPIO_TypeDef* GPIO, uint16_t pin){
	GPIO->ODR &= ~(1 << pin) ;
}

void GPIO_TogglePin(GPIO_TypeDef* GPIO, uint16_t pin){
	GPIO->ODR ^= 1 << pin ;
}

uint16_t GPIO_ReadPin(GPIO_TypeDef* GPIO, uint16_t pin){
	if((GPIO->IDR & (1 << pin)) !=0)	return 1;
	else 								return 0;
}


/* ---- Configuration generique d'une broche (utilisee par les bus) ---- */

void GPIO_SetMode(GPIO_TypeDef* GPIO, uint16_t pin, uint8_t mode){
	GPIO->MODER &= ~(BITMASK_2BITS << (pin * 2));
	GPIO->MODER |=  ((uint32_t)mode << (pin * 2));
}

void GPIO_SetOpenDrain(GPIO_TypeDef* GPIO, uint16_t pin, uint8_t openDrain){
	if (openDrain)	GPIO->OTYPER |=  (1U << pin);		// open drain
	else			GPIO->OTYPER &= ~(1U << pin);		// push-pull
}

void GPIO_SetPullUp(GPIO_TypeDef* GPIO, uint16_t pin){
	GPIO->PUPDR &= ~(BITMASK_2BITS << (pin * 2));
	GPIO->PUPDR |=  (1U << (pin * 2));					// pull-up interne
}
