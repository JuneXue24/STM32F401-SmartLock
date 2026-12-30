#ifndef _W25Q64_H
#define _W25Q64_H
#include "stm32f4xx.h"
#include "spi.h"
#include "delay.h"
#include "usart1.h"


#define W25Q64_CS_H (GPIO_SetBits(GPIOA, GPIO_Pin_4))
#define W25Q64_CS_L (GPIO_ResetBits(GPIOA, GPIO_Pin_4))

#define W25Q64_SUCC 0
#define W25Q64_ADDR_ERROR 1
#define W25Q64_OVERLEN_ERROR 2
#define W25Q64_DATA_ERROR 2

extern u8 zk_flag;

void W25Q64_Init(void);
static void W25Q64_WriteEnable(void);
static u8 W25Q64_ReadStatus(void);
void W25Q64_WriteStatus(u8 data);
void W25Q64_ReadData(u32 addr,u32 len,u8* data);
u8 W25Q64_PageProgram(u32 addr,u32 len,u8* data);
void W25Q64_SectorErase(u32 addr);
void W25Q64_BlockErase(u32 addr);
void W25Q64_ChipErase(void);
u8 W25Q64_WriteBytes(u32 addr,u32 len,u8 *data);
void W25Q64_BlocksErase(u32 addr,u8 len);
void W25Q64_Zk_Erase(u32 addr);
void W25Q64_Test(void);
#endif
