#include "stm32f4xx.h"                  // Device header

#include <stdio.h>
#include <string.h>

#define usart3_tx GPIOD_Pin_8
#define usart3_rx GPIOD_Pin_9


int x_coordinate = 0;
int y_coordinate = 0;

void usart3_init(uint32_t baudrate);
void process_serial_data() ;
	
//视觉串口
void usart3_init(uint32_t baudrate)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD,ENABLE);
	
	GPIO_PinAFConfig(GPIOD,GPIO_PinSource8,GPIO_AF_USART3);//IO口用作串口引脚要配置复用模式
	GPIO_PinAFConfig(GPIOD,GPIO_PinSource9,GPIO_AF_USART3);
	
	GPIO_StructInit(&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin           = GPIO_Pin_8;//TX引脚
	GPIO_InitStructure.GPIO_Mode          = GPIO_Mode_AF;//IO口用作串口引脚要配置复用模式
	GPIO_InitStructure.GPIO_Speed         = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType         = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd          = GPIO_PuPd_UP;
	GPIO_Init(GPIOD,&GPIO_InitStructure);

	GPIO_StructInit(&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin           = GPIO_Pin_9;//RX引脚
	GPIO_InitStructure.GPIO_Mode          = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Speed         = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType         = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd          = GPIO_PuPd_UP;
	GPIO_Init(GPIOD,&GPIO_InitStructure);
	
	USART_InitTypeDef USART_InitStructure;//定义配置串口的结构体变量

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);//开启串口2的时钟

	USART_DeInit(USART3);//大概意思是解除此串口的其他配置

	USART_StructInit(&USART_InitStructure);
	USART_InitStructure.USART_BaudRate              = baudrate;//设置波特率
	USART_InitStructure.USART_WordLength            = USART_WordLength_8b;//字节长度为8bit
	USART_InitStructure.USART_StopBits              = USART_StopBits_1;//1个停止位
	USART_InitStructure.USART_Parity                = USART_Parity_No ;//没有校验位
	USART_InitStructure.USART_Mode                  = USART_Mode_Rx | USART_Mode_Tx;//将串口配置为收发模式
	USART_InitStructure.USART_HardwareFlowControl   = USART_HardwareFlowControl_None; //不提供流控 
	USART_Init(USART3,&USART_InitStructure);//将相关参数初始化给串口2
	
	USART_ClearFlag(USART3,USART_FLAG_RXNE);//初始配置时清除接受置位

	USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);//初始配置接受中断

	USART_Cmd(USART3,ENABLE);//开启串口2
	
	NVIC_InitTypeDef NVIC_InitStructure;//中断控制结构体变量定义

	NVIC_InitStructure.NVIC_IRQChannel                    = USART3_IRQn;//中断通道指定为USART2
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority  = 0;//主优先级为0
	NVIC_InitStructure.NVIC_IRQChannelSubPriority         = 0;//次优先级为0
	NVIC_InitStructure.NVIC_IRQChannelCmd                 = ENABLE;//确定使能
	NVIC_Init(&NVIC_InitStructure);//初始化配置此中断通道
}



#define LEN 14
#include "string.h"
char usart3_data;
char usart3_rx_buffer[LEN];
uint8_t usart3_ishead_f =0 ,usart3_isdata_f =0 ,usart3_sta =0 ;

int tar_x , tar_y , kuandu , gaodu ;



uint8_t vision_rx_data;
uint8_t vision_rx_buff[LEN];
int8_t vision_spd_x;
int8_t vision_spd_y;
uint32_t vision_size;


void USART3_IRQHandler(void)
{
	if(USART_GetITStatus(USART3, USART_IT_RXNE) == SET)//判断是不是真的有中断发生
	{
//		USART_SendData(USART3,USART_ReceiveData(USART3));//又将数据发回去(用于验证)
		
		usart3_data = USART_ReceiveData(USART3); 

				if(usart3_ishead_f == 1)
				{
					usart3_sta++;
					usart3_rx_buffer[usart3_sta] =  usart3_data;//(uint16_t)READ_REG(huart1.Instance->DR); 
					if(usart3_sta ==13 )
					{
						usart3_isdata_f = 1;
					}

				}
				else
				{
					usart3_sta=0;
					usart3_rx_buffer[usart3_sta] =  usart3_data;//(uint16_t)READ_REG(huart1.Instance->DR); 
					usart3_ishead_f=(usart3_rx_buffer[usart3_sta]=='D'?1:0);
//					usart3_ishead_f = 1;
				}

				if(usart3_isdata_f == 1 )
				{
					//if (usart3_rx_buffer[0] == 'D' && usart3_rx_buffer[17] == 0x5B)
						//确认已接收到足够的数据并且头尾符合预期
					//add data decode here.
					//{
						//处理数据
						int result = sscanf(usart3_rx_buffer, "D%d,%d,%d,%d",&tar_x , &tar_y , &kuandu , &gaodu);
						
					//}		
					usart3_sta=0;
					usart3_ishead_f=0;
					usart3_isdata_f = 0;
				}	
		
		USART_ClearITPendingBit(USART3, USART_IT_RXNE); //已经处理就清楚标志位 
	}  
}



//void USART3_IRQHandler(void)
//{
//	static uint8_t ishead_f = 0,isdata_f = 0;
//	static uint16_t sta = 0;	
//	if (USART_GetITStatus(USART3, USART_IT_RXNE) == SET)
//	{
//		if(ishead_f == 1)
//		{
//			sta++;
//			vision_rx_buff[sta] =  vision_rx_data;//(uint16_t)READ_REG(huart1.Instance->DR); 
//			if( sta == LEN-1)
//			{
//				if(vision_rx_buff[LEN-1] == 0xbb)
//				{
//					isdata_f = 1;
//				}
//				else
//				{
//					vision_spd_x = 0;
//					vision_spd_y = 0;
//					ishead_f = 0;
//					isdata_f = 0;
////						memset(vision_rx_buff,0,LEN);
//					sta=0;
//				}
//			}
//		}
//		else
//		{
//			sta=0;
//			vision_rx_buff[sta] =  vision_rx_data;//(uint16_t)READ_REG(huart1.Instance->DR); 
//			ishead_f = ( vision_rx_data == 0xaa ? 1:0);
//		}
//		
//		if(isdata_f == 1 && (sta==LEN-1))
//		{
////		memset(rx_buffer,0,LEN);
//			vision_spd_x = (int8_t)vision_rx_buff[2];
//			vision_spd_y = (int8_t)vision_rx_buff[3];
//			vision_size = (uint16_t)vision_rx_buff[4] * (uint16_t)vision_rx_buff[5];
//			sta=0;
//			isdata_f=0;
//			ishead_f=0;
//		}	   
//		USART_ClearITPendingBit(USART3, USART_IT_RXNE); 			
//	}
//}

int get_tar_x()
{
	return tar_x;
}

int get_tar_y()
{
	return tar_y;
}

