#include "uart.h"

//clock AHB1ENR register
#define GPIOAEN	(1U<<0)
#define DMA1EN (1U<<21)

//peripheral clock APB1ENR register
#define USART2EN (1<< 17)

#define UART_BAUDRATE 115200
#define CLK 16000000 //using the HSI (internal oscillator)

//USART2 control registers
#define CR1_UE	(1U<<13)
#define CR1_TE (1U<<3)
#define CR1_RE (1U<<2)
#define CR1_TCIE (1U<<6)
#define CR3_DMAT (1U<<7)
#define CR3_DMAR (1U<<6)

//USART2 status register
#define SR_TC	(1U<<6)

//DMA1 stream control register
#define SCR_EN	(1U<<0)
#define SCR_MINC (1U<<10)
#define SCR_TCIE (1U<<4)
#define SCR_CIRC (1U<<8)

//DMA1 high interrupt flag clear register stream 5
#define CDMEIF5	(1U<<8)
#define CTEIF5 (1U<<9)
#define CTCIF5 (1U<<11)

//DMA1 high interrupt flag clear register stream 6
#define CDMEIF6 (1U<<18)
#define CTEIF6 (1U<<19)
#define CTCIF6 (1U<<21)

//DMA1 high interrupt status register stream 6
#define TCIF6 (1<<21)

//DMA1 high interrupt status register stream 5
#define TCIF5 (1<<11)



char uart_data_buffer[UART_DATA_BUFF_SIZE];
volatile uint8_t g_rx_cmplt;
volatile uint8_t g_tx_cmplt;

static uint16_t compute_uart_bd(uint32_t periph_clk, uint32_t baudrate);
static void uart_set_baudrate(uint32_t periph_clk, uint32_t baudrate);



void usart2_debug_init(void){
	//clock access to gpioa
		RCC->AHB1ENR |= GPIOAEN;

	//USART2 TX: PA2; USART2 RX: PA3
	//set PA2 bits [2(2)+1: 2(2)] to alternate function [10]
		GPIOA->MODER |= (1U<<5);
		GPIOA->MODER &= ~(1U<<4);
	//set PA3 bits [2(3)+1: 2(3)] to alternate function [10]
		GPIOA->MODER |= (1U<<7);
		GPIOA->MODER &= ~(1U<<6);

	//alternate function register lower register
	//configuration: USART2 = AF7: 0111 for PA2 bits [8...11]
	GPIOA->AFR[0] &= ~(1U<<11);
	GPIOA->AFR[0] |= (1U<<10);
	GPIOA->AFR[0] |= (1U<<9);
	GPIOA->AFR[0] |= (1U<<8);

	//configuration: USART2 = AF7: 0111 for PA3 bits [12...15]
	GPIOA->AFR[0] &= ~(1U<<15);
	GPIOA->AFR[0] |= (1U<<14);
	GPIOA->AFR[0] |= (1U<<13);
	GPIOA->AFR[0] |= (1U<<12);

	//Configure uart module
	//clock access to USART6
	RCC->APB1ENR |= USART2EN;

	//set baudrate
	 uart_set_baudrate(CLK, UART_BAUDRATE);

	 //enable DMA for TX and RX
	 USART2->CR3 = CR3_DMAT | CR3_DMAR;

	 //set transfer direction
	 USART2->CR1 |= (CR1_TE | CR1_RE);

	 //clear transfer complete flag from status register
	 USART2->SR &= ~SR_TC;

	 //enable transfer complete interrupt
	 USART2->CR1 |= CR1_TCIE;

	 //enable uart
	 USART2->CR1 |= CR1_UE;

	 //allow USART2 interrupts in Nested Vectored Interrupt Controller (NVIC)
	 NVIC_EnableIRQ(USART2_IRQn);

}


void dma1_init(void){
	//clock access to DMA 2
	RCC->AHB1ENR |= DMA1EN;

	//allow DMA1 Stream5 (USART2_RX) in NVIC
	NVIC_EnableIRQ(DMA1_Stream5_IRQn);
	//allow DMA1 Stream6 (USART2_TX) in NVIC
	NVIC_EnableIRQ(DMA1_Stream6_IRQn);
}

//uart bd = (periph/baudrate) rounded up
static uint16_t compute_uart_bd(uint32_t periph_clk, uint32_t baudrate){
	return ((periph_clk + (baudrate/2U))/baudrate);
}

static void uart_set_baudrate(uint32_t periph_clk, uint32_t baudrate){
	USART2->BRR = compute_uart_bd(periph_clk, baudrate);
}


void dma1_stream5_uart_rx_config(void){
	//disable DMA stream
	DMA1_Stream5->CR &= ~SCR_EN;

	//tiny polling to make sure stream is fully stopped
	while((DMA1_Stream5->CR & SCR_EN)){}

	//clear interrupt flags for stream 5
	DMA1->HIFCR = CDMEIF5 | CTEIF5 | CTCIF5;

	//set peripheral address
	DMA1_Stream5->PAR = (uint32_t) (&(USART2->DR));

	//set memory address
	DMA1_Stream5->M0AR = (uint32_t) (&uart_data_buffer);

	//set number of transfer
	DMA1_Stream5->NDTR = (uint32_t) UART_DATA_BUFF_SIZE;

	//select channel 4 for usart2_rx
	DMA1_Stream5->CR |= (1U<<27);
	DMA1_Stream5->CR &= ~(1U<<26);
	DMA1_Stream5->CR &= ~(1U<<25);

	//enable memory addr increment
	DMA1_Stream5->CR |= SCR_MINC;

	//enable transfer complete interrupt
	DMA1_Stream5->CR |= SCR_TCIE;

	//enable circular mode
	DMA1_Stream5->CR |= SCR_CIRC;

	//set transfer direction: periph to mem
	DMA1_Stream5->CR &=~(1U<<7);
	DMA1_Stream5->CR &=~(1U<<6);

	//enable dma stream
	DMA1_Stream5->CR |= SCR_EN;

}


void dma1_stream6_uart_tx_config(uint32_t msg_to_snd, uint32_t msg_len){
	//disable DMA stream
		DMA1_Stream6->CR &= ~SCR_EN;

		//tiny polling to make sure stream is fully stopped
		while((DMA1_Stream6->CR & SCR_EN)){}

		//clear interrupt flags for stream 6
		DMA1->HIFCR = CDMEIF6 | CTEIF6 | CTCIF6;

		//set peripheral address
		DMA1_Stream6->PAR = (uint32_t) (&(USART2->DR));

		//set memory address
		DMA1_Stream6->M0AR = msg_to_snd;

		//set number of transfer
		DMA1_Stream6->NDTR = msg_len;

		//select channel 4 for usart2_tx
		DMA1_Stream6->CR |= (1U<<27);
		DMA1_Stream6->CR &= ~(1U<<26);
		DMA1_Stream6->CR &= ~(1U<<25);

		//enable memory addr increment
		DMA1_Stream6->CR |= SCR_MINC;

		//enable transfer complete interrupt
		DMA1_Stream6->CR |= SCR_TCIE;


		//set transfer direction: mem to periph
		DMA1_Stream6->CR &=~(1U<<7);
		DMA1_Stream6->CR |= (1U<<6);

		//enable dma stream
		DMA1_Stream6->CR |= SCR_EN;
}

void DMA1_Stream6_IRQHandler(void){
	if(DMA1->HISR & TCIF6){
		g_tx_cmplt = 1;
		//clear transfer complete interrupt flag for tx
		DMA1->HIFCR |= CTCIF6;
	}
}

void DMA1_Stream5_IRQHandler(void){
	if(DMA1->HISR & TCIF5){
		g_rx_cmplt = 1;
		//clear transfer complete interrupt flag for rx
		DMA1->HIFCR |= CTCIF5;
	}
}

void USART2_IRQHandler(void){

USART2->SR &= ~SR_TC;
}

