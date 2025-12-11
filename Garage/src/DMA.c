/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */

 #include "DMA.h"
 #include "SysTimer.h"
 
 void DMA_Init_UARTx(DMA_Channel_TypeDef * tx, USART_TypeDef * uart) {
	 RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
 
	 if (tx == DMA1_Channel7) {
		 DMA1_CSELR->CSELR &= ~(0xFU << 24);
		 DMA1_CSELR->CSELR |=  (0x2U << 24);
	 } else if (tx == DMA1_Channel4) {
		 DMA1_CSELR->CSELR &= ~(0xFU << 12);
		 DMA1_CSELR->CSELR |=  (0x2U << 12);
	 }
	 
	 tx->CCR &= ~DMA_CCR_EN;
	 tx->CCR &= ~(DMA_CCR_MEM2MEM | DMA_CCR_CIRC | DMA_CCR_PINC);
 
	 tx->CCR &= ~DMA_CCR_DIR;
	 tx->CCR |= DMA_CCR_DIR;
 
	 tx->CCR &= ~(DMA_CCR_MSIZE | DMA_CCR_PSIZE);
	 tx->CCR |= DMA_CCR_MINC;
 
	 tx->CCR &= ~DMA_CCR_PL;
	 tx->CCR |= DMA_CCR_PL_1;
 
	 tx->CCR |= DMA_CCR_TCIE;
 
	 tx->CPAR = (uint32_t)&(uart->TDR);

	 uart->CR3 |= USART_CR3_DMAT;
 }
 