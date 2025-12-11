/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */

#include "UART.h"
#include "DMA.h"
#include <string.h>
#include <stdio.h>

static volatile DMA_Channel_TypeDef * tx;
static volatile uint8_t data_t_0[IO_SIZE];
static volatile uint8_t data_t_1[IO_SIZE];
static volatile uint8_t *active = data_t_0;
static volatile uint8_t *pending = data_t_1;
static volatile uint8_t pending_size = 0;

static volatile char rx_buffer[IO_SIZE];
static volatile uint8_t rx_index = 0;
static volatile uint8_t new_line_received = 0;

void transfer_data(char ch);
void on_complete_transfer(void);

void on_complete_transfer(void) {
		tx->CCR &= ~DMA_CCR_EN;
    if (pending_size > 0) {
        volatile uint8_t *tmp = active;
        active = pending;
        pending = tmp;

        tx->CMAR = (uint32_t)active;
        tx->CNDTR = pending_size;

        tx->CCR |= DMA_CCR_EN;

        pending_size = 0;
    }
}

void DMA1_Channel7_IRQHandler(void) {
    if (DMA1->ISR & DMA_ISR_TCIF7) {
        DMA1->IFCR |= DMA_IFCR_CTCIF7;
        on_complete_transfer();
    }
}

void DMA1_Channel4_IRQHandler(void) {
    if (DMA1->ISR & DMA_ISR_TCIF4) {
        DMA1->IFCR |= DMA_IFCR_CTCIF4;
        on_complete_transfer();
    }
}

void UART_print(char* data) {
    uint32_t len = strlen(data);
    if (len == 0 || len >= IO_SIZE) return;

    if (!(tx->CCR & DMA_CCR_EN)) {
        // DMA idle, start transfer immediately
        memcpy((void*)active, data, len);
        tx->CMAR = (uint32_t)active;
        tx->CNDTR = len;
        tx->CCR |= DMA_CCR_EN;
    } else {
        // DMA busy, store in pending buffer
        memcpy((void*)pending, data, len);
        pending_size = len;
    }
}

void UART1_print(char* data) {
    UART_print(data);
}

void transfer_data(char ch) {
    if (rx_index < IO_SIZE - 1) {
        rx_buffer[rx_index++] = ch;

        if (ch == '\n') {
            rx_buffer[rx_index] = '\0'; // null terminate
            new_line_received = 1;
						UART_onInput((char*)rx_buffer, rx_index);
            rx_index = 0;
        }
    } else {
        // buffer overflow
        rx_index = 0;
    }
}


// -------------------- USART IRQ Handlers -------------------- //
void USART1_IRQHandler(void){
    if (USART1->ISR & USART_ISR_RXNE) {
        char c = USART1->RDR;
        transfer_data(c);
    }
}

void USART2_IRQHandler(void){
    if (USART2->ISR & USART_ISR_RXNE) {
        char c = USART2->RDR;
        transfer_data(c);
    }
}

// -------------------- UART Init Functions -------------------- //

void USART_Init(USART_TypeDef* USARTx) {
	USARTx->CR1 &= ~USART_CR1_UE;

	USARTx->CR1 &= ~(USART_CR1_M1 | USART_CR1_M0);
	USARTx->CR1 &= ~USART_CR1_OVER8;

	USARTx->CR2 &= ~(USART_CR2_STOP_1 | USART_CR2_STOP_0);

	USARTx->BRR = 80000000 / 9600;

    USARTx->CR1 |= USART_CR1_TE;

    USARTx->CR1 |= USART_CR1_RE;

    USARTx->CR1 |= USART_CR1_UE;
}

void UART1_Init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    RCC->CCIPR &= ~RCC_CCIPR_USART1SEL;
    RCC->CCIPR |= 1UL << RCC_CCIPR_USART1SEL;
	
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
	
    USART1->CR1 &= ~USART_CR1_UE;
    
    USART1->CR1 &= ~(USART_CR1_M1 | USART_CR1_M0);
    USART1->CR1 &= ~USART_CR1_OVER8;               
    USART1->CR2 &= ~(USART_CR2_STOP_1 | USART_CR2_STOP_0);
    USART1->BRR = 80000000 / 9600;                  
    USART1->CR1 |= USART_CR1_TE | USART_CR1_RE;

    tx = DMA1_Channel4;
    tx->CCR &= ~DMA_CCR_EN;
    tx->CPAR = (uint32_t)&(USART1->TDR);
    tx->CMAR = (uint32_t)active;
    tx->CCR &= ~(DMA_CCR_MSIZE | DMA_CCR_PSIZE);
    tx->CCR |= DMA_CCR_MINC | DMA_CCR_DIR | DMA_CCR_TCIE;
		DMA1_CSELR->CSELR &= ~(0xF << 12);
		DMA1_CSELR->CSELR |= 2UL << 12; // set to usart1 tx map dma (request 2)

    USART1->CR3 |= USART_CR3_DMAT;
    USART1->CR1 |= USART_CR1_RXNEIE;
	
    USART1->CR1 |= USART_CR1_UE;
    
    NVIC_EnableIRQ(USART1_IRQn);
    NVIC_SetPriority(USART1_IRQn, 0);
    NVIC_EnableIRQ(DMA1_Channel4_IRQn);
    NVIC_SetPriority(DMA1_Channel4_IRQn, 0);
}



void UART2_Init(void) {
    RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;
    RCC->CCIPR &= ~RCC_CCIPR_USART2SEL;
    RCC->CCIPR |= 1UL << RCC_CCIPR_USART2SEL;
	
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
		USART_Init(USART2);
	
    tx = DMA1_Channel7;
    tx->CCR &= ~DMA_CCR_EN;
    tx->CPAR = (uint32_t)&(USART2->TDR);
    tx->CMAR = (uint32_t)active;
    tx->CCR &= ~(DMA_CCR_MSIZE | DMA_CCR_PSIZE);
    tx->CCR |= DMA_CCR_MINC | DMA_CCR_DIR | DMA_CCR_TCIE;
		DMA1_CSELR->CSELR &= ~(0xF << 24);
		DMA1_CSELR->CSELR |= 2UL << 24; // set to usart2 tx map dma (request 2)

    USART2->CR3 |= USART_CR3_DMAT;
    USART2->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
		USART2->CR1 |= USART_CR1_RXNEIE;
	
		NVIC_EnableIRQ(USART2_IRQn);
		NVIC_SetPriority(USART2_IRQn, 0);
		NVIC_EnableIRQ(DMA1_Channel7_IRQn);
		NVIC_SetPriority(DMA1_Channel7_IRQn, 0);
}

void UART1_GPIO_Init(void) {
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;

    GPIOB->MODER &= ~(GPIO_MODER_MODE6 | GPIO_MODER_MODE7);
    GPIOB->MODER |= (GPIO_MODER_MODE6_1 | GPIO_MODER_MODE7_1);

    GPIOB->AFR[0] &= ~(GPIO_AFRL_AFSEL6 | GPIO_AFRL_AFSEL7);
    GPIOB->AFR[0] |= (GPIO_AFRL_AFSEL6_0 | GPIO_AFRL_AFSEL6_1 | GPIO_AFRL_AFSEL6_2);
    GPIOB->AFR[0] |= (GPIO_AFRL_AFSEL7_0 | GPIO_AFRL_AFSEL7_1 | GPIO_AFRL_AFSEL7_2);

    GPIOB->OSPEEDR |= (GPIO_OSPEEDR_OSPEED6 | GPIO_OSPEEDR_OSPEED7);
    
    GPIOB->OTYPER &= ~(GPIO_OTYPER_OT6 | GPIO_OTYPER_OT7);
    
    GPIOB->PUPDR &= ~(GPIO_PUPDR_PUPD6 | GPIO_PUPDR_PUPD7);
    GPIOB->PUPDR |= (GPIO_PUPDR_PUPD6_0 | GPIO_PUPDR_PUPD7_0);
}

void UART2_GPIO_Init(void) {
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

	GPIOA->MODER &= ~(GPIO_MODER_MODE2 | GPIO_MODER_MODE3);
	GPIOA->MODER |= (GPIO_MODER_MODE2_1 | GPIO_MODER_MODE3_1);

	GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2 | GPIO_AFRL_AFSEL3);
	GPIOA->AFR[0] |= (GPIO_AFRL_AFSEL2_0 | GPIO_AFRL_AFSEL2_1 | GPIO_AFRL_AFSEL2_2);         
	GPIOA->AFR[0] |= (GPIO_AFRL_AFSEL3_0 | GPIO_AFRL_AFSEL3_1 | GPIO_AFRL_AFSEL3_2);

    GPIOA->OSPEEDR &= ~GPIO_OSPEEDER_OSPEEDR2;
	GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED2;

    GPIOA -> OSPEEDR &= ~GPIO_OSPEEDER_OSPEEDR3;
	GPIOA -> OSPEEDR |= GPIO_OSPEEDER_OSPEEDR3;

    GPIOA -> OTYPER &= ~GPIO_OTYPER_OT2;

    GPIOA -> OTYPER &= ~GPIO_OTYPER_OT3;

    GPIOA -> PUPDR &= ~GPIO_PUPDR_PUPD2;
	GPIOA -> PUPDR |= GPIO_PUPDR_PUPD2_0;
	GPIOA -> PUPDR &= ~GPIO_PUPDR_PUPD3;
	GPIOA -> PUPDR |= GPIO_PUPDR_PUPD3_0;
}
