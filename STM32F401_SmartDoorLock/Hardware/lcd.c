#include "lcd.h"

/*******
函数名称：LCD_Pin_Iint
函数功能：LCD引脚初始化
函数返回值：void
函数参数：void
备注：
    CD_SPI2_CS--片选线--软件模拟（推挽输出）PB12
    LCD_DC--数据命令--  推挽输出 PB14/
    LCD_RESET--复位线 --  推挽输出 PB10	
*******/
void LCD_Pin_Init(void)
{
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE);
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.GPIO_Pin = (GPIO_Pin_10|GPIO_Pin_14|GPIO_Pin_12);
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOB,&GPIO_InitStruct);

    LCD_CS_H;
    LCD_RESET_H;
}

/*****************
函数名称：Lcd_Light_Init
函数功能：LCD背光初始化
函数返回值：void
函数参数：void
备注：
   PB1 -- TIM3 -- CH4
*******************/

void Lcd_Light_Init(void)
{
    //RCC时钟GPIO使能和定时器使能
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    //配置GPIO,配置为复用推挽
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_25MHz;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOB,&GPIO_InitStruct);
    GPIO_PinAFConfig(GPIOB,GPIO_PinSource1,GPIO_AF_TIM3);
    //配置定时器
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct = {0};
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInitStruct.TIM_Period = 1000 - 1;
    TIM_TimeBaseInitStruct.TIM_Prescaler = 84 - 1;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStruct);
    //配置PWM模式
    TIM_OCInitTypeDef TIM_OCInitStruct = {0};
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_Pulse = 0;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC4Init(TIM3, &TIM_OCInitStruct);
    //开启CCR预装载
    //TIM_OC4PreloadConfig(TIM3, TIM_OCPreload_Enable);
    //开启ARR预装载
    //TIM_ARRPreloadConfig(TIM3, ENABLE);
    //产生更新事件
    //TIM_GenerateEvent(TIM3, TIM_EventSource_Update);
    //清除标志位
    //TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
    //使能时钟
    TIM_Cmd(TIM3, ENABLE);
}

/******** 
 * 函数名称：LCD_SetLight
 * 函数功能：设置背光灯亮度
 * 函数返回值：void
 * 函数参数：u8 light 亮度百分比
 * 声明： 
 *      PB1 -- LED_LEKD  TIM3_CH4
 * *********/
void LCD_SetLight(int16_t light)
{
    TIM_SetCompare4(TIM3, light*10);
}

/******************************************************
*函 数 名：LCD_Send_Cmd
*函数功能：LCD发送一个指令
*参    数：u8 cmd 指令
*返 回 值：None
*备    注：
*******************************************************/
void LCD_Send_Cmd(u8 cmd)
{
    LCD_DC_CMD;
    LCD_CS_L;
    SPI2_Transfer(cmd);
    LCD_CS_H;
}

/******************************************************
*函 数 名：LCD_Send_Data8
*函数功能：LCD发送一个字节数据
*参    数：u8 dat 数据
*返 回 值：None
*备    注：
*******************************************************/
void LCD_Send_Data8(u8 dat)
{
    LCD_DC_DATA;
    LCD_CS_L;
    SPI2_Transfer(dat);
    LCD_CS_H;
}

/******************************************************
*函 数 名：LCD_Init
*函数功能：LCD初始化
*参    数：None
*返 回 值：None
*备    注：
*******************************************************/
void LCD_Init(void)
{
	SPI2_Init();
	LCD_Pin_Init();
	Lcd_Light_Init();
	delay_ms(1);

	LCD_RESET_L;
	delay_ms(1);
	LCD_RESET_H;
	delay_ms(1);

	/* start initial sequence */ 
	LCD_Send_Cmd(0x36);
	LCD_Send_Data8(0x00);

	LCD_Send_Cmd(0x3A); //选择色位深指令
	LCD_Send_Data8(0x05);//16bbp

	LCD_Send_Cmd(0xB2);
	LCD_Send_Data8(0x0C);
	LCD_Send_Data8(0x0C);
	LCD_Send_Data8(0x00);
	LCD_Send_Data8(0x33);
	LCD_Send_Data8(0x33); 

	LCD_Send_Cmd(0xB7); 
	LCD_Send_Data8(0x35);  

	LCD_Send_Cmd(0xBB);
	LCD_Send_Data8(0x19);

	LCD_Send_Cmd(0xC0);
	LCD_Send_Data8(0x2C);

	LCD_Send_Cmd(0xC2);
	LCD_Send_Data8(0x01);

	LCD_Send_Cmd(0xC3);
	LCD_Send_Data8(0x12);   

	LCD_Send_Cmd(0xC4);
	LCD_Send_Data8(0x20);  

	LCD_Send_Cmd(0xC6); 
	LCD_Send_Data8(0x0F);    

	LCD_Send_Cmd(0xD0); 
	LCD_Send_Data8(0xA4);
	LCD_Send_Data8(0xA1);

	LCD_Send_Cmd(0xE0);
	LCD_Send_Data8(0xD0);
	LCD_Send_Data8(0x04);
	LCD_Send_Data8(0x0D);
	LCD_Send_Data8(0x11);
	LCD_Send_Data8(0x13);
	LCD_Send_Data8(0x2B);
	LCD_Send_Data8(0x3F);
	LCD_Send_Data8(0x54);
	LCD_Send_Data8(0x4C);
	LCD_Send_Data8(0x18);
	LCD_Send_Data8(0x0D);
	LCD_Send_Data8(0x0B);
	LCD_Send_Data8(0x1F);
	LCD_Send_Data8(0x23);

	LCD_Send_Cmd(0xE1);
	LCD_Send_Data8(0xD0);
	LCD_Send_Data8(0x04);
	LCD_Send_Data8(0x0C);
	LCD_Send_Data8(0x11);
	LCD_Send_Data8(0x13);
	LCD_Send_Data8(0x2C);
	LCD_Send_Data8(0x3F);
	LCD_Send_Data8(0x44);
	LCD_Send_Data8(0x51);
	LCD_Send_Data8(0x2F);
	LCD_Send_Data8(0x1F);
	LCD_Send_Data8(0x1F);
	LCD_Send_Data8(0x20);
	LCD_Send_Data8(0x23);

	LCD_Send_Cmd(0x21); 
	LCD_Send_Cmd(0x11); 
	LCD_Send_Cmd(0x29);
	
	LCD_SetLight(10);
	LCD_Clear(WHITE);
}

/******************************************************
*函 数 名：LCD_Send_Data8
*函数功能：LCD发送一个字节数据
*参    数：u8 dat 数据
*返 回 值：None
*备    注：
*******************************************************/
void LCD_Send_Data(u16 dat)
{
    LCD_DC_DATA;
    LCD_CS_L;
    SPI2_Transfer(dat>>8);
    SPI2_Transfer(dat&0xff);
    LCD_CS_H;
}

/******************************************************
*函 数 名：LCD_Address_Set
*函数功能：LCD光标设置
*参    数：u16 x1, u16 y1, u16 x2, u16 y2  起始x 起始y  结束x  结束y
*返 回 值：None
*备    注：
*******************************************************/
void LCD_Address_Set(u16 x1, u16 y1, u16 x2, u16 y2)
{
    LCD_Send_Cmd(0x2a);//发送始末列地址
    LCD_Send_Data(x1);
    LCD_Send_Data(x2);
    LCD_Send_Cmd(0x2b);
    LCD_Send_Data(y1);
    LCD_Send_Data(y2);
    LCD_Send_Cmd(0x2c);
}

/******************************************************
*函 数 名：LCD_Clear
*函数功能：LCD清屏函数
*参    数：u16 color
*返 回 值：None
*备    注：
*******************************************************/
void LCD_Clear(u16 color)
{
    LCD_Address_Set(0,0,LCD_W-1,LCD_H-1);
    for(int i = 0; i<(LCD_W*LCD_H); i++)
    {
        LCD_Send_Data(color);
    }
}

/******************************************************
*函 数 名：LCD_ClearArea
*函数功能：LCD局部清屏函数
*参    数：u8 x0,u8 y0,u8 wide,u8 high,u16 color
*返 回 值：None
*备    注：
*******************************************************/
void LCD_ClearArea(u8 x0,u8 y0,u8 wide,u8 high,u16 color)
{
    LCD_Address_Set(x0,y0,wide+x0-1,high+y0-1);
	for(int i = 0; i<(LCD_W*LCD_H); i++)
    {
        LCD_Send_Data(color);
    }
}

/******************************************************
*函 数 名：LCD_Point
*函数功能：LCD打点
*参    数：u16 color
*返 回 值：None
*备    注：
*******************************************************/
void LCD_Point(u16 x,u16 y,u16 color)
{
	LCD_Address_Set(x,y,x,y);
	LCD_Send_Data(color);
}

/******************************************************
*函 数 名：LCD_ShowChar8X16
*函数功能：显示一个字符
*参    数：uint16_t x0, uint16_t y0, const uint8_t *font, uint16_t color, uint16_t bgcolor
*返 回 值：None
*备    注：
*******************************************************/
void LCD_ShowChar8X16(uint16_t x0, uint16_t y0, char Char, uint16_t color, uint16_t bgcolor)
{
	int i = 0, j = 0;
    u16 data = 0;

    //一次性设置16×16显示区域
    LCD_Address_Set(x0,y0,x0+15,y0+15);

    for(i = 0; i < 16; i++)
    {
        data = (ASCII_8X16[Char - ' '][i*2] << 8) | ASCII_8X16[Char - ' '][i*2+1];

        for(j = 0; j < 8; j++)
        {
            if(data & (0x80 >> j))
            {
                LCD_Send_Data(color);
            }
            else
            {
                LCD_Send_Data(bgcolor);
            }
        }
    }
}


/******************************************************
*函 数 名：LCD_ShowChar16X16
*函数功能：显示一个字符
*参    数：uint16_t x0, uint16_t y0, const uint8_t *font, uint16_t color, uint16_t bgcolor
*返 回 值：None
*备    注：
*******************************************************/
void LCD_ShowChar16X16(uint16_t x0,uint16_t y0,const uint8_t *Char,uint16_t color,uint16_t bgcolor)
{
    int i = 0, j = 0;
    u16 data = 0;

    //一次性设置16×16显示区域
    LCD_Address_Set(x0,y0,x0+15,y0+15);

    for(i = 0; i < 16; i++)
    {
        data = ((u16)Char[i*2] << 8) | Char[i*2+1];

        for(j = 0; j < 16; j++)
        {
            if(data & (0x8000 >> j))
            {
                LCD_Send_Data(color);
            }
            else
            {
                LCD_Send_Data(bgcolor);
            }
        }
    }
}

/******************************************************
*函 数 名：LCD_ShowChar32X16
*函数功能：显示一个字符
*参    数：uint16_t x0, uint16_t y0, const uint8_t *font, uint16_t color, uint16_t bgcolor
*返 回 值：None
*备    注：
*******************************************************/
void LCD_ShowChar32X32(uint16_t x0,uint16_t y0,const uint8_t *Char,uint16_t color,uint16_t bgcolor)
{
    int i = 0, j = 0;
    u32 data = 0;

    LCD_Address_Set(x0,y0,x0+31,y0+31);

    for(i = 0; i < 32; i++)
    {
        //将4个8位数据合并成32位数据
        data = ((u32)Char[i*4]   << 24)
             | ((u32)Char[i*4+1] << 16)
             | ((u32)Char[i*4+2] << 8)
             | ((u32)Char[i*4+3]);

        //从最高位开始逐位提取
        for(j = 0; j < 32; j++)
        {
            if(data & (0x80000000UL >> j))
            {
                LCD_Send_Data(color);
            }
            else
            {
                LCD_Send_Data(bgcolor);
            }
        }
    }
}

/******************************************************
*函 数 名：LCD_ShowChar
*函数功能：显示任意尺寸的一个字符
*参    数：uint16_t x0, uint16_t y0, const uint8_t *font, uint16_t color, uint16_t bgcolor
*返 回 值：None
*备    注：
*******************************************************/
void LCD_ShowChar(uint16_t x0,uint16_t y0,uint16_t width,uint16_t height,const uint8_t *Char,uint16_t color,uint16_t bgcolor)
{
    u16 i = 0, j = 0;

    //计算每行需要的字节数，向上取整
    u16 bytes = (width + 7) / 8;

    if(width == 0 || height == 0)
        return;

    LCD_Address_Set(x0,y0,
                    x0+width-1,y0+height-1);

    for(i = 0; i < height; i++)
    {
        for(j = 0; j < width; j++)
        {
            if(Char[i*bytes+j/8] & (0x80 >> (j%8)))
            {
                LCD_Send_Data(color);
            }
            else
            {
                LCD_Send_Data(bgcolor);
            }
        }
    }
}

void LCD_ShowPicture(u16 x,u16 y,u16 wide,u16 high,const uint8_t *font)
{
    u32 size = (u32)wide * high * 2U;

    if(font == NULL || wide == 0 || high == 0)
        return;

    if(x >= LCD_W || y >= LCD_H)
        return;

    if(wide > LCD_W-x || high > LCD_H-y)
        return;

    //设置图片显示区域
    LCD_Address_Set(x,y,x+wide-1,y+high-1);

    //进入数据传输模式
    LCD_DC_DATA;
    LCD_CS_L;

    //连续发送图片数据
    while(size--)
    {
        SPI2_Transfer(*font++);
    }

    //确保SPI最后一位发送完成
    while(SPI_I2S_GetFlagStatus(SPI2,SPI_I2S_FLAG_BSY)
          == SET);

    LCD_CS_H;
}


/******************************************************
*函数名称：LCD_ShowString
*函数功能：显示任意尺寸的ASCII字符串
*参数说明：
*    x0,y0   起始坐标
*    wide    字符宽度
*    high    字符高度
*    str     字符串
*    font    ASCII字库
*    color   字符颜色
*    bgcolor 背景颜色
*******************************************************/
void LCD_ShowString(u16 x0,u16 y0,u16 wide,u16 high,const char *str,const uint8_t *font,u16 color,u16 bgcolor)
{
    u32 x = x0;
    u32 y = y0;

    u32 font_size = 0;
    u32 offset = 0;

    //参数检查
    if(!str || !font || wide == 0 || high == 0)
        return;

    if(x >= LCD_W || y >= LCD_H)
        return;

    if(wide > LCD_W-x || high > LCD_H-y)
        return;

    //计算单个字模所占字节数
    font_size = ((wide + 7U) / 8U) * high;

    while(*str)
    {
        //处理主动换行
        if(*str == '\n')
        {
            x = x0;
            y += high;
            str++;
            continue;
        }

        //判断是否为可打印ASCII字符
        if(*str >= ' ' && *str <= '~')
        {
            //自动换行
            if(x + wide > LCD_W)
            {
                x = x0;
                y += high;
            }

            //纵向越界检查
            if(y + high > LCD_H)
                break;

            //计算字符在字库中的偏移地址
            offset = (*str - ' ') * font_size;

            //显示当前字符
            LCD_ShowChar(x,y,wide,high,
                         font+offset,color,bgcolor);

            //移动到下一个字符位置
            x += wide;
        }

        str++;
    }
}

/******************************************************
*函 数 名：LCD_ShowChinese16X16
*函数功能：显示一个汉字
*参    数：uint16_t x0, uint16_t y0, const char *ch, uint16_t color, uint16_t bgcolor
*返 回 值：None
*备    注：
*******************************************************/
u8 LCD_ShowChinese16X16(uint16_t x0, uint16_t y0, const char *ch, uint16_t color, uint16_t bgcolor)
{
	u16 pcolor = 0;
	// 在HZ数组中查找汉字
    for(uint8_t i = 0; i < sizeof(HZ16X16)/sizeof(HZ16X16[0]); i++) //几个汉字就遍历多少次
	{
        // 比较汉字编码（GBK编码前2字节）
        if(ch[0] == HZ16X16[i][0] && ch[1] == HZ16X16[i][1]) 			
		{
            const uint8_t *font = Chinese16X16[i]; // 获取传入字模数据
            for(uint8_t row = 0; row < 16; row++) 
			{
                uint8_t highByte = font[row * 2];
                uint8_t lowByte = font[row * 2 + 1];
                
				for(uint8_t col=0;col<16;col++)//遍历列   
				{
					if(col<8)//判断高字节
						pcolor = (highByte&(0x80>>col))?color:bgcolor;
					else//判断低字节
						pcolor = (lowByte&(0x80>>(col-8)))?color:bgcolor;
					LCD_Point(x0+col,y0+row,pcolor);
				}
            }
			return 1;//成功显示
        }
    }
	return 0;//显示失败
}
/******************************************************
*函 数 名：LCD_ShowChinese32X32
*函数功能：显示一个汉字
*参    数：uint16_t x0, uint16_t y0, const char *ch, uint16_t color, uint16_t bgcolor
*返 回 值：None
*备    注：
*******************************************************/
u8 LCD_ShowChinese32X32(uint16_t x0, uint16_t y0, const char *ch, uint16_t color, uint16_t bgcolor)
{
	 u16 pcolor = 0;
    
    // 在HZ数组中查找汉字
    for(uint8_t i = 0; i < sizeof(HZ32X32)/sizeof(HZ32X32[0]); i++) 
    {
        // 比较汉字编码（GBK编码前2字节）
        if(ch[0] == HZ32X32[i][0] && ch[1] == HZ32X32[i][1]) 
        {
            const uint8_t *font = Chinese32X32[i]; // 获取字模数据
            
            for(uint8_t row = 0; row < 32; row++) 
            {
                // 每行4字节数据（32位）
                uint8_t byte1 = font[row * 4];     // 第1字节（前8列）
                uint8_t byte2 = font[row * 4 + 1]; // 第2字节（8-15列）
                uint8_t byte3 = font[row * 4 + 2]; // 第3字节（16-23列）
                uint8_t byte4 = font[row * 4 + 3]; // 第4字节（24-31列）
                
                for(uint8_t col = 0; col < 32; col++) 
                {
                    // 根据列位置选择对应的字节
                    if(col < 8) 
                        pcolor = (byte1 & (0x80 >> col)) ? color : bgcolor;
                    else if(col < 16) 
                        pcolor = (byte2 & (0x80 >> (col-8))) ? color : bgcolor;
                    else if(col < 24) 
                        pcolor = (byte3 & (0x80 >> (col-16))) ? color : bgcolor;
                    else 
                        pcolor = (byte4 & (0x80 >> (col-24))) ? color : bgcolor;                  
                    LCD_Point(x0+col, y0+row, pcolor);
                }
            }
            return 1; // 成功显示
        }
    }
    return 0; // 未找到对应汉字
}
/******************************************************
*函 数 名：LCD_ShowChar16X32
*函数功能：显示一个字符
*参    数：uint16_t x0, uint16_t y0, const uint8_t *font, uint16_t color, uint16_t bgcolor
*返 回 值：None
*备    注：
*******************************************************/
void LCD_ShowChar16X32(uint16_t x0, uint16_t y0, char Char, uint16_t color, uint16_t bgcolor)
{
	u8 row=0,col=0;
	u16 pcolor=0;
	u8 highpyte=0,lowbyte=0;
	for(row=0;row<32;row++)
	{
		highpyte=ASCII_16X32[Char-' '][row*2];
		lowbyte=ASCII_16X32[Char-' '][row*2+1];
		for(col=0;col<16;col++)
		{
			
			if(col<8)
				pcolor=(highpyte&(0x80>>col)?color:bgcolor);
			else if(col>8)
				pcolor=(lowbyte&(0x80>>(col-8))?color:bgcolor);
			LCD_Point(x0+col,y0+row,pcolor);
		}
	}
}

/******************************************************
*函 数 名：LCD_ShowSuperString
*函数功能：显示一个字符串（汉字和英文可混合）
*参    数：uint16_t x0, uint16_t y0, const char *str, uint16_t color, uint16_t bgcolor, uint8_t fontSize
*返 回 值：None
*备    注：
*******************************************************/
void LCD_ShowSuperString(uint16_t x0, uint16_t y0, const char *str, uint16_t color, uint16_t bgcolor, uint8_t fontSize)
{
     uint16_t x = x0;
    uint16_t y = y0;
    uint8_t charWidth, charHeight, asciiWidth;
    
    // 设置字体尺寸参数
    if(fontSize == LCD_16X16) {
        charWidth = 16;    // 中文字符宽度
        charHeight = 16;   // 字符高度
        asciiWidth = 8;    // ASCII字符宽度
    } else {  // LCD_32X32
        charWidth = 32;
        charHeight = 32;
        asciiWidth = 16;
    }
    
    uint16_t lcdWidthLimit = LCD_W - charWidth;
    
    while(*str != '\0') {
        // 判断字符类型 (GBK中文最高位为1)
        if((*str & 0x80) != 0) {
            // 处理中文字符(GBK)
            if(*(str+1) != '\0') {
                if(fontSize == LCD_16X16) {
                    if(LCD_ShowChinese16X16(x, y, str, color, bgcolor)) {
                        x += charWidth;
                    }
                } else {
                    if(LCD_ShowChinese32X32(x, y, str, color, bgcolor)) {
                        x += charWidth;
                    }
                }
                str += 2;  // 跳过GBK编码的2字节
            } else {
                str++;  // 不完整的编码，跳过
            }
        } else {
            // 处理ASCII字符
            if(*str >= ' ' && *str <= '~') {
                if(fontSize == LCD_16X16) {
                    LCD_ShowChar8X16(x, y, *str, color, bgcolor);
                    x += asciiWidth;
                } else {
                    LCD_ShowChar16X32(x, y, *str, color, bgcolor);
                    x += asciiWidth;
                }
            }
            str++;
        }
        
        // 检查是否需要换行
        if(x > lcdWidthLimit) {
            x = 0;
            y += charHeight;
        }
    }
}

/************************************************************************支持字库*******************************************/
/******************************************************
* 函数名：LCD_ShowChar_FromFlash
* 功能：从Flash读取并显示ASCII字符
* 参数：
*   x0, y0    - 起始坐标
*   color      - 字体颜色
*   bgcolor    - 背景颜色
*   fontSize   - 字体大小(16/32)
*   ch         - 要显示的字符
* 备注：地址匹配您实际的字库烧录位置
*******************************************************/
void LCD_ShowChar_FromFlash(uint16_t x0, uint16_t y0, uint16_t color, uint16_t bgcolor, uint8_t fontSize, char ch)
{
    uint8_t fontBuff[64] = {0};
    uint32_t addr = 0x020000; // 字库起始地址
    
    switch(fontSize) {
        case LCD_16X16: 
//            addr += 0x00000000 + (ch - ' ') * 16; // ASC16.bin偏移
		    addr += 0x00000000 + ch * 16; // ASC16.bin偏移
            W25Q64_ReadData(addr, 16, fontBuff);
            for(uint8_t row=0; row<16; row++) {
                for(uint8_t col=0; col<8; col++) {
                    uint16_t pColor = (fontBuff[row] & (0x80>>col)) ? color : bgcolor;
                    LCD_Point(x0+col, y0+row, pColor);
                }
            }
            break;
            
        case LCD_32X32: 
//            addr += 0x00000806 + (ch - ' ') * 64; // ASC32.bin偏移(从0x020000+0x00000806开始)
			addr += 0x00000806 + ch * 64;
            W25Q64_ReadData(addr, 64, fontBuff);
            for(uint8_t row=0; row<32; row++) {
                uint8_t highByte = fontBuff[2*row];
                uint8_t lowByte = fontBuff[2*row+1];
                for(uint8_t col=0; col<16; col++) {
                    uint16_t pColor = (col<8) ? 
                        ((highByte & (0x80>>col)) ? color : bgcolor) :
                        ((lowByte & (0x80>>(col-8))) ? color : bgcolor);
                    LCD_Point(x0+col, y0+row, pColor);
                }
            }
            break;
    }
}

/******************************************************
* 函数名：LCD_ShowChinese_FromFlash
* 功能：从Flash读取并显示汉字
* 参数：
*   x0, y0    - 起始坐标
*   color      - 字体颜色
*   bgcolor    - 背景颜色
*   fontSize   - 字体大小(16/32)
*   ch         - 要显示的汉字(GBK编码)
* 返回值：1-成功 0-失败
* 备注：地址匹配您实际的字库烧录位置
*******************************************************/
u8 LCD_ShowChinese_FromFlash(uint16_t x0, uint16_t y0, uint16_t color, uint16_t bgcolor, uint8_t fontSize, const char *ch)
{
    uint8_t fontBuff[128] = {0};
    uint32_t addr = 0x020000; // 字库起始地址
    
    switch(fontSize) {
        case LCD_16X16: 
            addr += 0x0000280C + ((ch[0]-0xa1)*94 + (ch[1]-0xa1)) * 32; // HZK16.bin偏移
            W25Q64_ReadData(addr, 32, fontBuff);
            for(uint8_t row=0; row<16; row++) {
                uint8_t highByte = fontBuff[2*row];
                uint8_t lowByte = fontBuff[2*row+1];
                for(uint8_t col=0; col<16; col++) {
                    uint16_t pColor = (col<8) ? 
                        ((highByte & (0x80>>col)) ? color : bgcolor) :
                        ((lowByte & (0x80>>(col-8))) ? color : bgcolor);
                    LCD_Point(x0+col, y0+row, pColor);
                }
            }
            return 1;
            
        case LCD_32X32: 
            addr += 0x00042652 + ((ch[0]-0xa1)*94 + (ch[1]-0xa1)) * 128; // HZK32.bin偏移
            W25Q64_ReadData(addr, 128, fontBuff);
            for(uint8_t row=0; row<32; row++) {
                uint8_t byte1 = fontBuff[4*row];
                uint8_t byte2 = fontBuff[4*row+1];
                uint8_t byte3 = fontBuff[4*row+2];
                uint8_t byte4 = fontBuff[4*row+3];
                for(uint8_t col=0; col<32; col++) {
                    uint16_t pColor;
                    if(col < 8) pColor = (byte1 & (0x80>>col)) ? color : bgcolor;
                    else if(col < 16) pColor = (byte2 & (0x80>>(col-8))) ? color : bgcolor;
                    else if(col < 24) pColor = (byte3 & (0x80>>(col-16))) ? color : bgcolor;
                    else pColor = (byte4 & (0x80>>(col-24))) ? color : bgcolor;
                    LCD_Point(x0+col, y0+row, pColor);
                }
            }
            return 1;
    }
    return 0;
}

/******************************************************
* 函数名：LCD_ShowString_FromFlash
* 功能：显示中英文混合字符串(从Flash字库读取)
* 参数：
*   x0, y0    - 起始坐标
*   color      - 字体颜色
*   bgcolor    - 背景颜色
*   fontSize   - 字体大小(16/32)
*   str        - 要显示的字符串(GBK编码中文+ASCII英文)
*******************************************************/
void LCD_ShowString_FromFlash(uint16_t x0, uint16_t y0, uint16_t color,uint16_t bgcolor, uint8_t fontSize, const char *str)
{
    uint16_t x = x0;
    uint16_t y = y0;
    uint8_t charWidth = (fontSize == LCD_16X16) ? 16 : 32;
    uint8_t asciiWidth = (fontSize == LCD_16X16) ? 8 : 16;
    
    while(*str != '\0') {
        if((*str & 0x80) != 0) { // 中文字符
            if(*(str+1) != '\0') {
                if(LCD_ShowChinese_FromFlash(x, y, color, bgcolor, fontSize, str)) {
                    x += charWidth;
                    str += 2;
                }
            } else {
                str++;
            }
        } else { // ASCII字符
            if(*str >= ' ' && *str <= '~') {
                LCD_ShowChar_FromFlash(x, y, color, bgcolor, fontSize, *str);
                x += asciiWidth;
            }
            str++;
        }
        
        if(x > LCD_W - charWidth) {
            x = 0;
            y += charWidth;
        }
    }
}
/******************************************************
* 函数名：LCD_ShowNum_FromFlash
* 函数功能：显示整数（基于Flash外部ASCII字库）
* 参数：
*   x0, y0    - 起始坐标
*   num       - 要显示的整数（支持有符号int32_t）
*   color     - 字体颜色
*   bgcolor   - 背景颜色
*   fontSize  - 字体大小(LCD_16X16 / LCD_32X32)
*   len       - 显示位数（不足补空格，0=自动适应）
* 返回值：None
* 备注：依赖Flash中的ASC16.bin/ASC32.bin字库，已修复数字顺序问题
*******************************************************/
void LCD_ShowNum_FromFlash(uint16_t x0, uint16_t y0, int32_t num, uint16_t color, uint16_t bgcolor, uint8_t fontSize, uint8_t len)
{
    uint16_t x = x0;
    uint8_t asciiWidth = (fontSize == LCD_16X16) ? 8 : 16; // 单个数字的宽度
    uint8_t buffer[12] = {0}; // 缓存数字字符（int32_t最大11位数字+符号）
    uint8_t digitCount = 0;   // 实际数字位数
    uint8_t isNegative = 0;   // 是否为负数
    uint32_t tempNum;         // 临时存储无符号数字

    // 1. 处理负数：转为正数，标记符号
    if (num < 0) {
        isNegative = 1;
        tempNum = (uint32_t)(-num);
    } else {
        tempNum = (uint32_t)num;
    }

    // 2. 数字转字符（从低位到高位存储）
    if (tempNum == 0) {
        buffer[digitCount++] = '0';
    } else {
        while (tempNum > 0 && digitCount < 11) {
            buffer[digitCount++] = (tempNum % 10) + '0'; // 取个位数字
            tempNum /= 10;
        }
    }

    // 3. 加上负号（如果是负数）
    if (isNegative) {
        buffer[digitCount++] = '-';
    }

    // 4. 计算实际显示长度（补空格或截断）
    uint8_t showLen = (len == 0) ? digitCount : len;
    if (showLen < digitCount) {
        digitCount = showLen; // 截断处理
    }

    // 5. 先输出需要补充的空格
    uint8_t spaceCount = showLen - digitCount;
    for (uint8_t i = 0; i < spaceCount; i++) {
        LCD_ShowChar_FromFlash(x, y0, color, bgcolor, fontSize, ' ');
        x += asciiWidth;
    }

    // 6. 从高位到低位输出数字（修正核心：直接反向遍历缓冲区）
    for (int8_t i = digitCount - 1; i >= 0; i--) {
        LCD_ShowChar_FromFlash(x, y0, color, bgcolor, fontSize, buffer[i]);
        x += asciiWidth;
    }
}
