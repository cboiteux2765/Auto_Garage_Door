/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */

#include "stm32l476xx.h"
#include "motor.h"

// Motor coils top-to-bottom: PC5 (A), PC6 (A'), PC8 (B), PC9 (B').
static const uint32_t MASK = (1U << 5) | (1U << 6) | (1U << 8) | (1U << 9);
static const uint32_t HalfStep[8] = {
	(1U << 5) | (1U << 9),                    
	(1U << 5),        
	(1U << 5) | (1U << 8),
	(1U << 8),        
	(1U << 6) | (1U << 8),                    
	(1U << 6),        
	(1U << 6) | (1U << 9),                    
	(1U << 9)         
};

static volatile int8_t run_motor = 0;
static volatile int8_t dire = 0;
static volatile uint8_t step = 0;

void Motor_Init(void) {	
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN;
	
	GPIOC->MODER &= ~GPIO_MODER_MODE5;
	GPIOC->MODER |= GPIO_MODER_MODE5_0;
	GPIOC->MODER &= ~GPIO_MODER_MODE6;
	GPIOC->MODER |= GPIO_MODER_MODE6_0;
	GPIOC->MODER &= ~GPIO_MODER_MODE8;
	GPIOC->MODER |= GPIO_MODER_MODE8_0;
	GPIOC->MODER &= ~GPIO_MODER_MODE9;
	GPIOC->MODER |= GPIO_MODER_MODE9_0;
	
	GPIOC->OSPEEDR &= ~GPIO_OSPEEDER_OSPEEDR5;
	GPIOC->OSPEEDR |= GPIO_OSPEEDER_OSPEEDR5_1;
	GPIOC->OSPEEDR &= ~GPIO_OSPEEDER_OSPEEDR6;
	GPIOC->OSPEEDR |= GPIO_OSPEEDER_OSPEEDR6_1;
	GPIOC->OSPEEDR &= ~GPIO_OSPEEDER_OSPEEDR8;
	GPIOC->OSPEEDR |= GPIO_OSPEEDER_OSPEEDR8_1;
	GPIOC->OSPEEDR &= ~GPIO_OSPEEDER_OSPEEDR9;
	GPIOC->OSPEEDR |= GPIO_OSPEEDER_OSPEEDR9_1;
	
	GPIOC->OTYPER &= ~GPIO_OTYPER_ODR_5;
	GPIOC->OTYPER &= ~GPIO_OTYPER_ODR_6;
	GPIOC->OTYPER &= ~GPIO_OTYPER_ODR_8;
	GPIOC->OTYPER &= ~GPIO_OTYPER_ODR_9;
	
	GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD5;
	GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD6;
	GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD8;
	GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD9;
}

void rotate(void) {
    if (dire == 0) {
        return;
    }

    if (dire > 0) {
        step = (step + 1U) & 0x7U;       // CW
    } else {
        step = (step + 7U) & 0x7U;       // CCW (equiv. to step-1 mod 8)
    }

    GPIOC->ODR = (GPIOC->ODR & ~MASK) | HalfStep[step];
}

void setDire(int8_t direction) {
	if (direction > 0) {
		dire = 1;
	} else if (direction < 0) {
		dire = -1;
	} else {
		dire = 0;
	}
}