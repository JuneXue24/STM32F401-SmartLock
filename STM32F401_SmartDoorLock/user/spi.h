#ifndef _SPI_H
#define _SPI_H
#include "stm32f4xx.h"
#include "delay.h"
#define SPI_IO 0	//1：io口模拟；0：硬件流

#define SPI3_SCK_H (GPIO_SetBits(GPIOC, GPIO_Pin_10))
#define SPI3_SCK_L (GPIO_ResetBits(GPIOC, GPIO_Pin_10))

#define SPI3_MOSI_H (GPIO_SetBits(GPIOC, GPIO_Pin_12))
#define SPI3_MOSI_L (GPIO_ResetBits(GPIOC, GPIO_Pin_12))

#define SPI3_MISO_R (GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_11))

#define SPI2_SCK_H (GPIO_SetBits(GPIOB, GPIO_Pin_13))
#define SPI2_SCK_L (GPIO_ResetBits(GPIOB, GPIO_Pin_13))

#define SPI2_MOSI_H (GPIO_SetBits(GPIOB, GPIO_Pin_15))
#define SPI2_MOSI_L (GPIO_ResetBits(GPIOB, GPIO_Pin_15))


void SPI3_Init(void);
u8 SPI3_Transfer(u8 tbuf);

void SPI2_Init(void);
u8 SPI2_Transfer(u8 tbuf);
#endif