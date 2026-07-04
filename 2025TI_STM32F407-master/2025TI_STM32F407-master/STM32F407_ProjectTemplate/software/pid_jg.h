
#include "stm32f4xx.h"                  // Device header

#ifndef __pid_jg_H
#define __pid_jg_H

void pid_init(uint8_t key);
void fangxiang_change(int DX,int DY);
float pid1(int16_t speed1,int DX);
float pid2(int16_t speed2,int DY);

float pid_jiao(float ACC);
float pid3(int16_t speed1,int DX);


#endif
