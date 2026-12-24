#ifndef _USART6_H
#define _USART6_H
#include "stm32f4xx.h"
#include "delay.h"
#include "usart1.h"

void USART6_Init(void);
void USART6_SendByte(u8 byte);
u8 USART6_RecvByte(void);
void USART6_SendString(char *str);
void USART6_RecvString(char *str);


#endif