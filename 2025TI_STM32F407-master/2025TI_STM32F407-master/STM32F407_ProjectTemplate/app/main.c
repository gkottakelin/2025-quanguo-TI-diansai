#include "stm32f4xx.h"                  // Device header
#include "board.h"
#include "bsp_uart.h"
#include <stdio.h>

//步进电机
#include "bujin.h"
#include "pid_jg.h"
//舵机
#include "Servo.h"

#include "OLED.h"

//陀螺仪初始化
//#include "mpu6050.h"
//#include "inv_mpu.h"
//#include "inv_mpu_dmp_motion_driver.h"
#include "uart6.h"
#include "wit_c_sdk.h"
#include "misc.h"


//串口
#include "usart2.h"
#include "usart3.h"

//定时器中断
#include "Timer.h"
#include "TIM3.h"
#include "TIM5.h"
#include "TIM7.h"
//按键
#include "key.h"
//更改printf函数所输出的串口
//		set_printf_usart(USART2);

	
//float pitch=0,roll=0,yaw=0;   //欧拉角

int cycle=0;
int ii=300;
uint16_t key1=0,key2=0,key3=0,key4=0;


/*******************陀螺仪相关数据********************/
#define ACC_UPDATE		0x01
#define GYRO_UPDATE		0x02
#define ANGLE_UPDATE	0x04
#define MAG_UPDATE		0x08
#define READ_UPDATE		0x80
static volatile char s_cDataUpdate = 0, s_cCmd = 0xff;
const uint32_t c_uiBaud[10] = {0, 4800, 9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600};
static void CmdProcess(void);
static void AutoScanSensor(void);
static void SensorUartSend(uint8_t *p_data, uint32_t uiSize);
static void SensorDataUpdata(uint32_t uiReg, uint32_t uiRegNum);
static void Delayms(uint16_t ucMs);

float fAcc[3], fGyro[3], fAngle[3];
int wit_i;
/*****************************************************/

//********定时器计数**********
int timer2 = 0;
int timer7 = 0;
//**********y步进定角，定时输出标志位
int speed_x,speed_y;

//key1
uint8_t key1_flag=0;
int key1_DX_err[4];
int key1_DY_err[4];
//key2.key3
float key2_angle[5];
uint8_t key2_i = 0;
int key2_DX_err[4];
int key2_DY_err[4];
int key2_flag = 0;
int key2_speed_x,key2_speed_y;
//key4
float AA;
int key4_DX_err[4];
int key4_DY_err[4];
int key4_speed_x,key4_speed_y;
float key4_fuhao = 1;
int now_x,now_y,last_x,last_y;


//int key4_zhuanwan =0 ;
//float angle;
float Dangle ,last_angle ,first_angle_flag,now_angle ;


int main(void)
{
	
	board_init();
	//******串口初始化*********
	uart1_init(115200U);
	usart2_init(115200U);
	usart3_init(115200U);
 
	bujin_dir_init();
	bujin_x_init();
	bujin_y_init();
//	x_close();
//	y_close();
	//******初始化OLED
//	OLED_Init();     
//	OLED_Clear();
//	OLED_ShowString(0,0,(uint8_t *)"ABC",8,1);//6*8 “ABC”
//	OLED_Refresh();
	//******中断定时器初始化
	timer_init();
	TIM3_init();
	TIM5_init();
	TIM7_init();
	x_close();
	y_close();
	//******按键初始化
	key_init();
	//*******key_led反馈
	GPIO_InitTypeDef  GPIO_InitStructure;
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0  ;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	
	GPIO_ResetBits(GPIOA, GPIO_Pin_0);
	//激光
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3  ;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOE,&GPIO_InitStructure);
	
	GPIO_ResetBits(GPIOE, GPIO_Pin_3);
	
//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8  ;
//	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
//	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
//	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
//	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
//	GPIO_Init(GPIOA,&GPIO_InitStructure);
//	
//	GPIO_ResetBits(GPIOA, GPIO_Pin_0);
	//陀螺仪初始化
//	MPU6050_Init();
//	while( mpu_dmp_init() )
//	{
//		printf("dmp error\r\n");
//		delay_ms(200);
//	}
//	printf("Initialization Data Succeed \r\n");
	
	//启动8路循迹模块串口输出
//		set_printf_usart(USART2);
//		printf("$0,0,1# \r\n");
		set_printf_usart(USART3);
		printf("1\r\n");
		set_printf_usart(USART1);

	//******维特陀螺仪初始化*******

	usart6_init(9600);
	WitInit(WIT_PROTOCOL_NORMAL, 0x50);
	WitSerialWriteRegister(SensorUartSend);
	WitRegisterCallBack(SensorDataUpdata);
	WitDelayMsRegister(Delayms);
	printf("\r\n********************** wit-motion normal example  ************************\r\n");
	AutoScanSensor();
	
	x_speed(0);
	y_speed(0);
	while(1)
	{	
//		x_open();
//			x_speed(750);
		//MPU6050回巡航角
//		if( mpu_dmp_get_data(&pitch,&roll,&yaw) == 0 )
//		{ 
//				printf("\r\npitch =%.2f\r\n", pitch);
//				printf("\r\nroll =%.2f\r\n", roll);
//				printf("\r\nyaw =%.2f\r\n", yaw);
//		}      
		//yaw存在17度左右偏差，约13秒后可以稳定在-17左右
		
		
		//oled显示(oled相应慢，严重拖慢单片机运行速度)
//		OLED_ShowNum(1,1,cycle,4,8,1);
//		OLED_ShowString(0,36,(uint8_t *)"ABC",24,1);//12*24 “ABC”
//		OLED_Refresh();
		
//		delay_1ms(1000);		

		cycle++;
		
//		delay_ms(3000);
		
		if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_7) > 0)
		{
		delay_1ms(20);
			if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_7) > 0)
			{
				key1 = 1;
				key2 = 0;
				key3 = 0;
				key4 = 0;
				GPIO_ToggleBits(GPIOA, GPIO_Pin_0);
			}
		}
		if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_8) >0)
		{
		delay_1ms(20);
			if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_8) > 0)
			{
				key1 = 0;
				key2 = 1;
				key3 = 0;
				key4 = 0;
				GPIO_ToggleBits(GPIOA, GPIO_Pin_0);
			}
		}
		if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_10) > 0)
		{
		delay_1ms(20);
			if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_10) > 0)
			{
				key1 = 0;
				key2 = 0;
				key3 = 1;
				key4 = 0;
				GPIO_ToggleBits(GPIOA, GPIO_Pin_0);
				
			}
		}
		if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_12) > 0)
		{
		delay_1ms(20);
			if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_12)> 0)
			{
				key1 = 0;
				key2 = 0;
				key3 = 0;
				key4 = 1;
				GPIO_ToggleBits(GPIOA, GPIO_Pin_0);
				
			}
		}
		
		if(key1 == 1 && key2 == 0 && key3 == 0 && key4 == 0)
		{
			pid_init(1);
			TIM_Cmd(TIM2,ENABLE);
			TIM_Cmd(TIM7,DISABLE);
			OLED_ShowNum(1,1,1,1,16,1);
			OLED_Refresh();
			TIM_Cmd(TIM4,ENABLE);
			TIM_Cmd(TIM12,ENABLE);
//			x_open();
//			y_open();
		}
		if(key1 == 0 && key2 == 1 && key3 == 0 && key4 == 0)
		{
			x_shun();
			TIM_Cmd(TIM2,DISABLE);
			TIM_Cmd(TIM7,ENABLE);
			OLED_ShowNum(1,1,1,2,16,1);
			OLED_Refresh();
			TIM_Cmd(TIM4,ENABLE);
			TIM_Cmd(TIM12,ENABLE);
		}
		if(key1 == 0 && key2 == 0 && key3 == 1 && key4 == 0)
		{
			x_ni();
			TIM_Cmd(TIM2,DISABLE);
			TIM_Cmd(TIM7,ENABLE);
			OLED_ShowNum(1,1,1,3,16,1);
			OLED_Refresh();
			TIM_Cmd(TIM4,ENABLE);
			TIM_Cmd(TIM12,ENABLE);
		}
		if(key1 == 0 && key2 == 0 && key3 == 0 && key4 == 1)
		{
			x_shun();
			TIM_Cmd(TIM7,DISABLE);
			TIM_Cmd(TIM2,ENABLE);
			OLED_ShowNum(1,1,1,4,16,1);
			OLED_Refresh();
			TIM_Cmd(TIM4,ENABLE);
			TIM_Cmd(TIM12,ENABLE);
			x_open();
			y_open();
		}
		key4=1;
//		pid_init();

		
		
	}
	

}



//*****************************************************/*
/*CmdProcess();
			if(s_cDataUpdate)
			{
				for(wit_i = 0; wit_i < 3; wit_i++)
				{
					fAcc[wit_i] = sReg[AX+wit_i] / 32768.0f * 16.0f;
					fGyro[wit_i] = sReg[GX+wit_i] / 32768.0f * 2000.0f;
					fAngle[wit_i] = sReg[Roll+wit_i] / 32768.0f * 180.0f;
				}
				if(s_cDataUpdate & ACC_UPDATE)
				{
					printf("acc:%.3f %.3f %.3f\r\n", fAcc[0], fAcc[1], fAcc[2]);
					s_cDataUpdate &= ~ACC_UPDATE;
				}
				if(s_cDataUpdate & GYRO_UPDATE)
				{
					printf("gyro:%.3f %.3f %.3f\r\n", fGyro[0], fGyro[1], fGyro[2]);
					s_cDataUpdate &= ~GYRO_UPDATE;
				}
				if(s_cDataUpdate & ANGLE_UPDATE)
				{
					printf("angle:%.3f %.3f %.3f\r\n", fAngle[0], fAngle[1], fAngle[2]);
					s_cDataUpdate &= ~ANGLE_UPDATE;
				}
				if(s_cDataUpdate & MAG_UPDATE)
				{
					printf("mag:%d %d %d\r\n", sReg[HX], sReg[HY], sReg[HZ]);
					s_cDataUpdate &= ~MAG_UPDATE;
				}
			}
		
		
********************************************************************/


//纯定时器TIM2(20ms)
void TIM2_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM2,TIM_IT_Update) == SET)
	{
		if(key1==1&&key4==0)
		{
			if(key1_flag == 0){
			timer2 = 0 ;
			key1_flag = 1;
			}
			timer2++;
			
			if(get_tar_x() !=0 && get_tar_y() != 0)
			{
				key1_DX_err[0] = get_tar_x()-160;
				key1_DY_err[0] = get_tar_y()-120;
			if(timer2 % 70 ==0)
			{
				GPIO_SetBits(GPIOE, GPIO_Pin_3);
			}
				x_speed(pid1(speed_x ,key1_DX_err[0]));
				y_speed(pid2(speed_y ,key1_DY_err[0]));
				key1_DX_err[3]=key1_DX_err[2];
				key1_DX_err[2]=key1_DX_err[1];
				key1_DX_err[1]=key1_DX_err[0];
				
				key1_DY_err[3]=key1_DY_err[2];
				key1_DY_err[2]=key1_DY_err[1];
				key1_DY_err[1]=key1_DY_err[0];
			}
		}
		if(key1==0&&key4==1)
		{
			GPIO_SetBits(GPIOE, GPIO_Pin_3);
			
			CmdProcess();
			if(s_cDataUpdate)
			{
				for(wit_i = 0; wit_i < 3; wit_i++)
				{
					fAcc[wit_i] = sReg[AX+wit_i] / 32768.0f * 16.0f;
					fGyro[wit_i] = sReg[GX+wit_i] / 32768.0f * 2000.0f;
					fAngle[wit_i] = sReg[Roll+wit_i] / 32768.0f * 180.0f;
				}
			}
			AA=fGyro[2];
			now_angle = fAngle[2];
			if(first_angle_flag == 0)
			{
				last_angle = now_angle;
				first_angle_flag =1 ;
			}
			Dangle = now_angle -last_angle;
			last_angle =now_angle;
			if(Dangle >250)
			{Dangle = 360-Dangle;}
			if(Dangle < 0)
			{
				Dangle =-Dangle ;
				
			}
//			if(AA>8|AA<-8)
//			{
//				key4_zhuanwan =1;
//				angle = 0;
//			}
			
//			if(key4_zhuanwan == 1)
//			{
//			angle = angle + AA;
//			}
			
			key4_DX_err[0] = get_tar_x()-160;
			key4_DY_err[0] = get_tar_y()-120;
			
			if(key4_DX_err[0] >= 0){key4_fuhao = 1;}
			if(key4_DX_err[0] < 0){key4_fuhao = -1;}
			
//			if( angle >= 60 | angle <=-60)
//			{
//				x_speed(200);
//				key4_zhuanwan =0;
//				
//			}
			
			
//			x_speed(pid_jiao(AA));
//			if(key4_zhuanwan == 0)
//					{x_speed(pid1(key4_speed_x , key4_DX_err[0]));}
//			if(key4_zhuanwan == 1)
//					{
//				x_speed(1*pid1(key4_speed_x ,key4_DX_err[0])+5*key4_fuhao*AA*16/1.8);
//					}
//			bujin_x_dingjiao(Dangle,20, 1 );
//			x_speed(10000*key4_fuhao*Dangle*16/1.8);
//			x_speed(1*pid1(key4_speed_x ,key4_DX_err[0])+5*key4_fuhao*Dangle*16/1.8);
			x_speed(pid1(key4_speed_x ,key4_DX_err[0])+(Dangle/ 1.8)*16*100);
//			y_speed(pid2(key4_speed_y ,key4_DY_err[0]));
			y_speed(0);
			key4_DX_err[3]=key4_DX_err[2];
			key4_DX_err[2]=key4_DX_err[1];
			key4_DX_err[1]=key4_DX_err[0];
			
			key4_DY_err[3]=key4_DY_err[2];
			key4_DY_err[2]=key4_DY_err[1];
			key4_DY_err[1]=key4_DY_err[0];
		
		}
	}
	TIM_ClearITPendingBit(TIM2,TIM_IT_Update);

}


void TIM7_IRQHandler(void)//20ms
{
	if(TIM_GetITStatus(TIM7,TIM_IT_Update) == SET)
	{
		timer7 ++;
		
		if(key2_flag == 0)
		{
			x_speed(1000);
			y_speed(0);
			key2_flag = 1;
			timer7 = 0;
		}
		if(timer7%390 ==0)
		{
			GPIO_SetBits(GPIOE, GPIO_Pin_3);
		}
		if(get_tar_x()!=0 | get_tar_y()!=0)
		{
			if(key2_flag ==1)
			{
				key2_speed_x = 0;
				key2_flag = 2 ;
			}
			key2_DX_err[0] =get_tar_x() -160;
			key2_DY_err[0] = get_tar_y()-120;
		
			x_speed(pid1(key2_speed_x ,key2_DX_err[0]));
			y_speed(pid2(key2_speed_y ,key2_DY_err[0]));
			key2_DX_err[3]=key2_DX_err[2];
			key2_DX_err[2]=key2_DX_err[1];
			key2_DX_err[1]=key2_DX_err[0];
			
			key2_DY_err[3]=key2_DY_err[2];
			key2_DY_err[2]=key2_DY_err[1];
			key2_DY_err[1]=key2_DY_err[0];
		 }	
	}
	TIM_ClearITPendingBit(TIM7,TIM_IT_Update);

}



/**********************陀螺仪******************************/
void CopeCmdData(unsigned char ucData)
{
	static unsigned char s_ucData[50], s_ucRxCnt = 0;
	
	s_ucData[s_ucRxCnt++] = ucData;
	if(s_ucRxCnt<3)return;										//Less than three data returned
	if(s_ucRxCnt >= 50) s_ucRxCnt = 0;
	if(s_ucRxCnt >= 3)
	{
		if((s_ucData[1] == '\r') && (s_ucData[2] == '\n'))
		{
			s_cCmd = s_ucData[0];
			memset(s_ucData,0,50);
			s_ucRxCnt = 0;
		}
		else 
		{
			s_ucData[0] = s_ucData[1];
			s_ucData[1] = s_ucData[2];
			s_ucRxCnt = 2;
			
		}
	}

}
static void ShowHelp(void)
{
	printf("\r\n************************	 WIT_SDK_DEMO	************************");
	printf("\r\n************************          HELP           ************************\r\n");
	printf("UART SEND:a\\r\\n   Acceleration calibration.\r\n");
	printf("UART SEND:m\\r\\n   Magnetic field calibration,After calibration send:   e\\r\\n   to indicate the end\r\n");
	printf("UART SEND:U\\r\\n   Bandwidth increase.\r\n");
	printf("UART SEND:u\\r\\n   Bandwidth reduction.\r\n");
	printf("UART SEND:B\\r\\n   Baud rate increased to 115200.\r\n");
	printf("UART SEND:b\\r\\n   Baud rate reduction to 9600.\r\n");
	printf("UART SEND:R\\r\\n   The return rate increases to 10Hz.\r\n");
	printf("UART SEND:r\\r\\n   The return rate reduction to 1Hz.\r\n");
	printf("UART SEND:C\\r\\n   Basic return content: acceleration, angular velocity, angle, magnetic field.\r\n");
	printf("UART SEND:c\\r\\n   Return content: acceleration.\r\n");
	printf("UART SEND:h\\r\\n   help.\r\n");
	printf("******************************************************************************\r\n");
}

static void CmdProcess(void)
{
	switch(s_cCmd)
	{
		case 'a':	
			if(WitStartAccCali() != WIT_HAL_OK) 
				printf("\r\nSet AccCali Error\r\n");
			break;
		case 'm':	
			if(WitStartMagCali() != WIT_HAL_OK) 
				printf("\r\nSet MagCali Error\r\n");
			break;
		case 'e':	
			if(WitStopMagCali() != WIT_HAL_OK)
				printf("\r\nSet MagCali Error\r\n");
			break;
		case 'u':	
			if(WitSetBandwidth(BANDWIDTH_5HZ) != WIT_HAL_OK) 
				printf("\r\nSet Bandwidth Error\r\n");
			break;
		case 'U':	
			if(WitSetBandwidth(BANDWIDTH_256HZ) != WIT_HAL_OK) 
				printf("\r\nSet Bandwidth Error\r\n");
			break;
		case 'B':	
			if(WitSetUartBaud(WIT_BAUD_115200) != WIT_HAL_OK) 
				printf("\r\nSet Baud Error\r\n");
			else 
				usart6_init(c_uiBaud[WIT_BAUD_115200]);											
			break;
		case 'b':	
			if(WitSetUartBaud(WIT_BAUD_9600) != WIT_HAL_OK)
				printf("\r\nSet Baud Error\r\n");
			else 
				usart6_init(c_uiBaud[WIT_BAUD_9600]);												
			break;
		case 'R':	
			if(WitSetOutputRate(RRATE_10HZ) != WIT_HAL_OK) 
				printf("\r\nSet Rate Error\r\n");
			break;
		case 'r':	
			if(WitSetOutputRate(RRATE_1HZ) != WIT_HAL_OK) 
				printf("\r\nSet Rate Error\r\n");
			break;
		case 'C':	
			if(WitSetContent(RSW_ACC|RSW_GYRO|RSW_ANGLE|RSW_MAG) != WIT_HAL_OK) 
				printf("\r\nSet RSW Error\r\n");
			break;
		case 'c':	
			if(WitSetContent(RSW_ACC) != WIT_HAL_OK) 
				printf("\r\nSet RSW Error\r\n");
			break;
		case 'h':
			ShowHelp();
			break;
	}
	s_cCmd = 0xff;
}

static void SensorUartSend(uint8_t *p_data, uint32_t uiSize)
{
	Uart6Send(p_data, uiSize);
}

static void Delayms(uint16_t ucMs)
{
	delay_ms(ucMs);
}

static void SensorDataUpdata(uint32_t uiReg, uint32_t uiRegNum)
{
	int i;
    for(i = 0; i < uiRegNum; i++)
    {
        switch(uiReg)
        {
//            case AX:
//            case AY:
            case AZ:
				s_cDataUpdate |= ACC_UPDATE;
            break;
//            case GX:
//            case GY:
            case GZ:
				s_cDataUpdate |= GYRO_UPDATE;
            break;
//            case HX:
//            case HY:
            case HZ:
				s_cDataUpdate |= MAG_UPDATE;
            break;
//            case Roll:
//            case Pitch:
            case Yaw:
				s_cDataUpdate |= ANGLE_UPDATE;
            break;
            default:
				s_cDataUpdate |= READ_UPDATE;
			break;
        }
		uiReg++;
    }
}

static void AutoScanSensor(void)
{
	int i, iRetry;
	
	for(i = 1; i < 10; i++)
	{
		usart6_init(c_uiBaud[i]);
		iRetry = 2;
		do
		{
			s_cDataUpdate = 0;
			WitReadReg(AX, 3);
			delay_ms(100);
			if(s_cDataUpdate != 0)
			{
				printf("%d baud find sensor\r\n\r\n", c_uiBaud[i]);
				ShowHelp();
				return ;
			}
			iRetry--;
		}while(iRetry);		
	}
	printf("can not find sensor\r\n");
	printf("please check your connection\r\n");
}

/****************************按键选择********************************/
//void EXTI9_5_IRQHandler(void)
//{
//    if(EXTI_GetITStatus(EXTI_Line7) != RESET)
//    {
////			delay_1ms(10);
////			if(EXTI_GetITStatus(EXTI_Line7) != RESET)
////			{
//				key4=1;
//				GPIO_ToggleBits(GPIOB,GPIO_Pin_2);
////			}
//		}
//		if(EXTI_GetITStatus(EXTI_Line8) != RESET)
//    {
////			delay_1ms(10);
////			if(EXTI_GetITStatus(EXTI_Line8) != RESET)
////			{
//				key3=1;
//				GPIO_ToggleBits(GPIOB,GPIO_Pin_2);
////			}
//		}
//		
////		OLED_ShowNum(1,1,key,2,8,1);
//		
//		EXTI_ClearITPendingBit(EXTI_Line0);  
//}

//void EXTI15_10_IRQHandler(void)
//{
//    if(EXTI_GetITStatus(EXTI_Line10) != RESET)
//    {
////			delay_1ms(10);
////			if(EXTI_GetITStatus(EXTI_Line10) != RESET)
////			{
//				key2=1;
//				GPIO_ToggleBits(GPIOB,GPIO_Pin_2);
////			}
//		}
//		if(EXTI_GetITStatus(EXTI_Line12) != RESET)
//    {
////			delay_1ms(10);
////			if(EXTI_GetITStatus(EXTI_Line12) != RESET)
////			{
//				key1=1;
//				GPIO_ToggleBits(GPIOB,GPIO_Pin_2);
////			}
//		}
//		
////		OLED_ShowNum(1,1,key,2,8,1);
//		
//		EXTI_ClearITPendingBit(EXTI_Line0);  
//}
