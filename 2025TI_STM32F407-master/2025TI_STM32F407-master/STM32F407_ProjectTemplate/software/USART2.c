#include "stm32f4xx.h"                  // Device header

#define usart2_tx GPIOD_Pin_5
#define usart2_rx GPIOD_Pin_6
//8路循迹串口
void usart2_init(uint32_t baudrate)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD,ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_APB1Periph_USART2,ENABLE);
	
	GPIO_PinAFConfig(GPIOD,GPIO_PinSource5,GPIO_AF_USART2);//IO口用作串口引脚要配置复用模式
	GPIO_PinAFConfig(GPIOD,GPIO_PinSource6,GPIO_AF_USART2);
	
	GPIO_StructInit(&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin           = GPIO_Pin_5;//TX引脚
	GPIO_InitStructure.GPIO_Mode          = GPIO_Mode_AF;//IO口用作串口引脚要配置复用模式
	GPIO_InitStructure.GPIO_Speed         = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType         = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd          = GPIO_PuPd_UP;
	GPIO_Init(GPIOD,&GPIO_InitStructure);

	GPIO_StructInit(&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin           = GPIO_Pin_6;//RX引脚
	GPIO_InitStructure.GPIO_Mode          = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Speed         = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType         = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd          = GPIO_PuPd_UP;
	GPIO_Init(GPIOD,&GPIO_InitStructure);
	
	USART_InitTypeDef USART_InitStructure;//定义配置串口的结构体变量

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);//开启串口2的时钟

	USART_DeInit(USART2);//大概意思是解除此串口的其他配置

	USART_StructInit(&USART_InitStructure);
	USART_InitStructure.USART_BaudRate              = baudrate;//设置波特率
	USART_InitStructure.USART_WordLength            = USART_WordLength_8b;//字节长度为8bit
	USART_InitStructure.USART_StopBits              = USART_StopBits_1;//1个停止位
	USART_InitStructure.USART_Parity                = USART_Parity_No ;//没有校验位
	USART_InitStructure.USART_Mode                  = USART_Mode_Rx | USART_Mode_Tx;//将串口配置为收发模式
	USART_InitStructure.USART_HardwareFlowControl   = USART_HardwareFlowControl_None; //不提供流控 
	USART_Init(USART2,&USART_InitStructure);//将相关参数初始化给串口2
	
	USART_ClearFlag(USART2,USART_FLAG_RXNE);//初始配置时清除接受置位

	USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);//初始配置接受中断

	USART_Cmd(USART2,ENABLE);//开启串口2
	
	NVIC_InitTypeDef NVIC_InitStructure;//中断控制结构体变量定义

	NVIC_InitStructure.NVIC_IRQChannel                    = USART2_IRQn;//中断通道指定为USART2
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority  = 0;//主优先级为0
	NVIC_InitStructure.NVIC_IRQChannelSubPriority         = 1;//次优先级为1
	NVIC_InitStructure.NVIC_IRQChannelCmd                 = ENABLE;//确定使能
	NVIC_Init(&NVIC_InitStructure);//初始化配置此中断通道
}


#include "string.h"
#define usart2_len 43
uint8_t ishead_f = 0,isdata_f = 0;
uint8_t usart2_rx_buffer[usart2_len];
uint16_t sta = 0;	
uint8_t usart2_led[8];
uint8_t usart2_data;
int usart2_leds;

void USART2_IRQHandler(void)
{
	if(USART_GetITStatus(USART2, USART_IT_RXNE) == SET)//判断是不是真的有中断发生
	{
//		USART_SendData(USART2,USART_ReceiveData(USART2));//又将数据发回去(用于验证)
		
		usart2_data = USART_ReceiveData(USART2); 

				if(ishead_f == 1)
				{
					sta++;
					usart2_rx_buffer[sta] =  usart2_data;//(uint16_t)READ_REG(huart1.Instance->DR); 
					if(usart2_rx_buffer[sta] ==0x23)
					{
						isdata_f = 1;
					}

				}
				else
				{
					sta=0;
					usart2_rx_buffer[sta] =  usart2_data;//(uint16_t)READ_REG(huart1.Instance->DR); 
					ishead_f=(usart2_rx_buffer[sta]==0x24?1:0);
				}

				if(isdata_f == 1 && sta==42)
				{
					if (usart2_rx_buffer[0] == '$' && usart2_rx_buffer[42] == '#')
					//add data decode here.
					{
					usart2_led[0]=usart2_rx_buffer[6];//7
					usart2_led[1]=usart2_rx_buffer[11];//12
					usart2_led[2]=usart2_rx_buffer[16];//17
					usart2_led[3]=usart2_rx_buffer[21];//22
					usart2_led[4]=usart2_rx_buffer[26];//27
					usart2_led[5]=usart2_rx_buffer[31];//32
					usart2_led[6]=usart2_rx_buffer[36];//37
					usart2_led[7]=usart2_rx_buffer[41];//42
					}	
					sta=0;
					ishead_f=0;
				}	
		
		USART_ClearITPendingBit(USART2, USART_IT_RXNE); //已经处理就清楚标志位 
	}  
}




int get_usart2_leds(void)
{
	uint16_t x[8];
	int i;
	for(i=0;i<8;i++)
	{
	x[i]=(usart2_led[i]==0x31?1:0);
	}

	usart2_leds=x[0]*10000000+x[1]*1000000+x[2]*100000+x[3]*10000+x[4]*1000+x[5]*100+x[6]*10+x[7]*1;

	return usart2_leds;
}






