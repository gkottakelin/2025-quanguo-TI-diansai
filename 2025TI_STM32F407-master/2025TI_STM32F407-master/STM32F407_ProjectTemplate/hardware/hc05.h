/*
 * 立创开发板软硬件资料与相关扩展板软硬件资料官网全部开源
 * 开发板官网：www.lckfb.com
 * 技术支持常驻论坛，任何技术问题欢迎随时交流学习
 * 立创论坛：https://oshwhub.com/forum
 * 关注bilibili账号：【立创开发板】，掌握我们的最新动态！
 * 不靠卖板赚钱，以培养中国工程师为己任
 * 

 Change Logs:
 * Date           Author       Notes
 * 2024-03-18     LCKFB-LP    first version
 */
#ifndef _BSP_ULTRASONIC_H_
#define _BSP_ULTRASONIC_H_

#include "stm32f4xx.h"

#define RCC_SR04 	RCC_AHB1Periph_GPIOC
#define PORT_SR04 	GPIOC

#define GPIO_TRIG 	GPIO_Pin_10
#define GPIO_ECHO 	GPIO_Pin_11

#define RCC_TIMER			RCC_APB1Periph_TIM3
#define PORT_TIMER			TIM3

#define TIMER_IRQ			TIM3_IRQn
#define	TIMER_IRQHandler	TIM3_IRQHandler 

#define SR04_TRIG(x)		GPIO_WriteBit( PORT_SR04, GPIO_TRIG, x?Bit_SET:Bit_RESET)
#define SR04_ECHO()			GPIO_ReadInputDataBit( PORT_SR04, GPIO_ECHO )

void Ultrasonic_Init(void);//超声波初始化 
float Hcsr04GetLength(void );//获取超声波测距的距离

#endif

