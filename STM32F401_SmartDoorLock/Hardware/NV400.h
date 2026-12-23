#ifndef _NV400_H_
#define _NV400_H_
#include "stm32f4xx.h"
#include "delay.h"

#define NV400_DATA_H GPIO_SetBits(GPIOC,GPIO_Pin_5)     //数据线拉高
#define NV400_DATA_L GPIO_ResetBits(GPIOC,GPIO_Pin_5)   //数据线拉低
#define NV400_BUSY GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_4)  //检测忙线

void NV400_Init(void);
void NV400_Start(void);
void NV400_SendBit(u8 bit);
void NV400_SendCMD(u8 CMD);

#endif