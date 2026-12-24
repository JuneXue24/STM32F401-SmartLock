#ifndef _MG_200_H
#define _MG_200_H
#include "stm32f4xx.h"
#include "usart6.h"

#define FingerPrint_ON GPIO_SetBits(GPIOC,GPIO_Pin_1)
#define FingerPrint_OFF GPIO_ResetBits(GPIOC,GPIO_Pin_1)
#define FingerPrint_READ GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_0)
void FingerPrint_Init(void);
void FingerPrint_SendData(u8 cmd,u8 par);
u8 FingerPrint_AnalyseData(u8 cmd,u8 *ret,u8 *par);
u8 FingerPrint_CaptureExtract(u8 par);
u8 FingerPrint_Enroll(u8 par);

#endif