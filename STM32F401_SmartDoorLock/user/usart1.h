#ifndef _USART1_H
#define _USART1_H
#define SIZE_OF_MAX 100
#define USART_PRINFT 1
#include "stm32f4xx.h"
#include "main.h"
#include <stdio.h>
#include "usart1.h"
#include "led.h"
#include "w25q64.h"
void USART1_Init(u32 brr);
void USART1_SendByte(u8 byte);
u8 USART1_RecvByte(void);
void USART1_SendString(char *str);
void USART1_RecvString(char *str);
typedef struct{
	char data[SIZE_OF_MAX];
	volatile u8 flag;
	u8 num;
}USART_INFO;

extern USART_INFO usart1_info;
extern USART_INFO usart2_info;
extern USART_INFO usart6_info;


#endif