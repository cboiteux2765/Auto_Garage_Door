/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */

#include "stm32l476xx.h"
#include "SysClock.h"
#include "SysTimer.h"
#include "LED.h"
#include "DMA.h"
#include "UART.h"
#include "motor.h"
#include "SPI.h"
#include "I2C.h"
#include "accelerometer.h"
#include <string.h>
#include <stdio.h>

static char buffer[IO_SIZE];



volatile int door_opening;
volatile int door_closing;
volatile int door_blocked;

volatile int door_open;
volatile int door_close;

volatile int next_queue_action = -1; // -1 is none, 0 is close, 1 is open
volatile int motion_guard_ticks = 0;

void open_door(){
	if(!get_door_block() && !door_opening && !door_closing){
		UART_print("Opening door...\n");
		door_opening = 1;
		motion_guard_ticks = 0;
		block_door();
	}
		
}

void close_door(){
	if(!get_door_block() && !door_opening && !door_closing){
		UART_print("Closing door...\n");
		door_closing = 1;
		motion_guard_ticks = 0;
		block_door();
	}
		
}

static void calibrate_door_pose(void) {
	double ax = 0, ay = 0, az = 0;
	const int samples = 8;
	for (int i = 0; i < samples; i++) {
		double sx, sy, sz;
		readValues(&sx, &sy, &sz);
		ax += sx; ay += sy; az += sz;
		delay(20);
	}

	// Average readings
	ax /= samples; ay /= samples; az /= samples;

	if (ay < -0.85f) {
		door_close = 1;
		door_open = 0;
		UART_print("Calibrate: detected CLOSED pose\n");
	} else if (az > 0.85f) {
		door_open = 1;
		door_close = 0;
		UART_print("Calibrate: detected OPEN pose\n");
	} else {
		door_open = (az > -ay);
		door_close = !door_open;
		UART_print("Calibrate: ambiguous pose, best-guess set\n");
	}
}

void UART_onInput(char* inputs, uint32_t size) {
	if(strcmp(inputs, "open\n") == 0 || strcmp(inputs, "open\r\n") == 0){
		if(door_open){
			UART_print("Door is already opened!\n");
		}else if(door_opening){
			UART_print("Door is already opening!\n");
		}else if(get_door_block()){
			UART_print("Cooldown Reached, wait for cooldown before continuing operation!\n");
			next_queue_action = 1;
		}else{
			open_door();
		}
	}else if(strcmp(inputs,"close\n") == 0 || strcmp(inputs, "close\r\n") == 0){
		if(door_close){
			UART_print("Door is already closed!\n");
		}else if(door_closing){
			UART_print("Door is already closing!\n");
		}else if(get_door_block()){
			UART_print("Cooldown Reached, wait for cooldown before continuing operation!\n"); 
			next_queue_action = 0;
		}else{
			close_door();
		}
	}else{
		UART_print("Invalid Input!");
		UART_print(inputs);
	}
}

int main(void) {
	System_Clock_Init();
	Motor_Init();
	SysTick_Init();

	UART1_GPIO_Init();
	UART1_Init();

	LED_Init();
	SPI1_GPIO_Init();
	SPI1_Init();
	initAcc();
	I2C_GPIO_Init();
	I2C_Initialization();

	int motor_state = 0;
	int motor_direction = 0;
	uint8_t I2C_Data_Receive;
	uint8_t I2C_Data_Send = 0x00;
	double x,y,z;
	door_closing = 0;
	door_opening = 0;
	door_open = 0;
	door_close = 0;

	calibrate_door_pose();

	while(1) {
		LED_Toggle();

		// I2C temp sensor
		I2C_SendData(I2C1, 0x48 << 1, &I2C_Data_Send, 1);
		I2C_ReceiveData(I2C1, 0x48 << 1, &I2C_Data_Receive, 1);
		int temperature = (int8_t)I2C_Data_Receive;

		// SPI accel
		readValues(&x, &y, &z);
		
		door_close = (y < -0.85f);
		door_open = (z > 0.85f);
		
		sprintf(buffer, "%d\n", temperature);
		UART_print(buffer);

		if(!door_opening && !door_closing && !get_door_block()){
			if(temperature > 27 && door_close){
				UART_print("Temperature too high. ");
				open_door();
			}
			else if(temperature < 24 && door_open){
				UART_print("Temperature too low. ");
				close_door();
			}
		}

		if(!get_door_block() && next_queue_action != -1){
			UART_print("Cooldown completed. ");
			if (next_queue_action == 0){
				close_door();
			}else{
				open_door();
			}
			next_queue_action = -1; // reset
		}

		if (door_opening) {
			motor_direction = 1;
			motion_guard_ticks++;
			if (motion_guard_ticks > 5 && door_open) { // allow a few ticks before trusting accel
				UART_print("Opened Door!\n");
				motor_state   = 0;
				door_opening  = 0;
				motor_direction = 0;
				motion_guard_ticks = 0;
			} else {
				block_door();
				motor_state = 1;
			}
		} else if (door_closing) {
			motor_direction = -1;
			motion_guard_ticks++;
			if (motion_guard_ticks > 5 && door_close) {
				UART_print("Closed Door!\n");
				motor_state   = 0;
				door_closing  = 0;
				motor_direction = 0;
				motion_guard_ticks = 0;
			} else {
				block_door();
				motor_state = 1;
			}
		} else {
			motor_direction = 0;
			motion_guard_ticks = 0;
		}

		setDire(motor_direction);
		delay(200);
	}
}