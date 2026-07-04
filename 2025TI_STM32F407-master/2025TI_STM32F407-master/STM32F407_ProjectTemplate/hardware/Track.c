#include "stm32f4xx.h"                  // Device header
#include "stdio.h"
#include "Motor.h"
#include "pid.h"

#include <Encoder_L.h>
#include <Encoder_R.h>

#include "usart2.h"

int16_t tar1=500,tar2=500;
int LEDs;
int16_t speed1=0,speed2=0;

//int asd=0;


//void TIM5_IRQHandler(void)
//{
//	if (TIM_GetITStatus(TIM5, TIM_IT_Update) == SET)
//	{
//		speed2 = get_R_cnt();
//		speed1 = get_L_cnt();
//		asd++;
//		TIM_ClearITPendingBit(TIM5, TIM_IT_Update);
//	}
//}



void Track_Init(void)//初始化
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE,ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	
	GPIO_StructInit(&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN; 
	GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_0|GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_3;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOC,&GPIO_InitStructure);
	
//	GPIO_InitTypeDef GPIO2_InitStructure;
	GPIO_StructInit(&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_3|GPIO_Pin_4;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOE,&GPIO_InitStructure);
	
}

/*====================================
函数	：传感器状态打包函数
参数	：LED1~LED5
返回值	：LED
描述	：通过读取五个传感器的引脚状态
		 ，然后进行参数转换成一个，传输
		 到下一个调整函数
====================================*/
int Track_State(void)
{
	u16 LED_1, LED_2, LED_3, LED_4, LED_5,LED_6,LED_7,LED_8,LED;
	LED_1 = GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_3);
	LED_2 = GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_4);
	LED_3 = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_0);
	LED_4 = GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_2);
	LED_5 = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_2);
	LED_6 = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_1);
	LED_7 = GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_1);
	LED_8 = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_3);
	LED = (LED_1 * 10000000) + (LED_2 * 1000000)+ (LED_3 * 100000) + (LED_4 * 10000) + (LED_5*1000)+(LED_6*100)+(LED_7*10)+LED;
	return (LED);
}



/*====================================
函数	：运动轨迹调整函数
参数	：无
返回值	：无
描述	：通过检测引脚的状态确定此时距离
		 黑线的情况，同时做出相应命令
====================================*/

void Track_Adjust()
{
//	LEDs = Track_State();
	LEDs = get_usart2_leds();
	
	speed2 = get_R_cnt();
	speed1 = get_L_cnt();
		switch (LEDs)
		{	//左speed；右边speed2
			case 0:
			case 11111111: 
			case 11100111:
			case 11000011:
			case 10000001:{L_go(pid1(speed1,tar1));R_go(pid2(speed2,tar2));break;}//直
			case 11000111:
			case 11101111:{L_go(pid1(speed1,0.30*tar1));R_go(pid2(speed2,0.70*tar2));break;}
			case 11001111:{L_go(pid1(speed1,0.27*tar1));R_go(pid2(speed2,0.73*tar2)); break;}
			case 10000111:	
			case 00000011:{L_go(pid1(speed1,0.25*tar1));R_go(pid2(speed2,0.75*tar2)); break;}
			case 00000111:
			case 10001111:{L_go(pid1(speed1,0.24*tar1));R_go(pid2(speed2,0.76*tar2)); break;}
			case 10011111:
			case 00001111:{L_go(pid1(speed1,0.23*tar1));R_go(pid2(speed2,0.77*tar2)); break;}
			case 10111111:
			case 00011111:{L_go(pid1(speed1,0.21*tar1));R_go(pid2(speed2,0.79*tar2)); break;}
			case 00111111:{L_go(pid1(speed1,0.20*tar1));R_go(pid2(speed2,0.80*tar2)); break;}
			case 01111111:{L_go(pid1(speed1,0.17*tar1));R_go(pid2(speed2,0.83*tar2)); break;}
			case 11110111:
			case 11100011:{L_go(pid1(speed1,0.70*tar1));R_go(pid2(speed2,0.30*tar2));break;}
			case 11110011:{L_go(pid1(speed1,0.73*tar1));R_go(pid2(speed2,0.27*tar2)); break;}	
			case 11000000:
			case 11100001:{L_go(pid1(speed1,0.75*tar1));R_go(pid2(speed2,0.25*tar2)); break;}
			case 11100000:
			case 11110001:{L_go(pid1(speed1,0.76*tar1));R_go(pid2(speed2,0.24*tar2)); break;}
			case 11111001:
			case 11110000:{L_go(pid1(speed1,0.77*tar1));R_go(pid2(speed2,0.23*tar2)); break;}
			case 11111101:
			case 11111000:{L_go(pid1(speed1,0.79*tar1));R_go(pid2(speed2,0.21*tar2)); break;}
			case 11111100:{L_go(pid1(speed1,0.80*tar1));R_go(pid2(speed2,0.20*tar2)); break;}
			case 11111110:{L_go(pid1(speed1,0.83*tar1));R_go(pid2(speed2,0.17*tar2)); break;}	
			default: 	{L_go(pid1(speed1,tar1));R_go(pid2(speed2,tar2));break;} 
		
	}

}
	
/*
正常循迹数据
11100111
11000011
左转
11000111
11001111 | 10000111
10001111
10011111
00011111
00111111
01111111
右转
11100011
11110011
11110001
11111001
11111000
11111100
11111110
特殊情况
直角弯
左转00000111
右转11100000

*/
	
	


	
