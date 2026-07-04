#include "stm32f4xx.h"                  // Device header

void TIM5_init(void)
{

	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM5,ENABLE);
	
	TIM_TimeBaseStructure.TIM_Period = 1000; 
	TIM_TimeBaseStructure.TIM_Prescaler =84 - 1; //10ms÷–∂œ“ª¥Œ
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; 
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	
	TIM_TimeBaseInit(TIM5, &TIM_TimeBaseStructure);
	TIM_ITConfig(TIM5 , TIM_IT_Update , ENABLE);
	
	NVIC_InitStructure.NVIC_IRQChannel = TIM5_IRQn ;
	NVIC_InitStructure.NVIC_IRQChannelCmd = 0x01;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = ENABLE;
	
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_Cmd(TIM5,DISABLE);

}