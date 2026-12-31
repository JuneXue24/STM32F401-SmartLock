#ifndef _DMA_H
#define _DMA_H

// LCD清屏缓冲区大小
#define BLOCK_SIZE 4096

// DMA单次最大传输字节数
#define DMA_MAX_SIZE 65535U

// DMA1 Stream4全部状态标志
#define DMA_SPI2_FLAGS (DMA_FLAG_TCIF4  | DMA_FLAG_HTIF4  | DMA_FLAG_TEIF4  | DMA_FLAG_DMEIF4 | DMA_FLAG_FEIF4)

#include "stm32f4xx.h"
#include "lcd.h"
#include "delay.h"

void DMA_SPI2_Init();
ErrorStatus SPI2_DMA_Transfer(const u8* data, u32 size);
void LCD_DMA_Clear(u16 color);
void LCD_DMA_ShowImage(u16 x0, u16 y0,u16 wide, u16 high,const u8* image);

#endif