#ifndef _APP_H
#define _APP_H
#include "stm32f4xx.h"
#include "string.h"
#include "stdlib.h"
#include "FreeRTOS.h"
#include "task.h"
#include "led.h"
#include "key.h"
#include "usart1.h"
#include "usart2.h"
#include "delay.h"
#include "l9110.h"
#include "NV400.h"
#include "usart6.h"
#include "MG200.h"
#include "spi.h"
#include "rfid.h"
#include "iic.h"
#include "at24c02.h"
#include "CY8CMBR3116.h"
#include "lcd.h"
#include "w25q64.h"
#include "dma.h"


void App_Init(void);
void Start_TaskFunction(void *arg);
void Task1(void *arg);
void Task2(void *arg);
/*********¾ä±úÉùÃ÷************/
extern TaskHandle_t Start_TaskHandle;
extern TaskHandle_t Task1_Handle;
extern TaskHandle_t Task2_Handle;

#endif