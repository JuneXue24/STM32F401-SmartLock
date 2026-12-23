#ifndef _USART1_H
#define _USART1_H
#include "stm32f4xx.h"
#include <stdio.h>
#include "main.h"
#include "usart1.h"

void USART2_Init(u32 brr);
void USART2_SendByte(u8 byte);
u8 USART2_RecvByte(void);
void USART2_RecvString(char *str);
void USART2_SendString(char *str);

#endif