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
#include "UART.h"
#include "motor.h"
#include <stdio.h>

	int main(void) {
	char ch;
	// Switch System Clock = 80 MHz
	System_Clock_Init(); 
	Motor_Init();
	SysTick_Init();
	UART2_GPIO_Init();
	UART2_Init();
	USART_Init(USART2);
	setDire(0);
	
	printf("Program Starts.\n");
	printf("Enter c/C for clockwise, a/A for counterclockwise, s/S for stop.\n");

while(1) {
    ch = (char)USART_Read(USART2);

    if (ch == '\r' || ch == '\n') {
        continue;
    }

    switch (ch) {
        case 'c':
        case 'C':
            setDire(1);
            printf("Direction: CW\r\n");
            break;
        case 'a':
        case 'A':
            setDire(-1);
            printf("Direction: CCW\r\n");
            break;
        case 's':
        case 'S':
        case '0':
            setDire(0);
            printf("Direction: STOP\r\n");
            break;
        default:
            printf("Unknown command '%c'. Use c/C, a/A, s/S.\r\n", ch);
            break;
    }
}

}


