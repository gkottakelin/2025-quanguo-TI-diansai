#include "stm32f4xx.h"                  // Device header

#ifndef __bujin_H
#define __bujin_H

void bujin_dir_init();
void bujin_x_init(void);
void bujin_y_init(void);

void x_speed(int16_t speed1);
void x_shun();
void x_ni();
void y_speed(uint16_t speed2);
void y_shang();
void y_xia();
void bujin_y_dingjiao(float tar_angle,int tar_ms, uint8_t ab);//ab正为向上转，ab负为向下转
void bujin_x_dingjiao(float tar_angle,int tar_ms, uint8_t ab );//ab正为顺时针，ab负为逆时针
void x_open();
void x_close();
void y_open();
void y_close();


#endif


