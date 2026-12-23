#ifndef _DELAY_H

#define _DELAY_H
#define SYSTEM_SUPPORT_OS 1
#include "stm32f4xx.h" 

void Delay_Nop_us();
void Delay_Nop_ms(u32 ms);
void SysTick_delay_us(u32 us);
void SysTick_delay_ms(u16 ms);
void delay_us(u32 us);
void delay_ms(u32 ms);
void delay_init(u8 SYSCLK);
#endif