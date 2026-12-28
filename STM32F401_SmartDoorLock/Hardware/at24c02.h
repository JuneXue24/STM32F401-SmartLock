#ifndef _AT24C02_H
#define _AT24C02_H
#include "stm32f4xx.h"
#include "iic.h"
#include "main.h"

#define AT24C02_ADDRW 0xA0
#define AT24C02_ADDRR 0xA1

#define AT24C02_ADDRW_ERROR 1
#define AT24C02_ADD_ERROR 2
#define AT24C02_DATA_ERROR 3
#define AT24C02_OVER_FLOW 4
#define AT24C02_WRITE_ERROR 5
#define AT24C02_LEN_ERROR 6

#define AT24C02_SUCC 0

#define EEPROM_INIT_ADDR    0x00
#define EEPROM_INIT_FLAG    0xA5

extern u8 AT24C02_Start_Flag;


void AT24C02_Init(void);
u8 AT24C02_WriteByte(u8 add,u8 data);
u8 AT24C02_ReadByte(u8 add,u8 *data);
u8 AT24C02_WritePage(u8 add, u8 len, u8* data);
u8 AT24C02_RaedBytes(u8 add, u8 len, u8* data);
u8 AT24C02_WritePages(u8 add, u8 len, u8* data);
u8 System_IsFirstBoot(void);

#endif