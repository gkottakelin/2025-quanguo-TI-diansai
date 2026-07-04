#include <stdio.h>
#include "stm32f4xx.h"                  // Device header

#include "misc.h"
#include "wit_c_sdk.h"


void usart6_init(uint32_t baudrate)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE);
	
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource6,GPIO_AF_USART6);//IO口用作串口引脚要配置复用模式
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource7,GPIO_AF_USART6);
	
	GPIO_StructInit(&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin           = GPIO_Pin_6;//TX引脚
	GPIO_InitStructure.GPIO_Mode          = GPIO_Mode_AF;//IO口用作串口引脚要配置复用模式
	GPIO_InitStructure.GPIO_Speed         = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType         = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd          = GPIO_PuPd_UP;
	GPIO_Init(GPIOC,&GPIO_InitStructure);

	GPIO_StructInit(&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin           = GPIO_Pin_7;//RX引脚
	GPIO_InitStructure.GPIO_Mode          = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Speed         = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType         = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd          = GPIO_PuPd_UP;
	GPIO_Init(GPIOC,&GPIO_InitStructure);
	
	USART_InitTypeDef USART_InitStructure;//定义配置串口的结构体变量

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART6, ENABLE);//开启串口2的时钟

	USART_DeInit(USART6);//大概意思是解除此串口的其他配置

	USART_StructInit(&USART_InitStructure);
	USART_InitStructure.USART_BaudRate              = baudrate;//设置波特率
	USART_InitStructure.USART_WordLength            = USART_WordLength_8b;//字节长度为8bit
	USART_InitStructure.USART_StopBits              = USART_StopBits_1;//1个停止位
	USART_InitStructure.USART_Parity                = USART_Parity_No ;//没有校验位
	USART_InitStructure.USART_Mode                  = USART_Mode_Rx | USART_Mode_Tx;//将串口配置为收发模式
	USART_InitStructure.USART_HardwareFlowControl   = USART_HardwareFlowControl_None; //不提供流控 
	USART_Init(USART6,&USART_InitStructure);//将相关参数初始化给串口2
	
	USART_ClearFlag(USART6,USART_FLAG_RXNE);//初始配置时清除接受置位

	USART_ITConfig(USART6, USART_IT_RXNE, ENABLE);//初始配置接受中断

	USART_Cmd(USART6,ENABLE);//开启串口2
	
	NVIC_InitTypeDef NVIC_InitStructure;//中断控制结构体变量定义

	NVIC_InitStructure.NVIC_IRQChannel                    = USART6_IRQn;//中断通道指定为USART2
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority  = 1;//主优先级为0
	NVIC_InitStructure.NVIC_IRQChannelSubPriority         = 2;//次优先级为0
	NVIC_InitStructure.NVIC_IRQChannelCmd                 = ENABLE;//确定使能
	NVIC_Init(&NVIC_InitStructure);//初始化配置此中断通道
}
	

void USART6_IRQHandler(void)
{
	unsigned char ucTemp;
	if(USART_GetITStatus(USART6, USART_IT_RXNE) != RESET)
	{
		ucTemp = USART_ReceiveData(USART6);
		WitSerialDataIn(ucTemp);
		USART_ClearITPendingBit(USART6, USART_IT_RXNE);
	}
}

void Uart6Send(unsigned char *p_data, unsigned int uiSize)
{	
	unsigned int i;
	for(i = 0; i < uiSize; i++)
	{
		while(USART_GetFlagStatus(USART6, USART_FLAG_TXE) == RESET);
		USART_SendData(USART6, *p_data++);		
	}
	while(USART_GetFlagStatus(USART6, USART_FLAG_TC) == RESET);
}

