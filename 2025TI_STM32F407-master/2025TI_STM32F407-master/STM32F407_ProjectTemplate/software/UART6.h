#ifndef __UART6_H
#define __UART6_H

#include "stm32f4xx.h"                  // Device header

#include "stdint.h"
void usart6_init(uint32_t baudrate);

void Uart6Send(unsigned char *p_data, unsigned int uiSize);


#endif

