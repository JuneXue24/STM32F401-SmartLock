#ifndef _LCD_H
#define _LCD_H
#include "stm32f4xx.h"
#include "spi.h"
#include "delay.h"
#include <stddef.h>
#include "LCDfont.h"
#include "w25q64.h"



#define LCD_CS_H	   (GPIO_SetBits(GPIOB,GPIO_Pin_12))
#define LCD_CS_L      (GPIO_ResetBits(GPIOB,GPIO_Pin_12))

#define LCD_RESET_H    (GPIO_SetBits(GPIOB,GPIO_Pin_10))
#define LCD_RESET_L    (GPIO_ResetBits(GPIOB,GPIO_Pin_10))

#define LCD_DC_DATA    (GPIO_SetBits(GPIOB,GPIO_Pin_14))
#define LCD_DC_CMD     (GPIO_ResetBits(GPIOB,GPIO_Pin_14))

//画笔颜色
#define WHITE         	 0xFFFF
#define BLACK         	 0x0000	  
#define BLUE           	 0x001F  
#define BRED             0XF81F
#define GRED 		 	 0XFFE0
#define GBLUE			 0X07FF
#define RED           	 0xF800
#define MAGENTA       	 0xF81F
#define GREEN         	 0x07E0
#define CYAN          	 0x7FFF
#define YELLOW        	 0xFFE0
#define BROWN 			 0XBC40 //棕色
#define BRRED 			 0XFC07 //棕红色
#define GRAY  			 0X8430 //灰色
#define DARKBLUE      	 0X01CF	//深蓝色
#define LIGHTBLUE      	 0X7D7C	//浅蓝色  
#define GRAYBLUE       	 0X5458 //灰蓝色
#define LIGHTGREEN     	 0X841F //浅绿色
#define LGRAY 			 0XC618 //浅灰色(PANNEL),窗体背景色
#define LGRAYBLUE        0XA651 //浅灰蓝色(中间层颜色)
#define LBBLUE           0X2B12 //浅棕蓝色(选择条目的反色)
#define LCD_W 240
#define LCD_H 240

#define LCD_16X16 	0
#define LCD_32X32 	1

void LCD_Pin_Init(void);
void Lcd_Light_Init(void);
void LCD_SetLight(int16_t light);
void LCD_Send_Cmd(u8 cmd);
void LCD_Send_Data8(u8 dat);
void LCD_Init(void);
void LCD_Send_Data(u16 dat);
void LCD_Address_Set(u16 x1, u16 y1, u16 x2, u16 y2);
void LCD_Clear(u16 color);
void LCD_ClearArea(u8 x0,u8 y0,u8 wide,u8 high,u16 color);
void LCD_Point(u16 x,u16 y,u16 color);
void LCD_ShowChar8X16(uint16_t x0, uint16_t y0, char Char, uint16_t color, uint16_t bgcolor);
void LCD_ShowChar16X16(uint16_t x0,uint16_t y0,const uint8_t *Char,uint16_t color,uint16_t bgcolor);
void LCD_ShowChar32X32(uint16_t x0,uint16_t y0,const uint8_t *Char,uint16_t color,uint16_t bgcolor);
void LCD_ShowChar(uint16_t x0,uint16_t y0,uint16_t width,uint16_t height,const uint8_t *Char,uint16_t color,uint16_t bgcolor);
void LCD_ShowPicture(u16 x,u16 y,u16 wide,u16 high,const uint8_t *font);
void LCD_ShowString(u16 x0,u16 y0,u16 wide,u16 high,const char *str,const uint8_t *font,u16 color,u16 bgcolor);
u8 LCD_ShowChinese32X32(uint16_t x0, uint16_t y0, const char *ch, uint16_t color, uint16_t bgcolor);
u8 LCD_ShowChinese16X16(uint16_t x0, uint16_t y0, const char *ch, uint16_t color, uint16_t bgcolor);
void LCD_ShowChar16X32(uint16_t x0, uint16_t y0, char Char, uint16_t color, uint16_t bgcolor);
void LCD_ShowSuperString(uint16_t x0, uint16_t y0, const char *str, uint16_t color, uint16_t bgcolor, uint8_t fontSize);

/******************************************支持字库*********************************************/
void LCD_ShowChar_FromFlash(uint16_t x0, uint16_t y0, uint16_t color, uint16_t bgcolor, uint8_t fontSize, char ch);
u8 LCD_ShowChinese_FromFlash(uint16_t x0, uint16_t y0, uint16_t color, uint16_t bgcolor, uint8_t fontSize, const char *ch);
void LCD_ShowString_FromFlash(uint16_t x0, uint16_t y0, uint16_t color,uint16_t bgcolor, uint8_t fontSize, const char *str);
/******************************************支持字库*********************************************/

#endif