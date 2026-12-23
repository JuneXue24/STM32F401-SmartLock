#include "NV400.h"

/*****************
函数名称：NV400_Init
函数功能：NV400初始化
函数返回值：void
函数参数：void
备注：
    DATA--PC5--推挽输出
    BUSY--PC4--上拉输入
*******************/
void NV400_Init(void)
{
    //RCC时钟使能
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
    //配置GPIO
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_5;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOC,&GPIO_InitStruct);
    
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_4;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOC,&GPIO_InitStruct);

    //初始化为高电平
    NV400_DATA_H;
    delay_ms(200);
    Delay_Nop_ms(200);
}

/*****************
函数名称：NV400_Start
函数功能：NV400起始信号
函数返回值：void
函数参数：void
备注：
*******************/
void NV400_Start(void)
{
    NV400_DATA_L;
   delay_ms(5);
   Delay_Nop_ms(5);
}

/*****************
函数名称：NV400_SendBit
函数功能：NV400发送一位
函数返回值：void
函数参数：u8
备注：
    参数为发送的位：0/1
*******************/
void NV400_SendBit(u8 bit)
{
    //如果要发送逻辑1
    if(bit)
    {
        NV400_DATA_H;
        delay_us(1200);
        NV400_DATA_L;
        delay_us(400);
    }
    //如果要发送逻辑0
    else
    {
         NV400_DATA_H;
        delay_us(400);
        NV400_DATA_L;
        delay_us(1200);
    }
}

/*****************
函数名称：NV400_SendByte
函数功能：NV400发送一个字节
函数返回值：void
函数参数：u8
备注：
    参数为发送的字节
*******************/
void NV400_SendCMD(u8 CMD)
{
    //发送起始信号
    NV400_Start();
    for(int i = 0; i < 8; i++)
    {
        u8 bit = (CMD>>i) & 1U;
        NV400_SendBit(bit);
    }
    NV400_DATA_H;
    //等待忙线变低
    while(!NV400_BUSY);
}