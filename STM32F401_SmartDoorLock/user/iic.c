#include "iic.h"

/*******
函数名称：IIC3_Init
函数功能：软件IIC3的引脚初始化
函数返回值：void
函数参数：void
备注：
	IIC33:
	PA8 -- SCL 
	PC9 -- SDA
*******/
void IIC3_Init(void)
{
	//使能时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE);
	//GPIOA的配置
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8;//引脚
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;//输出模式
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;//推挽输出
	GPIO_InitStruct.GPIO_Speed = GPIO_Medium_Speed;//中速
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	//GPIOC的配置
	GPIO_InitStruct.GPIO_OType = GPIO_OType_OD;//开漏输出
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;//引脚
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(GPIOC,&GPIO_InitStruct);

	//空闲状态：
	IIC3_SDA_H;
	IIC3_SCL_H;
}



/*******
函数名称：IIC3_Start
函数功能：IIC3的起始信号
函数返回值：void
函数参数：void
备注：
			PB6--SCL 
			PB7--SDA
*******/
void IIC3_Start(void)
{
	IIC3_SCL_L;
	delay_us(1);
	
	IIC3_SDA_H;
	//开始信号：
	IIC3_SCL_H;
	delay_us(5);
	
	IIC3_SDA_L;
	delay_us(5);
	
	//防止二次触发；承接数据
	IIC3_SCL_L;
	//释放SDA
	//IIC3_SDA_H;
}

/*******
函数名称：IIC3_Stop
函数功能：IIC3的结束信号
函数返回值：void
函数参数：void
备注：
			PB6--SCL 
			PB7--SDA
*******/
void IIC3_Stop(void)
{
	IIC3_SCL_L;
	delay_us(1);
	IIC3_SDA_L;
	
	//停止信号：
	IIC3_SCL_H;
	delay_us(5);
	IIC3_SDA_H;
	delay_us(5);
}

/*******
函数名称：IIC3_SendAck
函数功能：IIC3发送应答
函数返回值：void
函数参数：u8 ack
备注：
			ack == ACK == 0时表示应答
*******/
void IIC3_SendAck(u8 ack)
{
	//为发送应答做准备
	IIC3_SCL_L;
	delay_us(2);
	//判断ACK
	if(ack == IIC3_ACK)
		IIC3_SDA_L;
	else
		IIC3_SDA_H;
	
	delay_us(3);
	
	//从机读取应答信号
	IIC3_SCL_H;
	delay_us(5);
	
	//承接，起到安全作用
	IIC3_SCL_L;
}

/*******
函数名称：IIC3_RecvAck
函数功能：IIC3发送应答
函数返回值：u8
函数参数：void
备注：
			ack == ACK == 0时表示应答
*******/
u8 IIC3_RecvAck(void)
{
	u8 ack = 0xff;
	//拉低时钟线为从机发送应答做准备
	IIC3_SCL_L;
	//释放数据线
	IIC3_SDA_H;
	delay_us(5);
	
	//拉高时钟线，主机读取应答信号
	IIC3_SCL_H;
	delay_us(2);
	
	if(IIC3_SDA_R)
		ack = IIC3_NACK;
	else
		ack = IIC3_ACK;
	delay_us(3);
	//返回应答
	return ack;
}
/*******
函数名称：IIC3_SendByte
函数功能：IIC3发送一个字节
函数返回值：u8
函数参数：u8
备注：
*******/
u8 IIC3_SendByte(u8 data)
{
	int i = 0;
	for(i = 0;i<8;i++)
	{
		IIC3_SCL_L;
		delay_us(2);
		
		if(data & (0x80>>i))
			IIC3_SDA_H;
		else
			IIC3_SDA_L;
		delay_us(3);
		
		IIC3_SCL_H;
		delay_us(5);
	}
	return IIC3_RecvAck();
}
/*******
函数名称：IIC3_RecvByte
函数功能：IIC3接收一个字节
函数返回值：u8
函数参数：u8
备注：
*******/
u8 IIC3_RecvByte(u8 ack)
{
	u8 data = 0;
	u8 i = 0;
	for(i=0;i<8;i++)
	{
		//从机发送：
		IIC3_SCL_L;
		delay_us(5);
		
		IIC3_SDA_H;
		
		//主机接收
		IIC3_SCL_H;
		delay_us(2);
		
		data <<= 1;
		if(IIC3_SDA_R)
			data |= 1U;
		delay_us(3);
	}
	//发送应答位
	IIC3_SendAck(ack);
	return data;
}

/*********************************IIC1配置************************************ */
/*******
函数名称：IIC1_Init
函数功能：软件IIC的引脚初始化
函数返回值：void
函数参数：void
备注：
	IIC1:
	PB6 -- SCL 
	PB7 -- SDA
*******/
void IIC1_Init(void)
{
	//使能时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE);
	//GPIOA的配置
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6;//引脚
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;//输出模式
	GPIO_InitStruct.GPIO_OType = GPIO_OType_OD;//开漏输出
	GPIO_InitStruct.GPIO_Speed = GPIO_Medium_Speed;//中速
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	//GPIOC的配置
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_7;//引脚
	GPIO_Init(GPIOC,&GPIO_InitStruct);

	//空闲状态：
	IIC1_SDA_H;
	IIC1_SCL_H;
}

/*******
函数名称：IIC1_Start
函数功能：IIC1的起始信号
函数返回值：void
函数参数：void
备注：
			PB6--SCL 
			PB7--SDA
*******/
void IIC1_Start(void)
{
	IIC1_SCL_L;
	delay_us(1);
	
	IIC1_SDA_H;
	//开始信号：
	IIC1_SCL_H;
	delay_us(5);
	
	IIC1_SDA_L;
	delay_us(5);
	
	//防止二次触发；承接数据
	IIC1_SCL_L;
	//释放SDA
	//IIC1_SDA_H;
}

/*******
函数名称：IIC1_Stop
函数功能：IIC1的结束信号
函数返回值：void
函数参数：void
备注：
			PB6--SCL 
			PB7--SDA
*******/
void IIC1_Stop(void)
{
	IIC1_SCL_L;
	delay_us(1);
	IIC1_SDA_L;
	
	//停止信号：
	IIC1_SCL_H;
	delay_us(5);
	IIC1_SDA_H;
	delay_us(5);
}

/*******
函数名称：IIC1_SendAck
函数功能：IIC1发送应答
函数返回值：void
函数参数：u8 ack
备注：
			ack == ACK == 0时表示应答
*******/
void IIC1_SendAck(u8 ack)
{
	//为发送应答做准备
	IIC1_SCL_L;
	delay_us(2);
	//判断ACK
	if(ack == IIC1_ACK)
		IIC1_SDA_L;
	else
		IIC1_SDA_H;
	
	delay_us(3);
	
	//从机读取应答信号
	IIC1_SCL_H;
	delay_us(5);
	
	//承接，起到安全作用
	IIC1_SCL_L;
}

/*******
函数名称：IIC1_RecvAck
函数功能：IIC1发送应答
函数返回值：u8
函数参数：void
备注：
			ack == ACK == 0时表示应答
*******/
u8 IIC1_RecvAck(void)
{
	u8 ack = 0xff;
	//拉低时钟线为从机发送应答做准备
	IIC1_SCL_L;
	//释放数据线
	IIC1_SDA_H;
	delay_us(5);
	
	//拉高时钟线，主机读取应答信号
	IIC1_SCL_H;
	delay_us(2);
	
	if(IIC1_SDA_R)
		ack = IIC1_NACK;
	else
		ack = IIC1_ACK;
	delay_us(3);
	//返回应答
	return ack;
}
/*******
函数名称：IIC1_SendByte
函数功能：IIC1发送一个字节
函数返回值：u8
函数参数：u8
备注：
*******/
u8 IIC1_SendByte(u8 data)
{
	int i = 0;
	for(i = 0;i<8;i++)
	{
		IIC1_SCL_L;
		delay_us(2);
		
		if(data & (0x80>>i))
			IIC1_SDA_H;
		else
			IIC1_SDA_L;
		delay_us(3);
		
		IIC1_SCL_H;
		delay_us(5);
	}
	return IIC1_RecvAck();
}
/*******
函数名称：IIC1_RecvByte
函数功能：IIC1接收一个字节
函数返回值：u8
函数参数：u8
备注：
*******/
u8 IIC1_RecvByte(u8 ack)
{
	u8 data = 0;
	u8 i = 0;
	for(i=0;i<8;i++)
	{
		//从机发送：
		IIC1_SCL_L;
		delay_us(5);
		
		IIC1_SDA_H;
		
		//主机接收
		IIC1_SCL_H;
		delay_us(2);
		
		data <<= 1;
		if(IIC1_SDA_R)
			data |= 1U;
		delay_us(3);
	}
	//发送应答位
	IIC1_SendAck(ack);
	return data;
}