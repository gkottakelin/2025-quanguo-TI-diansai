#include "stm32f4xx.h"                  // Device header
#include "TIM3.h"
#include "TIM5.h"
#include "board.h"

#define X_step GPIOD_Pin_12
#define Y_step GPIOD_Pin_13
#define Z_step GPIOD_Pin_14
#define A_step GPIOD_Pin_15

#define X_DIR GPIOB_Pin_12
#define Y_DIR GPIOB_Pin_13
#define Z_DIR GPIOB_Pin_14
#define A_DIR GPIOB_Pin_15

int timer3 = 0 ;//毫秒定时器计数
int timer5 = 0 ;//毫秒定时器计数

void bujin_dir_init()
{
	//初始化步进电机DIR口，默认高电平
	GPIO_InitTypeDef  GPIO_InitStructure;
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13 ;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOB,&GPIO_InitStructure);
	
	GPIO_SetBits(GPIOB, GPIO_Pin_12);//x_dir
	GPIO_SetBits(GPIOB, GPIO_Pin_13);//y_dir
}

	
void bujin_x_init()
{	
	GPIO_InitTypeDef  GPIO_InitStructure;
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4,  ENABLE);  
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);  

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 ;        
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;      
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	
	GPIO_Init(GPIOD, &GPIO_InitStructure);
	
	GPIO_PinAFConfig(GPIOD, GPIO_PinSource12, GPIO_AF_TIM4);
//	GPIO_PinAFConfig(GPIOD, GPIO_PinSource13, GPIO_AF_TIM4);
	
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;

	//频率=1000000/period  //1500hz为2秒左右一圈，预估2000hz为最大限幅，20hz为最小限幅
	//pid以error绝对值计算，以error正负值控制正反转
	TIM_TimeBaseStructure.TIM_Period = 10000-1; 
	TIM_TimeBaseStructure.TIM_Prescaler =168 - 1; 
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; 
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	
	TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);
	
	TIM_OCInitTypeDef  TIM_OCInitStructure;
	
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; 
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High; 

	TIM_OC1Init(TIM4, &TIM_OCInitStructure);
//	TIM_OC2Init(TIM4, &TIM_OCInitStructure);

	TIM_OC1PreloadConfig(TIM4, TIM_OCPreload_Enable); 
//	TIM_OC2PreloadConfig(TIM4, TIM_OCPreload_Enable);  

	TIM4->CCR1=5000;
	
	TIM_Cmd(TIM4, DISABLE);
	
}


void bujin_y_init()
{
	GPIO_InitTypeDef  GPIO_InitStructure;
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM12,  ENABLE);  
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);  

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14 ;        
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;      
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource14, GPIO_AF_TIM12);
	
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;

	//频率=1000000/period  //1500hz为2秒左右一圈，预估2000hz为最大限幅，20hz为最小限幅
	//pid以error绝对值计算，以error正负值控制正反转
	TIM_TimeBaseStructure.TIM_Period = 10000-1; 
	TIM_TimeBaseStructure.TIM_Prescaler =84 - 1; 
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; 
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	
	TIM_TimeBaseInit(TIM12, &TIM_TimeBaseStructure);
	
	TIM_OCInitTypeDef  TIM_OCInitStructure;
	
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; 
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High; 

	TIM_OC1Init(TIM12, &TIM_OCInitStructure);
//	TIM_OC2Init(TIM4, &TIM_OCInitStructure);

	TIM_OC1PreloadConfig(TIM12, TIM_OCPreload_Enable); 
//	TIM_OC2PreloadConfig(TIM4, TIM_OCPreload_Enable);  

	TIM12->CCR1=5000;
	
	TIM_Cmd(TIM12, DISABLE);
}


void x_open()
{
	TIM_Cmd(TIM4, ENABLE);
}

void x_close()
{
	TIM_Cmd(TIM4, DISABLE);
}

void y_open()
{
	TIM_Cmd(TIM12, ENABLE);
}

void y_close()
{
	TIM_Cmd(TIM12, DISABLE);
}


void x_speed(int16_t speed1)
{
	if(GPIO_ReadOutputDataBit(GPIOB,GPIO_Pin_12))
	{
		if(speed1<0)
		{GPIO_ResetBits(GPIOB, GPIO_Pin_12);
		speed1 =-speed1;}
	}
	if(!GPIO_ReadOutputDataBit(GPIOB,GPIO_Pin_12))
	{
		if(speed1<0)
		{GPIO_SetBits(GPIOB, GPIO_Pin_12);
		speed1=-speed1;}
	}
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;

	//频率=1000000/period  //1500hz为2秒左右一圈，预估2000hz为最大限幅，20hz为最小限幅
	//pid以error绝对值计算，以error正负值控制正反转
	TIM_TimeBaseStructure.TIM_Period = (uint16_t)(1000000/speed1); 
	TIM_TimeBaseStructure.TIM_Prescaler =168 - 1; 
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; 
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	
	TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);
	
	TIM4->CCR1=(uint16_t)(1000000/speed1/2);

}

void x_shun()
{
	GPIO_SetBits(GPIOB, GPIO_Pin_12);//x_dir
}

void x_ni()
{
	GPIO_ResetBits(GPIOB, GPIO_Pin_12);//x_dir
}


void y_speed(uint16_t speed2)
{
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;

	//频率=1000000/period  //1500hz为2秒左右一圈，预估2000hz为最大限幅，20hz为最小限幅
	//pid以error绝对值计算，以error正负值控制正反转
	TIM_TimeBaseStructure.TIM_Period = (uint16_t)(1000000/speed2); 
	TIM_TimeBaseStructure.TIM_Prescaler =84 - 1; 
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; 
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	
	TIM_TimeBaseInit(TIM12, &TIM_TimeBaseStructure);
	
	TIM12->CCR1=(uint16_t)(1000000/speed2/2);

}

void y_shang()
{
	GPIO_ResetBits(GPIOB, GPIO_Pin_13);//x_dir
}

void y_xia()
{
	GPIO_SetBits(GPIOB, GPIO_Pin_13);//x_dir
}


uint8_t x_flag = 0 ;
uint8_t y_flag = 0 ;
uint8_t x_stop_flag = 0,y_stop_flag = 0;//当为1时，定角停止

void bujin_x_dingjiao(float tar_angle,int tar_ms, uint8_t ab )//ab正为顺时针，ab负为逆时针
{
	float maichong = 0;
	int period = 0;
	maichong = (tar_angle / 1.8)*16;
	period = tar_ms*1000 / (int)maichong ;
	
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;

	//频率=1000000/period  //1500hz为2秒左右一圈，预估2000hz为最大限幅，20hz为最小限幅
	//pid以error绝对值计算，以error正负值控制正反转
	TIM_TimeBaseStructure.TIM_Period = period-1; 
	TIM_TimeBaseStructure.TIM_Prescaler =168 - 1; 
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; 
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	
	TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);
	
	TIM4->CCR1 = period / 2 ;
	
	if(ab > 0 )
	{	x_shun();}
	
	if(ab < 0 )
	{	x_ni();}
	
	if(x_flag == 0)
	{
		timer5 = 0;
		TIM_Cmd(TIM5,ENABLE);
//		TIM_Cmd(TIM4, ENABLE);
		timer5 = 0;
		x_flag = 1;
	}
	
	if( timer5 >= tar_ms )
	{
//		TIM_Cmd(TIM4, DISABLE);
		TIM_Cmd(TIM5,DISABLE);
		x_flag = 0 ;
//		delay_1ms(5000);
		
	}

}


void bujin_y_dingjiao(float tar_angle,int tar_ms, uint8_t ab )//ab正为向上转，ab负为向下转
{
	float maichong = 0;
	int period = 0;
	maichong = (tar_angle / 1.8)*16;
	period = tar_ms*1000 / (int)maichong ;
	
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;

	//频率=1000000/period  //1500hz为2秒左右一圈，预估2000hz为最大限幅，20hz为最小限幅
	//pid以error绝对值计算，以error正负值控制正反转
	TIM_TimeBaseStructure.TIM_Period = period-1; 
	TIM_TimeBaseStructure.TIM_Prescaler =84 - 1; 
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; 
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; 
	
	TIM_TimeBaseInit(TIM12, &TIM_TimeBaseStructure);
	
	TIM12->CCR1 = period / 2 ;
	
	if(ab > 0 )
	{	y_shang();}
	
	if(ab < 0 )
	{	y_xia();}
	
	if(y_flag == 0)
	{
		timer3 = 0;
		TIM_Cmd(TIM3,ENABLE);
		TIM_Cmd(TIM12, ENABLE);
		timer3 = 0;
		y_flag = 1;
	}
	
	if( timer3*10 >= tar_ms )
	{
		TIM_Cmd(TIM12, DISABLE);
		TIM_Cmd(TIM3,DISABLE);
		y_flag = 0 ;
//		delay_1ms(5000);
		
	}

}


uint8_t get_x_flag()
{
	return x_flag;
}
	


uint8_t get_y_flag()
{
	return y_flag;
}
	

void set_x_stop_flag(uint8_t a)
{
	x_stop_flag = a;
}

void set_y_stop_flag(uint8_t a)
{
	y_stop_flag = a;
}


void TIM3_IRQHandler()
{
	if(TIM_GetITStatus(TIM3,TIM_IT_Update) == SET)
		{
			timer3++;

		}
		TIM_ClearITPendingBit(TIM3,TIM_IT_Update);
}

void TIM5_IRQHandler()
{
	if(TIM_GetITStatus(TIM5,TIM_IT_Update) == SET)
		{
			timer5++;

		}
		TIM_ClearITPendingBit(TIM5,TIM_IT_Update);
}


