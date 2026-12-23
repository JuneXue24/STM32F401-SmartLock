#ifndef _LED_H
#define _LED_H
#include "stm32f4xx.h"
void Led_Init(void);


/*****LEDµ∆∫Í≈‰÷√ø™ º******/
#define LED_RON GPIO_SetBits(GPIOB,GPIO_Pin_8)
#define LED_ROFF GPIO_ResetBits(GPIOB,GPIO_Pin_8)
#define LED_RTOG GPIO_ToggleBits(GPIOB,GPIO_Pin_8)

#define LED_BON GPIO_SetBits(GPIOB,GPIO_Pin_9)
#define LED_BOFF GPIO_ResetBits(GPIOB,GPIO_Pin_9)
#define LED_BTOG GPIO_ToggleBits(GPIOB,GPIO_Pin_9)
/*****LEDµ∆∫Í≈‰÷√ÕÍ≥…******/

#endif