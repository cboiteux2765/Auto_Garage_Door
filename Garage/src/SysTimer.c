#include "SysTimer.h"
#include "motor.h"

static uint32_t volatile step = 0;
static uint32_t volatile motor_step = 0;
static uint32_t volatile doorcooldown_step = 0;
static uint8_t volatile door_block_status = 0;

void SysTick_Init(void) {

	SysTick->CTRL = 0;

	SysTick->LOAD = 79999;
	SysTick->VAL = 0;
	

	SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
	
	SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk; 

	SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk;		
	
	NVIC_EnableIRQ(SysTick_IRQn);
	NVIC_SetPriority(SysTick_IRQn, 1);
}

void SysTick_Handler(void) {
	++step;
	++doorcooldown_step;
	++motor_step;
	if(motor_step >= MOTOR_TMIN_MS){
		motor_step = 0;
		rotate();
	}
	if(doorcooldown_step > 4000){
		door_block_status = 0;
	}
}

void delay(uint32_t ms) {
	uint32_t currentTicks = step;
	while ((step - currentTicks) < ms);
}

void block_door(){
	doorcooldown_step = 0;
	door_block_status = 1;
}
int get_door_block(){
	return door_block_status;
}