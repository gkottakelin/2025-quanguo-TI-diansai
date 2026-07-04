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

#include "hc05.h"
#include "board.h"


unsigned char msHcCount = 0;//ms计数
float distance = 0;

/******************************************************************
 * 函 数 名 称：bsp_ultrasonic
 * 函 数 说 明：超声波初始化
 * 函 数 形 参：无
 * 函 数 返 回：无
 * 作       者：LC
 * 备       注：TRIG引脚负责发送超声波脉冲串
******************************************************************/
void Ultrasonic_Init(void)
{
	
	RCC_AHB1PeriphClockCmd(RCC_SR04, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_TIMER, ENABLE);

	GPIO_InitTypeDef  GPIO_InitStructure;
	
	// GPIO配置参数
	GPIO_InitStructure.GPIO_Pin = GPIO_TRIG;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(PORT_SR04, &GPIO_InitStructure);
	GPIO_ResetBits(PORT_SR04,GPIO_TRIG); 
	
	GPIO_InitStructure.GPIO_Pin = GPIO_ECHO;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(PORT_SR04, &GPIO_InitStructure);
	GPIO_ResetBits(PORT_SR04,GPIO_ECHO); 
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	
	TIM_DeInit(PORT_TIMER); 
	
	/* 配置定时器参数 */
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseStructure.TIM_Period = 1000 - 1;			// 1ms进入一次中断
	TIM_TimeBaseStructure.TIM_Prescaler = 84 - 1; // TIMER3时钟频率84MHz
	TIM_TimeBaseInit(PORT_TIMER, &TIM_TimeBaseStructure);
	
	TIM_SetCounter(PORT_TIMER, 0);   // 清除定时器计数 
	TIM_ClearFlag(PORT_TIMER, TIM_FLAG_Update);   // 清除中断,避免一初始化立即产生中断  
	
	TIM_ITConfig(PORT_TIMER, TIM_IT_Update, ENABLE);	// 打开定时器中断
	
	NVIC_InitTypeDef NVIC_InitStructure;
		
	// 配置中断分组
	NVIC_InitStructure.NVIC_IRQChannel = TIMER_IRQ;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x03;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x02;
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_Cmd(PORT_TIMER, ENABLE);   // 使能定时器
	
}
/******************************************************************
 * 函 数 名 称：Open_Timer
 * 函 数 说 明：打开定时器
 * 函 数 形 参：无
 * 函 数 返 回：无
 * 作       者：LC
 * 备       注：
******************************************************************/
void Open_Timer(void)
{
    TIM_SetCounter(PORT_TIMER, 0);   // 清除定时器计数  
	
    msHcCount = 0;  
	
    TIM_Cmd(PORT_TIMER, ENABLE);   // 使能定时器 	
}

/******************************************************************
 * 函 数 名 称：Get_TIMER_Count
 * 函 数 说 明：获取定时器定时时间
 * 函 数 形 参：无
 * 函 数 返 回：数据
 * 作       者：LC
 * 备       注：
******************************************************************/
uint32_t Get_TIMER_Count(void)
{
    uint32_t time  = 0;  
    time   = msHcCount*1000;			 // 得到us 
    time  += TIM_GetCounter(PORT_TIMER); // 得到ms 
	
    TIM_SetCounter(PORT_TIMER, 0);   // 清除定时器计数  
    delay_ms(10);
    return time ;  	
}

/******************************************************************
 * 函 数 名 称：Close_Timer
 * 函 数 说 明：关闭定时器
 * 函 数 形 参：无
 * 函 数 返 回：无
 * 作       者：LC
 * 备       注：
******************************************************************/
void Close_Timer(void)
{
	TIM_Cmd(PORT_TIMER, DISABLE);   // 关闭定时器 
}

/******************************************************************
 * 函 数 名 称：TIMER_IRQHandler
 * 函 数 说 明：定时器中断服务函数
 * 函 数 形 参：无
 * 函 数 返 回：无
 * 作       者：LC
 * 备       注：1ms进入一次
******************************************************************/
void TIMER_IRQHandler(void)
{
    if (TIM_GetITStatus(PORT_TIMER, TIM_IT_Update)  == SET)   // 检查定时器中断发生
    {
		msHcCount++;
     
        TIM_ClearITPendingBit(PORT_TIMER, TIM_IT_Update);  // 清除中断标志    
    } 
}


/******************************************************************
 * 函 数 名 称：Hcsr04GetLength
 * 函 数 说 明：获取测量距离
 * 函 数 形 参：无
 * 函 数 返 回：测量距离
 * 作       者：LC
 * 备       注：无
******************************************************************/
float Hcsr04GetLength(void)
{
        /*测5次数据计算一次平均值*/
        float length = 0;
        float t = 0;
        float sum = 0;
        unsigned int  i = 0;
        while(i != 10)
		{
			
			SR04_TRIG(1);//trig拉高信号，发出高电平
			delay_1us(20);//持续时间超过10us
			SR04_TRIG(0);//trig拉低信号，发出低电平
			/*Echo发出信号 等待回响信号*/
			/*输入方波后，模块会自动发射8个40KHz的声波，与此同时回波引脚（echo）端的电平会由0变为1；
			（此时应该启动定时器计时）；当超声波返回被模块接收到时，回波引 脚端的电平会由1变为0；
			（此时应该停止定时器计数），定时器记下的这个时间即为
					超声波由发射到返回的总时长；*/
			
			while(SR04_ECHO() == Bit_RESET);//echo等待回响
			
			Open_Timer();   //打开定时器 

			i++;
			
			while(SR04_ECHO() == Bit_SET);
			
			Close_Timer();   // 关闭定时器  
			
			t = Get_TIMER_Count();   // 获取时间,分辨率为1us
			length = (float)t / 58.0f;   // cm  
			sum += length;    
        }
        length = sum/10;//五次平均值
        distance = length;
        return length;
}
