#include "stm32f4xx.h"                  // Device header
#include "track.h"

#define PORT_MOTOR_PWM GPIOA
#define GPIO_L_MOTOR_PWMA GPIO_Pin_0
#define GPIO_L_MOTOR_PWMB GPIO_Pin_2
#define GPIO_R_MOTOR_PWMA GPIO_Pin_1
#define GPIO_R_MOTOR_PWMB GPIO_Pin_3



void MOTOR_Init(uint16_t pre,uint16_t per)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM5,  ENABLE);  
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);  
	
	GPIO_InitTypeDef GPIO_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	GPIO_InitStructure.GPIO_Pin = GPIO_L_MOTOR_PWMA|GPIO_L_MOTOR_PWMB|GPIO_R_MOTOR_PWMA|GPIO_R_MOTOR_PWMB;        
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;      
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource0, GPIO_AF_TIM5);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource1, GPIO_AF_TIM5);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_TIM5);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_TIM5);
	
	
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	

	TIM_TimeBaseStructure.TIM_Period = 1000 ; 
	TIM_TimeBaseStructure.TIM_Prescaler =168 - 1; //周期为2ms，读取速度对应的pwm重装值小于速度值一半，再利用pid限幅
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; 
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	
	TIM_TimeBaseInit(TIM5, &TIM_TimeBaseStructure);
	
	TIM_OCInitTypeDef  TIM_OCInitStructure;
	
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; 
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High; 

	TIM_OC1Init(TIM5, &TIM_OCInitStructure);
	TIM_OC2Init(TIM5, &TIM_OCInitStructure);
	TIM_OC3Init(TIM5, &TIM_OCInitStructure);
	TIM_OC4Init(TIM5, &TIM_OCInitStructure);

	TIM_OC1PreloadConfig(TIM5, TIM_OCPreload_Enable); 
	TIM_OC2PreloadConfig(TIM5, TIM_OCPreload_Enable); 
	TIM_OC3PreloadConfig(TIM5, TIM_OCPreload_Enable); 
	TIM_OC4PreloadConfig(TIM5, TIM_OCPreload_Enable); 
	
	TIM_ITConfig(TIM5 , TIM_IT_Update , ENABLE);
	
	NVIC_InitStructure.NVIC_IRQChannel = TIM5_IRQn ;
	NVIC_InitStructure.NVIC_IRQChannelCmd = 0x01;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x02;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = ENABLE;
	
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_Cmd(TIM5, ENABLE); 
}

void L_go(uint16_t cont1)
{
	TIM_SetCompare1(TIM5, cont1 );
	TIM_SetCompare3(TIM5, 0 );
}

void R_go(uint16_t cont2)
{
	TIM_SetCompare4(TIM5, cont2 );
	TIM_SetCompare2(TIM5, 0 );

}

void L_back(uint16_t cont1)
{
	TIM_SetCompare1(TIM5, 0 );
	TIM_SetCompare3(TIM5, cont1 );
}

void R_back(uint16_t cont2)
{
	TIM_SetCompare1(TIM5, cont2 );
	TIM_SetCompare3(TIM5, 0 );
}








