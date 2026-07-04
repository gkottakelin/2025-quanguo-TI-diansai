#include "stm32f4xx.h"                  // Device header
#include "usart3.h"
#include "bujin.h"
#include "math.h"
float Err=0, last_err=0, next_err=0, add=0, p=12, i=0, d=5;//x步进
float Err2=0,last_err2=0,next_err2=0,add2=0,p2=4,i2=0,d2=0;//y步进
float ACC_tar = 0;
float Aerr[3],ap=1,ai=0,ad=100,aadd=0,aspeed=0;
void pid_init(uint8_t key)
{
	if(key == 1)
	{
		Err=0, last_err=0, next_err=0, add=0, p=15, i=3, d=0;//x步进
		Err2=0,last_err2=0,next_err2=0,add2=0,p2=5,i2=1,d2=0;//y步进
	}
	if(key == 2 | key == 3)
	{
		Err=0, last_err=0, next_err=0, add=0, p=7, i=1, d=0;//x步进
		Err2=0,last_err2=0,next_err2=0,add2=0,p2=3,i2=2,d2=0;//y步进
	}

}


void fangxiang_change(int DX,int DY)
{
	if(DX>0)
	{
		x_ni();
	}
	if(DX<0)
	{
		x_shun();
	}
	if(DY>0)
	{
		y_shang();
	}
	if(DY<0)
	{
		y_xia();
	}


} 


float pid1(int16_t speed1,int DX)
{
	if(DX>=0)
	{
		x_shun();
		Err = DX;
	}
	if(DX<0)
	{
		x_ni();
		Err = -DX;
	}
	
   add=p*Err+i*(Err+last_err+next_err)+d*(Err-last_err);
   speed1=speed1+add;
    next_err=last_err;
    last_err=Err;

    return speed1;
}

float pid3(int16_t speed1,int DX)
{
	if(DX>=0)
	{
		x_shun();
		Err = DX;
	}
	if(DX<0)
	{
		x_ni();
		Err = -DX;
	}
	
   add=p*Err*Err+i*(Err+last_err+next_err)+d*(Err-last_err);
   speed1=speed1+add;
    next_err=last_err;
    last_err=Err;

    return speed1;
}

float pid2(int16_t speed2,int DY)
{
   if(DY>=0)
	{
		y_xia();
		Err2 = DY;
	}
	if(DY<0)
	{
		y_shang();
		Err2 = -DY;
	}
   add2=p2*Err2+i2*(Err2+last_err2+next_err2)+d2*(Err2-last_err2);
   speed2=speed2+add2;
   next_err2=last_err2;
   last_err2=Err2;

   return speed2;
}

//float pid_jiao(float ACC)
//{
//	if(ACC<2.0&&ACC>-2.0)
//	{ACC=0;}
//	Aerr[0]=ACC-ACC_tar;
//	aadd=ap*Aerr[0]+ai*(Aerr[0]+Aerr[1]+Aerr[2])+ad*(Aerr[0]-Aerr[1]);
//	aspeed=aspeed+aadd;
//	
//	Aerr[2]=Aerr[1];
//	Aerr[1]=Aerr[0];

//	return aspeed;

//}	

