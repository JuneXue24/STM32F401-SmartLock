#include "led.h"

/*****************
函数名称：Led_Init
函数功能：LED灯初始化
函数返回值：void
函数参数：void
备注：
		LED_R--PB8 -- 低电平有效
		LED_G--PB9 -- 低电平有效
*******************/
void Led_Init(void)
{
	//使能时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE);
	//配置GPIO
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8|GPIO_Pin_9;
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStruct.GPIO_Speed = GPIO_Low_Speed;
	GPIO_Init(GPIOB,&GPIO_InitStruct);
	//灯灭
	LED_ROFF;
	LED_BOFF;
}