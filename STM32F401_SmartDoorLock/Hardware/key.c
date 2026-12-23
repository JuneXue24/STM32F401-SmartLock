#include "key.h"

/*****************
函数名称：Key_Init
函数功能：按键1,2初始化
函数返回值：void
函数参数：void
备注：
		KEY1 --PA0 -- 高电平有效
		KEY2 --PC13 -- 低电平有效
*******************/
void Key_Init(void)
{
	//RCC使能
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE);
	
	//配置PA0
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0;
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_DOWN;
	GPIO_InitStruct.GPIO_Speed = GPIO_Low_Speed;
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	//配置PC13
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_13;
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Low_Speed;
	GPIO_Init(GPIOC,&GPIO_InitStruct);
}

/*******
函数名称：Key_Scan
函数功能：按键获取
函数返回值：u8
函数参数：void
*******/
u8 Key_Scan(u32 time)
{
	u8 Key_Num = 0xff;
	static u8 Key_Flag = 1;
	static u32 count = 0;
	//按键被按下
	if((KEY1_PRESS || KEY2_PRESS) && Key_Flag)
	{
		Delay_Nop_ms(10);
		//计数消抖
		while(time--)
		{
		count++;
		Delay_Nop_ms(1);
		}
	if(count>3)
	{
		if(KEY1_PRESS)
		{
			Key_Num = 1;
			Key_Flag = 0;
		}
		if(KEY2_PRESS)
		{
			Key_Num = 2;
			Key_Flag = 0;
		}
		
	}
	}
	//如果按键没被按下，将标志位置为1
	if((!KEY1_PRESS) && (!KEY2_PRESS))
	{
		Key_Flag = 1;
		count = 0;
	}
	
	return Key_Num;
}


/*******
函数名称：Key_S_Or_L
函数功能：按键获取长短按
函数返回值：u8
函数参数：void
*******/
u8 Key_S_Or_L()
{
	u8 Key_Num = 0;
	static u8 KEY = 0;
	static u8 Key_Flag = 1;
	static u32 count = 0;
	//先判断哪个按键被按下
	if((KEY1_PRESS || KEY2_PRESS) && Key_Flag)
	{
		if(KEY1_PRESS) KEY = 1;
		if(KEY2_PRESS) KEY = 2;

		//计数消抖
//	Delay_Nop_ms(10);
		count++;
		Delay_Nop_ms(1);
		
		//判断长按
		if(count>1000)
		{
			Key_Flag = 0;
			Key_Num = KEY+10;
		}
	}
	if((!KEY1_PRESS) && (!KEY2_PRESS))
	{
		//判断短按
		if(count>10 && count<1000)
		{
			Key_Num = KEY;
		}
		Key_Flag = 1;
		count = 0;
		KEY = 0;
	}
	return Key_Num;
}