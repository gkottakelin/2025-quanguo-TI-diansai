#include "stm32f4xx.h"                  // Device header


float Err=0, last_err=0, next_err=0, pwm=10, add=0, p=0.4, i=0.1, d=0;//左电机
float Err2=0,last_err2=0,next_err2=0,pwm2=10,add2=0,p2=0.4,i2=0.1,d2=0;//右电机


int16_t myabs(int a)
{ 		   
	  int temp;
		if(a<0)  temp=-a;  
	  else temp=a;
	  return temp;
}


float pid1(int16_t speed1,float tar1)
{

    speed1=myabs(speed1);
    Err=tar1-speed1;
    add=p*(Err-last_err)+i*(Err)+d*(Err+next_err-2*last_err);
    pwm+=add;

    next_err=last_err;
    last_err=Err;
	if(pwm>tar1 +10)
	{pwm=tar1+1;}
	if(pwm<1)
	{pwm=1;}
    return pwm;
}



float pid2(int16_t speed2,float tar2)
{
    speed2=myabs(speed2);
    Err2=tar2-speed2;
    add2=p2*(Err2-last_err2)+i2*(Err2)+d2*(Err2+next_err2-2*last_err2);
		pwm2+=add2;
	
    next_err2=last_err2;
    last_err2=Err2;
	if(pwm2>tar2 +10)
	{pwm2=tar2+1;}
	if(pwm2<1)
	{pwm2=1;}
    return pwm2;
}
