#ifndef UART_H_
#define UART_H_
#include "stm32f4xx.h"

#define UART_DATA_BUFF_SIZE 5


//set USART6 as the uart protocol for printing on the serial terminal
void usart2_debug_init(void);
void dma1_init(void);
void dma1_stream5_uart_rx_config(void);
void dma1_stream6_uart_tx_config(uint32_t msg_to_snd, uint32_t msg_len);

#endif
