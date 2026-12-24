#include "usart6.h"

/*****************
函数名称：USART6_Init
函数功能：USART6初始化
函数返回值：void
函数参数：void
备注：
    引脚：
	MG200_TX  --  USART6_RX  -- PC7	-- AF8  通信/驱动 数据线
	MG200_RX  --  USART6_TX	 -- PC6 -- AF8	通信/驱动 数据线
	ZY002_DETECT -- PC0 输入	指纹检测IO口 	 高电平有指纹 低电平无指纹
	ZY002_PWR -- PC1 推挽输出	指纹模块电源开关 高电平工作   低电平不工作
*******************/
void USART6_Init(void)
{
    //使能GPIOC
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART6,ENABLE);
    //配置PC6,7GPIO：复用推挽，配置为AF8
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6|GPIO_Pin_7;
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource6, GPIO_AF_USART6);
		GPIO_PinAFConfig(GPIOC, GPIO_PinSource7, GPIO_AF_USART6);
    GPIO_Init(GPIOC,&GPIO_InitStruct);

	//配置中断
	USART_InitTypeDef USART_InitStruct = {0};
	USART_InitStruct.USART_BaudRate = 115200;
	USART_InitStruct.USART_WordLength = USART_WordLength_8b;
	USART_InitStruct.USART_StopBits = USART_StopBits_1;
	USART_InitStruct.USART_Parity = USART_Parity_No;
	USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_Init(USART6,&USART_InitStruct);

	NVIC_SetPriority(USART6_IRQn,NVIC_EncodePriority(7-5,0,3));
	NVIC_EnableIRQ(USART6_IRQn);

	// 使能接收非空中断
	USART_ITConfig(USART6, USART_IT_RXNE, ENABLE);

	// 使能空闲中断
	USART_ITConfig(USART6, USART_IT_IDLE, ENABLE);
    //使能USART6
	USART_Cmd(USART6, ENABLE);
}

/*******
函数名称：USART6_SendByte
函数功能：发送一个字节数据
函数返回值：void
函数参数：u8 byte
备注：
	PA9 -- USART_TX
	PA10 -- USART_RX
	u8 byte 发送的单字节数据
*******/
void USART6_SendByte(u8 byte)
{
	//TDR为空
	while((USART6->SR & (1<<7))==0)
	{
	}
	USART6->DR = byte;
}


/*******
函数名称：USART6_RecvByte
函数功能：发送一个字节数据
函数返回值：u8
函数参数：void
备注：
	PA9 -- USART_TX
	PA10 -- USART_RX
	u8 byte 接受的单字节数据
备注：
	PA9 -- USART_TX
	PA10 -- USART_RX
*******/
u8 USART6_RecvByte(void)
{
	while((USART6->SR & (1<<5))==0)
	{}
	return USART6->DR;
}


/*******
函数名称：USART6_SendString
函数功能：发送一个字符串
函数返回值：void
函数参数：char *str
备注：
	PA9 -- USART_TX
	PA10 -- USART_RX
备注：
	PA9 -- USART_TX
	PA10 -- USART_RX
*******/
void USART6_SendString(char *str)
{
		while((*str != '\0'))//||(*str != '\n')||(*str != '\r'))
		{
			USART6_SendByte(*str);
			str++;
		}
}

/*******
函数名称：USART6_RecvString
函数功能：接收一个字符串
函数返回值：char *str
函数参数：void
*******/
void USART6_RecvString(char *str)
{
	u8 data = 0;
	while(1)
	{
		data = USART6_RecvByte();
		if(data == '\0' || data == '\n')
			continue;
		if(data == '\r')
			break;
		*str = data;
		str++;
	}
	*str = '\0';
}

		
/*******
函数名称：USART6_IRQHandler
函数功能：USART6的中断函数
函数返回值：void
函数参数：void
备注：
	1.固定函数名
	2.无参无返
	3.无需声明
	4.无需显式声明
*******/
USART_INFO usart6_info = {0};
void USART6_IRQHandler()
{
	//如果RDR收到数据，那么进入
	if((USART6->SR & (1<<5)))
	{
		usart6_info.data[usart6_info.num++] = USART6->DR;
	}
	//如果IDLE空闲，为1；则没有发送也没有接收
	if((USART6->SR & (1<<4)))
	{
		//将IDLE置为0：读SR，然后读DR
		USART6->SR;
		USART6->DR;
		usart6_info.data[usart6_info.num] = '\0';
		usart6_info.num = 0;
		usart6_info.flag = 1;
	}
}
