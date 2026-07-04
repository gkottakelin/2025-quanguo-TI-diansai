#include "stm32f4xx.h"                  // Device header


#ifndef _BSP_TB6612_H

#define _BSP_TB6612_H


void MOTOR_Init(uint16_t pre,uint16_t per);
void L_go(uint16_t cont1);
void R_go(uint16_t cont2);
void L_back(uint16_t cont1);
void R_back(uint16_t cont2);
	



#endif  


