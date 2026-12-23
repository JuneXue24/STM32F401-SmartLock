#ifndef _L9110_H_
#define _L9110_H_
#include "stm32f4xx.h" 
#include "delay.h"
#include "app.h"
void L9110_Init(void);
void L9110_Unlock(void);
void L9110_Lock(void);

void L9110_PWM_Init(void);
void L9110_PWM_Unlock(void);
void L9110_PWM_Lock(void);
void Smart_Unlock(void);

#define L9110_IA_H GPIO_SetBits(GPIOB,GPIO_Pin_4)
#define L9110_IA_L GPIO_ResetBits(GPIOB,GPIO_Pin_4)
#define L9110_IB_H GPIO_SetBits(GPIOB,GPIO_Pin_3)
#define L9110_IB_L GPIO_ResetBits(GPIOB,GPIO_Pin_3)

#endif