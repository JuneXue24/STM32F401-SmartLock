#ifndef _KEY_H
#define _KEY_H
#include "stm32f4xx.h"
#include "delay.h"
void Key_Init(void);
u8 Key_Scan(u32 time);
u8 Key_S_Or_L();
#define KEY1_PRESS (GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_0))
#define KEY2_PRESS (!(GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_13)))

#endif