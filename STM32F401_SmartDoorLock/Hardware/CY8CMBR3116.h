#ifndef _CY8CMBR3116_H
#define _CY8CMBR3116_H
#include "stm32f4xx.h"
#include "iic.h"
#include "delay.h"
#include "usart1.h"
#include "NV400.h"
#include "string.h"
#define TOUCHKEY_RES_H (GPIO_SetBits(GPIOA, GPIO_Pin_1))
#define TOUCHKEY_RES_L (GPIO_ResetBits(GPIOA, GPIO_Pin_1))
#define TOUCHKEY_ADDR (0x37<<1)

#define BUTTON_STA			0xAA		//按键状态寄存器地址
#define SYSTEM_STATUS		0x8a		//0: 非默认的出厂配置	1: 默认的出厂配置
#define CTRL_CMD 			0x86			
#define CTRL_CMD_STATUS		0x88		//0: 没有任何错误		1: 发生了错误
#define CTRL_CMD_ERR		0x89		
//0: 指令执行成功   0xfd：对闪存写入失败  0xfe：CONFIG_CRC 所存储的配置 CRC 校验和与计算得到的配置 CRC 校验和不一致  0xff：指令无效
#define REGCFG_ADDR			0x00 		//配置寄存器起始

#define MAX_PWD 6


void TouchKey_Init(void);
void TouchKey_Start(u8 RW);
u8 TouchKey_WriteData(u8 addr,u8 len,u8 *Wbuf);
u8 TouchKey_ReadData(u8 addr,u8 len,u8 *Rbuf);
u8 TouchKey_RdCfgStatus(void);
u8 TouchKey_WrCmd(u8 cmd);
u8 TouchKey_RdCmdErr(void);
u8 TouchKey_regcfg(u8 dfg_flag);
u8 TouchKey_ReadKey(void);
void TouchKey_PlayVoice(u8 key);
u8 TouchKey_KeyScan(void);
void TouchKey_OpenDoor(void);

extern u8 USSER_PASSWD[10];
extern u8 PWD[10];
extern u8 PWD_NUM;


#endif