#ifndef _IIC_H
#define _IIC_H
#include "stm32f4xx.h"
#include "delay.h"

#define IIC3_SCL_H (GPIO_SetBits(GPIOA, GPIO_Pin_8))
#define IIC3_SCL_L (GPIO_ResetBits(GPIOA, GPIO_Pin_8))

#define IIC3_SDA_H (GPIO_SetBits(GPIOC, GPIO_Pin_9))
#define IIC3_SDA_L (GPIO_ResetBits(GPIOC, GPIO_Pin_9))

#define IIC3_SDA_R (GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_9))

#define IIC3_ACK 0
#define IIC3_NACK 1

#define IIC1_SCL_H (GPIO_SetBits(GPIOB, GPIO_Pin_6))
#define IIC1_SCL_L (GPIO_ResetBits(GPIOB, GPIO_Pin_6))

#define IIC1_SDA_H (GPIO_SetBits(GPIOB, GPIO_Pin_7))
#define IIC1_SDA_L (GPIO_ResetBits(GPIOB, GPIO_Pin_7))

#define IIC1_SDA_R (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_7))

#define IIC1_ACK   0
#define IIC1_NACK  1

void IIC3_Init(void);
void IIC3_Start(void);
void IIC3_Stop(void);
void IIC3_SendAck(u8 ack);
u8 IIC3_RecvAck(void);
u8 IIC3_SendByte(u8 data);
u8 IIC3_RecvByte(u8 ack);

void IIC1_Init(void);
void IIC1_Init(void);
void IIC1_Start(void);
void IIC1_Stop(void);
void IIC1_SendAck(u8 ack);
u8 IIC1_RecvAck(void);
u8 IIC1_SendByte(u8 data);
u8 IIC1_RecvByte(u8 ack);

#endif