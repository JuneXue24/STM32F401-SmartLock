#include "usart1.h"
#include "usart2.h"
#include "main.h"
/*******
函数名称：USART2_Init
函数功能：初始化USART2配置
函数返回值：void
函数参数：u32 brr
备注：
	PA2  -- USART2_TX  // 发送
	PA3  -- USART2_RX  // 接收
*******/
void USART2_Init(u32 brr)
{
	/*
//USART2及其TX，RX接口通电
	RCC->AHB1ENR |= 1<<0;
	RCC->APB1ENR |= 1<<17;

//配置GPIO口
//配置模式：复用模式10
	GPIOA->MODER &= ~(3<<4 | 3<<6);
	GPIOA->MODER |= (2<<4 | 2<<6);
	//配置输出模式：推挽输出
	GPIOA->OTYPER &= ~(1<<2 | 1<<3);
	//配置上下拉，TX口无上下拉，RX口配置下拉
	GPIOA->PUPDR &= ~(3<<4 | 3<<6);
	GPIOA->PUPDR |= (0<<4 | 2<<6);
	//配置速度：低速
	GPIOA->OSPEEDR &= ~(3<<4 | 3<<6);
	//配置AFR
	GPIOA->AFR[0] &= ~(0x0f<<8 | 0x0f<<12);
	GPIOA->AFR[0] |= (0x07<<8 | 0x07<<12);
	
	//配置USART2
	//配置CR1：使能2,3,13；奇偶校验：9,10；数据位：12；过采样：15；中断使能：4(IDLEIE),5(RXNEIE)
	USART2->CR1 &= ~(1<<10);
	USART2->CR1 &= ~(1<<12);
	USART2->CR1 &= ~(1<<15);
	//配置中断：4为IDLEIE，空闲中断；5为RXNEIE，接收中断
	USART2->CR1 |= (1<<4 | 1<<5);	
	//配置CR2：只需要配置停止位.STOP:12,13位
	USART2->CR2 &= ~(3<<12);
	//配置BRR
	USART2->BRR = 42000000/brr;
	
	//配置中断
	NVIC_SetPriority(USART2_IRQn, NVIC_EncodePriority (7-2,2,1));
	NVIC_EnableIRQ(USART2_IRQn);
	//最后使能接收，发送，串口
	USART2->CR1 |= (1<<2 | 1<<3  | 1<<13);
*/
	
	//总线使能，AHB1是PA2（发送端口）和PA3（接收口）和APB1（USART2位于17位）
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2,ENABLE);
	
	//配置GPIOA
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	//配置引脚
	GPIO_InitStruct.GPIO_Pin = (GPIO_Pin_2);
	//模式配置为复用模式
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
	//输入模式：配置为推挽
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
	//配置上下拉：PA2为发送口，无上下拉；PA3为接收口，使用下拉，因为低电平有效
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
	//配置输出速度
	GPIO_InitStruct.GPIO_Speed = GPIO_Low_Speed;
	//GPIO初始化
	GPIO_Init(GPIOA, &GPIO_InitStruct);
	
	//PA3要保证是下拉
	//配置引脚
	GPIO_InitStruct.GPIO_Pin = (GPIO_Pin_3);
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
	//GPIO初始化
	GPIO_Init(GPIOA, &GPIO_InitStruct);
	
	//配置AFR
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_USART2);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_USART2);
	
	//配置串口
	USART_InitTypeDef USART_InitStruct = {0};
	//配置波特率
	USART_InitStruct.USART_BaudRate = brr;
	//配置串口的硬件流输出，属于CR3的内容
	USART_InitStruct.USART_HardwareFlowControl =USART_HardwareFlowControl_None;
	//使能RX和TX
	USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	//配置奇偶校验位
	USART_InitStruct.USART_Parity = USART_Parity_No;
	//配置停止位
	USART_InitStruct.USART_StopBits = USART_StopBits_1;
	//配置数据字长
	USART_InitStruct.USART_WordLength = USART_WordLength_8b;
	USART_Init(USART2,&USART_InitStruct);
	
	//使能中断
	USART2->CR1 &= ~(1<<4 | 1<<5);
	USART2->CR1 |= (1<<4 | 1<<5);
	
	NVIC_SetPriority(USART2_IRQn,NVIC_EncodePriority(7-2,0,1));
	NVIC_EnableIRQ(USART2_IRQn);
	//使能串口
	USART_Cmd(USART2, ENABLE);
}

	

/*******
函数名称：USART2_SendByte
函数功能：发送一个字节数据
函数返回值：void
函数参数：u8 byte
备注：
	PA2  -- USART2_TX  // 发送
	PA3  -- USART2_RX  // 接收
	u8 byte 发送的单字节数据
*******/
void USART2_SendByte(u8 byte)
{
	//TDR为空
	while((USART2->SR & (1<<7))==0)
	{
	}
	USART2->DR = byte;
}


/*******
函数名称：USART2_RecvByte
函数功能：发送一个字节数据
函数返回值：u8
函数参数：void
备注：
	PA2  -- USART2_TX  // 发送
	PA3  -- USART2_RX  // 接收
	u8 byte 接受的单字节数据
备注：
	PA9 -- USART_TX
	PA10 -- USART_RX
*******/
u8 USART2_RecvByte(void)
{
	while((USART2->SR & (1<<5))==0)
	{}
	return USART2->DR;
}


/*******
函数名称：USART2_SendString
函数功能：发送一个字符串
函数返回值：void
函数参数：char *str
备注：
	PA2  -- USART2_TX  // 发送
	PA3  -- USART2_RX  // 接收
*******/
void USART2_SendString(char *str)
{
	while((*str != '\0'))//||(*str != '\n')||(*str != '\r'))
		{
			USART2_SendByte(*str);
			str++;
		}
}

/*******
函数名称：USART2_RecvString
函数功能：接收一个字符串
函数返回值：char *str
函数参数：void
备注：
	PA2  -- USART2_TX  // 发送
	PA3  -- USART2_RX  // 接收
*******/
void USART2_RecvString(char *str)
{
	u8 data = 0;
	while(1)
	{
		data = USART2_RecvByte();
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
函数名称：USART2_IRQHandler
函数功能：USART2的中断函数
函数返回值：void
函数参数：void
备注：
	1.固定函数名
	2.无参无返
	3.无需声明
	4.无需显式声明
*******/
USART_INFO usart2_info = {0};
void USART2_IRQHandler()
{
	//如果RDR收到数据，那么进入
	if((USART2->SR & (1<<5)))
	{
		//将标志位置为0
		usart2_info.data[usart2_info.num++] = USART2->DR;
	}
	//如果IDLE空闲，为1；则没有发送也没有接收
	if((USART2->SR & (1<<4)))
	{
		//将IDLE置为0：读SR，然后读DR
		USART2->SR;
		USART2->DR;
		usart2_info.data[usart2_info.num] = '\0';
		usart2_info.num = 0;
		usart2_info.flag = 1;
	}
}
