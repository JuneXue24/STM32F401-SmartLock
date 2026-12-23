#include "l9110.h"

/*****************
函数名称：L9110_PWM_Init
函数功能：L9110电机驱动PWM初始化
函数返回值：void
函数参数：void
备注：
    IB -- PB3 -- AF1 -- TIM2_CH2
    IA -- PB4 -- AF2 -- TIM3_CH1
*******************/

void L9110_PWM_Init(void)
{
    //RCC时钟GPIO使能和定时器使能
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2|RCC_APB1Periph_TIM3, ENABLE);
    //配置GPIO,配置为复用推挽
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_PinAFConfig(GPIOB,GPIO_PinSource3,GPIO_AF_TIM2);
    GPIO_PinAFConfig(GPIOB,GPIO_PinSource4,GPIO_AF_TIM3);
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_25MHz;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_4;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOB,&GPIO_InitStruct);
    //配置定时器
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct = {0};
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInitStruct.TIM_Period = 100 - 1;
    TIM_TimeBaseInitStruct.TIM_Prescaler = 84 - 1;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStruct);
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStruct);
    //配置PWM模式
    TIM_OCInitTypeDef TIM_OCInitStruct = {0};
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_Pulse = 0;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(TIM3, &TIM_OCInitStruct);
    TIM_OC2Init(TIM2, &TIM_OCInitStruct);
    //开启CCR预装载
    TIM_OC1PreloadConfig(TIM3, TIM_OCPreload_Enable);
    TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable);
    //开启ARR预装载
    TIM_ARRPreloadConfig(TIM2, ENABLE);
    TIM_ARRPreloadConfig(TIM3, ENABLE);
    //产生更新事件
    TIM_GenerateEvent(TIM3, TIM_EventSource_Update);
    TIM_GenerateEvent(TIM2, TIM_EventSource_Update);
    //清除标志位
    TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    //使能时钟
    TIM_Cmd(TIM3, ENABLE);
    TIM_Cmd(TIM2, ENABLE);
}

//PWM开锁
void L9110_PWM_Unlock(void)
{
    TIM_SetCompare1(TIM3, 80);
    TIM_SetCompare2(TIM2, 0);
    delay_ms(500);
    TIM_SetCompare1(TIM3, 0);
}

//PWM关锁
void L9110_PWM_Lock(void)
{
    TIM_SetCompare1(TIM3, 0);
    TIM_SetCompare2(TIM2, 80);
    delay_ms(500);
    TIM_SetCompare2(TIM2, 0);
}
//智能开门
void Smart_Unlock(void)
{
    L9110_PWM_Unlock();
    delay_ms(1000);
    L9110_PWM_Lock();
}



/*****************
函数名称：L9110_Init
函数功能：L9110电机驱动初始化
函数返回值：void
函数参数：void
备注：
    IB -- PB3
    IA -- PB4
*******************/

void L9110_Init(void)
{
    //RCC时钟使能
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    //配置GPIO
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_4;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOB,&GPIO_InitStruct);
    L9110_IA_L;
    L9110_IB_L;
}

/*****************
函数名称：L9110_Unlock
函数功能：解锁
函数返回值：void
函数参数：void
备注：
    L9110_IA_H
    L9110_IB_L
*******************/
void L9110_Unlock(void)
{
    L9110_IA_H;
    L9110_IB_L;
    delay_ms(500);
    L9110_IA_L;
    L9110_IB_L;
}

/*****************
函数名称：L9110_Lock
函数功能：锁住
函数返回值：void
函数参数：void
备注：
    L9110_IA_H
    L9110_IB_L
*******************/
void L9110_Lock(void)
{
    L9110_IA_L;
    L9110_IB_H;
    delay_ms(500);
    L9110_IA_L;
    L9110_IB_L;
}