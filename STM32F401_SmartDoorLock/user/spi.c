#include "spi.h"


/*******
函数名称：Spi3_Init
函数功能：初始化Spi配置
函数返回值：void
函数参数：void
备注：
	RFID_SPI3_SCLK  -- 	PC10/SPI3_SCK		硬件流配置
	RFID_SPI3_MOSI  -- 	PC12/SPI3_MOSI
	RFID_SPI3_MISO  --	PC11/SPI3_MISO
*******/
void SPI3_Init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI3,ENABLE);
	//GPIO配置
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStruct.GPIO_Pin = (GPIO_Pin_10|GPIO_Pin_11|GPIO_Pin_12);
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOC,&GPIO_InitStruct);
	//AF配置
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource10,GPIO_AF_SPI3);
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource11,GPIO_AF_SPI3);
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource12,GPIO_AF_SPI3);
	//SPI配置
	SPI_InitTypeDef SPI_InitStruct = {0};
	SPI_InitStruct.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_8;
	SPI_InitStruct.SPI_CPHA = SPI_CPHA_2Edge;
	SPI_InitStruct.SPI_CPOL = SPI_CPOL_High;
	SPI_InitStruct.SPI_DataSize = SPI_DataSize_8b;
	SPI_InitStruct.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
	SPI_InitStruct.SPI_FirstBit = SPI_FirstBit_MSB;
	SPI_InitStruct.SPI_Mode = SPI_Mode_Master;
	SPI_InitStruct.SPI_NSS = SPI_NSS_Soft;
	SPI_Init(SPI3,&SPI_InitStruct);
	SPI_Cmd(SPI3,ENABLE);
	
	SPI3_SCK_H;//空闲状态是高电平
}

/*******
函数名称：SPI3_Transfer
函数功能：SPI 模式3 传输数据
函数返回值：u8 / u16
函数参数：u8 / u16 
备注：
	RFID_SPI3_SCLK  -- 	PC10/SPI3_SCK		硬件流配置
	RFID_SPI3_MOSI  -- 	PC12/SPI3_MOSI
	RFID_SPI3_MISO  --	PC11/SPI3_MISO
*******/
u8 SPI3_Transfer(u8 tbuf)
{
	u8 rbuf = 0;
	while((SPI_I2S_GetFlagStatus(SPI3,SPI_I2S_FLAG_TXE))!=1);
	SPI3->DR = tbuf;
	
	while((SPI_I2S_GetFlagStatus(SPI3,SPI_I2S_FLAG_RXNE))!=1);
	rbuf = SPI3->DR;
	
	return rbuf;
}



/*******
函数名称：Spi2_Init
函数功能：初始化Spi2配置
函数返回值：void
函数参数：void
备注：
LCD_SPI2_MOSI ------------------  数据线   --------------------控制器配置（复用）软件模拟（推挽输出）
PB15/SPI2_MOSI

LCD_SPI2_SCK------------------------时钟线--------------------------控制器配置（复用）软件模拟（通推挽输出）
PB13/SPI2_SCK/

LCD_SPI2_CS--------------------------片选线--------------------------软件模拟（推挽输出）
PB12

LCD_DC------------------------------数据命令--------------------------  推挽输出
PB14/

LCD_RESET------------------------复位线 ----------------------------  推挽输出
PB10

LCD_LEDK--------------------------背光--------------------------------- 推挽输出
PB1
*******/
void SPI2_Init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2,ENABLE);
	//GPIO配置
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStruct.GPIO_Pin = (GPIO_Pin_13|GPIO_Pin_15);
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOB,&GPIO_InitStruct);
	//AF配置
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource13,GPIO_AF_SPI2);
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource15,GPIO_AF_SPI2);
	//SPI配置
	SPI_InitTypeDef SPI_InitStruct = {0};
	SPI_InitStruct.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_8;
	SPI_InitStruct.SPI_CPHA = SPI_CPHA_2Edge;
	SPI_InitStruct.SPI_CPOL = SPI_CPOL_High;
	SPI_InitStruct.SPI_DataSize = SPI_DataSize_8b;
	SPI_InitStruct.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
	SPI_InitStruct.SPI_FirstBit = SPI_FirstBit_MSB;
	SPI_InitStruct.SPI_Mode = SPI_Mode_Master;
	SPI_InitStruct.SPI_NSS = SPI_NSS_Soft;
	SPI_Init(SPI2,&SPI_InitStruct);
	SPI_Cmd(SPI2,ENABLE);
	
	SPI2_SCK_H;//空闲状态是高电平
}

/*******
函数名称：SPI2_Transfer
函数功能：SPI 模式3 传输数据
函数返回值：u8 / u16
函数参数：u8 / u16 
备注：
LCD_SPI2_MOSI ------------------  数据线   --------------------控制器配置（复用）软件模拟（推挽输出）
PB15/SPI2_MOSI

LCD_SPI2_SCK------------------------时钟线--------------------------控制器配置（复用）软件模拟（通推挽输出）
PB13/SPI2_SCK/

LCD_SPI2_CS--------------------------片选线--------------------------软件模拟（推挽输出）
PB12

LCD_DC------------------------------数据命令--------------------------  推挽输出
PB14/

LCD_RESET------------------------复位线 ----------------------------  推挽输出
PB10

LCD_LEDK--------------------------背光--------------------------------- 推挽输出
PB1
*******/
u8 SPI2_Transfer(u8 tbuf)
{
	u8 rbuf = 0;
	while((SPI_I2S_GetFlagStatus(SPI2,SPI_I2S_FLAG_TXE))!=1);
	SPI2->DR = tbuf;
	
	while((SPI_I2S_GetFlagStatus(SPI2,SPI_I2S_FLAG_RXNE))!=1);
	rbuf = SPI2->DR;
	
	return rbuf;
}

/**************************SPI1*********************************** */
/*******
函数名称：Spi3_Init
函数功能：初始化Spi配置
函数返回值：void
函数参数：void
备注：
	SPI1_SCLK  -- 	PA5/SPI1_SCK		硬件流配置
	SPI1_MOSI  -- 	PA7/SPI1_MOSI
	SPI1_MISO  --	PA6/SPI1_MISO
*******/
void SPI1_Init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1,ENABLE);
	//GPIO配置
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStruct.GPIO_Pin = (GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7);
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	//AF配置
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource5,GPIO_AF_SPI1);
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource6,GPIO_AF_SPI1);
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource7,GPIO_AF_SPI1);
	//SPI配置
	SPI_InitTypeDef SPI_InitStruct = {0};
	SPI_InitStruct.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_8;
	SPI_InitStruct.SPI_CPHA = SPI_CPHA_2Edge;
	SPI_InitStruct.SPI_CPOL = SPI_CPOL_High;
	SPI_InitStruct.SPI_DataSize = SPI_DataSize_8b;
	SPI_InitStruct.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
	SPI_InitStruct.SPI_FirstBit = SPI_FirstBit_MSB;
	SPI_InitStruct.SPI_Mode = SPI_Mode_Master;
	SPI_InitStruct.SPI_NSS = SPI_NSS_Soft;
	SPI_Init(SPI1,&SPI_InitStruct);
	SPI_Cmd(SPI1,ENABLE);
	
	SPI1_SCK_H;//空闲状态是高电平
}

/*******
函数名称：SPI1_Transfer
函数功能：SPI 模式3 传输数据
函数返回值：u8 / u16
函数参数：u8 / u16 
备注：
	SPI1_SCLK  -- 	PA10/SPI1_SCK		硬件流配置
	SPI1_MOSI  -- 	PA12/SPI1_MOSI
	SPI1_MISO  --	PA11/SPI1_MISO
*******/
u8 SPI1_Transfer(u8 tbuf)
{
	u8 rbuf = 0;
	while((SPI_I2S_GetFlagStatus(SPI1,SPI_I2S_FLAG_TXE))!=1);
	SPI1->DR = tbuf;
	
	while((SPI_I2S_GetFlagStatus(SPI1,SPI_I2S_FLAG_RXNE))!=1);
	rbuf = SPI1->DR;
	
	return rbuf;
}
