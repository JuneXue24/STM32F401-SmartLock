#include "w25q64.h"

/*******
函数名称：W25Q64_Init
函数功能：初始化W25Q64配置
函数返回值：void
函数参数：void
备注：
	PA4 -- CS 
	推挽输出
*******/
void W25Q64_Init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_4;
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	
	SPI1_Init();
	
	W25Q64_CS_H;//片选拉高
}

/*******
函数名称：W25Q64_WriteEnable
函数功能：W25Q64写使能
函数返回值：void
函数参数：void
备注：
		指令：0x06
*******/
static void W25Q64_WriteEnable(void)
{
	W25Q64_CS_L;
	SPI1_Transfer(0x06);
	W25Q64_CS_H;
}

/*******
函数名称：W25Q64_ReadStatus
函数功能：W25Q64读状态
函数返回值：u8
函数参数：void
备注：
		指令：0x05
*******/
static u8 W25Q64_ReadStatus(void)
{
	u8 status = 0;
	W25Q64_CS_L;
	SPI1_Transfer(0x05);
	status = SPI1_Transfer(0x00);
	W25Q64_CS_H;
	
	return status;
}

/*******
函数名称：W25Q64_WriteStatus
函数功能：W25Q64写状态
函数返回值：u8
函数参数：u8
备注：
		指令：0x01
*******/
void W25Q64_WriteStatus(u8 data)
{
	u8 timeout = 0;
	W25Q64_WriteEnable();
	W25Q64_CS_L;
	SPI1_Transfer(0x01);
	SPI1_Transfer(data);
	W25Q64_CS_H;
	
	//等待写入完成
	while((W25Q64_ReadStatus() & (1<<0)) && (timeout<100))
	{
		delay_ms(1);
		timeout++;
	}
}

/*******
函数名称：W25Q64_ReadData
函数功能：读W25Q64的数据
函数返回值：void
函数参数：u32 addr
					u8 len
					u8* data
备注：
		指令：0x03
*******/
void W25Q64_ReadData(u32 addr,u32 len,u8* data)
{
	W25Q64_CS_L;
	SPI1_Transfer(0x03);//读数据
	
	SPI1_Transfer(addr>>16);
	SPI1_Transfer(addr>>8);
	SPI1_Transfer(addr);
	
	for(int i=0;i<len;i++)
	{
		*data++ = SPI1_Transfer(0x00);
	}
	W25Q64_CS_H;
}

/*******
函数名称：W25Q64_PageProgram
函数功能：写W25Q64一页（小于等于一页）的数据
函数返回值：u8 返回值为写入的字节数
函数参数：u32 addr
					u8 len
					u8* data
备注：
		指令：0x02
*******/
u8 W25Q64_PageProgram(u32 addr,u32 len,u8* data)
{
	u16 remain_bytes = 256 - (addr&0xff);
	if(addr>0x7fffff)
		return W25Q64_ADDR_ERROR;
	//计算剩余空间是否能存储下len长度的字节
	//0x7f块 f扇区 f页 ff字节
	if(len>remain_bytes)
		return W25Q64_OVERLEN_ERROR;
	//查看BUSY位是否为1，如果是就等待
	u8 timeout = 0;
	while(W25Q64_ReadStatus() & (1U<<0));
	//写使能
	W25Q64_WriteEnable();
	//拉低CS
	W25Q64_CS_L;
	//发送指令
	SPI1_Transfer(0x02);
	//发送地址
	SPI1_Transfer(addr>>16);
	SPI1_Transfer(addr>>8);
	SPI1_Transfer(addr);
	//发送字节
	while(len--)
	{
		SPI1_Transfer(*data++);
	}
	//拉高CS结束发送
	W25Q64_CS_H;
	while(W25Q64_ReadStatus() & (1<<0));
	
	//等待写入完成
	// while((W25Q64_ReadStatus() & (1<<0)) && (timeout<100))
	// {
	// 	delay_ms(1);
	// 	timeout++;
	// }
	return W25Q64_SUCC;
}

/*******
函数名称：W25Q64_SectorErase
函数功能：W25Q64扇区擦除
函数返回值：void
函数参数：void
备注：
		指令：0x20
*******/
void W25Q64_SectorErase(u32 addr)
{
	//等待芯片空闲
   while(W25Q64_ReadStatus() & (1U<<0));
	//写使能
	W25Q64_WriteEnable();
	//拉低CS线
	W25Q64_CS_L;
	//发送扇区擦除命令
	SPI1_Transfer(0x20);
	//发送地址
	SPI1_Transfer(addr>>16);
	SPI1_Transfer(addr>>8);
	SPI1_Transfer(addr);
	//拉高CS线
	W25Q64_CS_H;
	//等待擦除完成
   while(W25Q64_ReadStatus() & (1U<<0));
}

/*******
函数名称：W25Q64_BlockErase
函数功能：W25Q64块擦除
函数返回值：void
函数参数：void
备注：
		指令：0xD8
*******/
void W25Q64_BlockErase(u32 addr)
{
	u32 timeout = 0;
	//等待芯片空闲
   while(W25Q64_ReadStatus() & (1U<<0));
	//写使能
	W25Q64_WriteEnable();
	//拉低CS线
	W25Q64_CS_L;
	//发送扇区擦除命令
	SPI1_Transfer(0xD8);
	//发送地址
	SPI1_Transfer(addr>>16);
	SPI1_Transfer(addr>>8);
	SPI1_Transfer(addr);
	//拉高CS线
	W25Q64_CS_H;
	//等待擦除完成
   while((W25Q64_ReadStatus() & (1U<<0)) && timeout<300000)
	 {
		 delay_ms(1);
		 timeout++;
	 }
	 printf("块擦除用时%dms\r\n",timeout);
}

/*******
函数名称：W25Q64_ChipErase
函数功能：W25Q64扇区擦除
函数返回值：void
函数参数：void
备注：
		指令：0xC7
*******/
void W25Q64_ChipErase(void)
{
	double timeout = 0;
	//等待芯片空闲
   while(W25Q64_ReadStatus() & (1U<<0));
	//写使能
	W25Q64_WriteEnable();
	//拉低CS线
	W25Q64_CS_L;
	//发送扇区擦除命令
	SPI1_Transfer(0xC7);
	//拉高CS线
	W25Q64_CS_H;
	//等待擦除完成
   while((W25Q64_ReadStatus() & (1U<<0)) && timeout<65534)
	 {
		 delay_ms(1);
		 timeout++;
	 }
	 printf("芯片擦除用时%.2lfs\r\n",timeout/1000.0);
}

/*******
函数名称：W25Q64_WriteBytes
函数功能：W25Q64写任意字节任意地址
函数返回值：u8	写了几个字节
函数参数：u32 addr
					u32 len
					u32 *data
备注：
		指令：0x01
*******/
u8 W25Q64_WriteBytes(u32 addr,u32 len,u8 *data)
{
	//要写入的长度大于剩余长度
	if(len>(0x800000 - addr))
		return W25Q64_OVERLEN_ERROR;
	//地址错误
	if(addr>0x7fffff)
		return W25Q64_ADDR_ERROR;
	//数据错误
	if(data == NULL)
		return W25Q64_DATA_ERROR;
	
	//当前页剩余长度：
	u16 cur_page_len = 256 - (addr & 0xff);
	//需要跨页写的总长度：
	u32 pages_len = len - cur_page_len;
	//需要跨页的数量：
	u32 pages = pages_len/256;
	//最后一页的长度：
	u32 last_len = pages_len%256;
	
	//开始写第一页
	if(len<=cur_page_len)
		W25Q64_PageProgram(addr,cur_page_len,data);
	else
	{
		W25Q64_PageProgram(addr,cur_page_len,data);
		addr += cur_page_len;
		data += cur_page_len;
	
		//开始写跨页写的内容
		while(pages--)
		{
			W25Q64_PageProgram(addr,256,data);
			addr += 256;
			data += 256;
		}
	
	//开始写最后一页
	if(last_len>0)
		W25Q64_PageProgram(addr,last_len,data);
	}
	return W25Q64_SUCC;
}

/*******
函数名称：W25Q64_BlockErase
函数功能：W25Q64多块擦除
函数返回值：void
函数参数：void
备注：
		指令：0xD8
*******/
void W25Q64_BlocksErase(u32 addr,u8 len)
{
	while(len--)
	{
		W25Q64_BlockErase(addr);
		addr += 16*16*256;
	}
}

u8 zk_flag = 0;
/*******
函数名称：W25Q64_Zk_Erase
函数功能：W25Q64多块擦除,为字库更新提供空间
函数返回值：void
函数参数：void
备注：
		指令：0xD8
*******/
void W25Q64_Zk_Erase(u32 addr)
{
	printf("正在擦除字库内容\r\n");
	W25Q64_BlocksErase(addr,25);
	printf("擦除完成，准备更新字库\r\n");
	zk_flag = 1;
}