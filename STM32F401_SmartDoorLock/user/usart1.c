#include "usart1.h"

/*******
函数名称：USART1_Init
函数功能：初始化USART1配置
函数返回值：void
函数参数：u32 brr
备注：
	PA9 -- USART_TX
	PA10 -- USART_RX
*******/
void USART1_Init(u32 brr)
{
	//RX,TX的初始化
	//总线时钟通电
	RCC->AHB1ENR |= 1<<0;
	RCC->APB2ENR |= 1<<4;
	//设置模式，复用模式10
	GPIOA->MODER &= ~(3<<18 | 3<<20);
	GPIOA->MODER |= (2<<18 | 2<<20);
	//设置输出类型，复用推挽输出
	GPIOA->OTYPER &= ~(1<<9 | 1<<10);
	//设置上下拉，无上下拉
	GPIOA->PUPDR &= ~(3<<18 | 3<<20);
	//设置速度，低速
	GPIOA->OSPEEDR &= ~(3<<18 | 3<<20);
	//设置AFR
	GPIOA->AFR[1] &= ~(0x0f<<4 | 0x0f<<8);
	GPIOA->AFR[1] |= (0x07<<4 | 0x07<<8);
	
	
	//配置中断
	//中断使能
	USART1->CR1 |= (1<<4 | 1<<5);
	
	//CR1：2,3,13使能；10奇偶校验；12为8位数据位；15为开启16倍过采样
	//开启16倍过采样,第15位，OVER8
	USART1->CR1 &= ~(1<<15);
	//禁用奇偶校验
	USART1->CR1 &= ~(1<<10);
	//设置数据帧格式，8n1
	USART1->CR1 &= ~(1<<12);
	
	//CR2：STOP位于12,13位
	USART1->CR2 &= ~(3<<12);
	
	//BRR
	USART1->BRR = 84000000/brr;
	
	//配置中断
	NVIC_SetPriority(USART1_IRQn,NVIC_EncodePriority(7-5,0,0));
	NVIC_EnableIRQ(USART1_IRQn);
	
	//使能USART1，TE，RE
	USART1->CR1 |= (1<<2 | 1<<3 | 1<<13);
}

	

/*******
函数名称：USART1_SendByte
函数功能：发送一个字节数据
函数返回值：void
函数参数：u8 byte
备注：
	PA9 -- USART_TX
	PA10 -- USART_RX
	u8 byte 发送的单字节数据
*******/
void USART1_SendByte(u8 byte)
{
	//TDR为空
	while((USART1->SR & (1<<7))==0)
	{
	}
	USART1->DR = byte;
}


/*******
函数名称：USART1_RecvByte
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
u8 USART1_RecvByte(void)
{
	while((USART1->SR & (1<<5))==0)
	{}
	return USART1->DR;
}


/*******
函数名称：USART1_SendString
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
void USART1_SendString(char *str)
{
		while((*str != '\0'))//||(*str != '\n')||(*str != '\r'))
		{
			USART1_SendByte(*str);
			str++;
		}
}

/*******
函数名称：USART1_RecvString
函数功能：接收一个字符串
函数返回值：char *str
函数参数：void
备注：
	PA9 -- USART_TX
	PA10 -- USART_RX
备注：
	PA9 -- USART_TX
	PA10 -- USART_RX
*******/
void USART1_RecvString(char *str)
{
	u8 data = 0;
	while(1)
	{
		data = USART1_RecvByte();
		if(data == '\0' || data == '\n')
			continue;
		if(data == '\r')
			break;
		*str = data;
		str++;
	}
	*str = '\0';
}

/****************************************************
函数功能：printf重定向
参    数：None
返 回 值：None
备    注：
*****************************************************/
#if 1
    #pragma import(__use_no_semihosting)             
    //标准库需要的支持函数                 
    struct __FILE 
    { 
        int handle; 
    }; 

    FILE __stdout;       
    //定义_sys_exit()以避免使用半主机模式
    void _sys_exit(int x) 
    { 
        x = x; 
    } 
    void _ttywrch(int ch)
    {
        ch = ch;
    }
    //重定义fputc函数 
    int fputc(int ch, FILE *f)
    {     
				if(USART_PRINFT==1)
					USART1_SendByte(ch);
				if(USART_PRINFT==2)
					USART2_SendByte(ch);
        return ch;
    }
    
/**********************printf support end**********************/      
    
#endif
		
/*******
函数名称：USART1_IRQHandler
函数功能：USART1的中断函数
函数返回值：void
函数参数：void
备注：
	1.固定函数名
	2.无参无返
	3.无需声明
	4.无需显式声明
*******/
USART_INFO usart1_info = {0};
void USART1_IRQHandler()
{
	static u32 addr = 0x020000;
	static u32 cut = 0;
	u8 data = 0;
	//如果RDR收到数据，那么进入
	if((USART1->SR & (1<<5)))
	{
		LED_BON;
		data = USART1->DR;
		usart1_info.data[usart1_info.num++] = data;
		if(zk_flag == 1)
		{
			W25Q64_PageProgram(addr,1,&data);
			addr++;
			cut++;
			if(cut>=0x141F58)
			{
				LED_BOFF;
				zk_flag = 0;
			}
		}
	}
	//如果IDLE空闲，为1；则没有发送也没有接收
	if((USART1->SR & (1<<4)))
	{
		//将IDLE置为0：读SR，然后读DR
		USART1->SR;
		USART1->DR;
		usart1_info.data[usart1_info.num] = '\0';
		usart1_info.num = 0;
		usart1_info.flag = 1;
	}
}
