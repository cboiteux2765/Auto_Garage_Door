/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */

#ifndef __STM32L476G_NUCLEO_SYSTICK_H
#define __STM32L476G_NUCLEO_SYSTICK_H

#include "stm32l476xx.h"

void SysTick_Init(void);
void SysTick_Handler(void);
void delay(uint32_t ms);
void block_door(void);
int get_door_block(void);
uint32_t millis(void);

// Minimum motor step interval in milliseconds (tuned experimentally).
// Override at compile time if a different tmin is required.
#ifndef MOTOR_TMIN_MS
#define MOTOR_TMIN_MS 2U
#endif

#endif
