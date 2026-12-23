#include "delay.h"
#include "main.h"
void Delay_Nop_us()
{
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
}

void Delay_Nop_ms(u32 ms)
{
	while(ms--)
	{	
		int i = 1000;
		while(i--)
		{
			Delay_Nop_us();//1 us
		}
	}
}

//如果使用OS,则包括下面的头文件即可
#if SYSTEM_SUPPORT_OS
#include "FreeRTOS.h"					//FreeRTOS使用		  
#include "task.h"

static u8  fac_us=0;							//us延时倍乘数			   
static u16 fac_ms=0;							//ms延时倍乘数,在os下,代表每个节拍的ms数
 
 
extern void xPortSysTickHandler(void);

//systick中断服务函数,使用OS时用到
//调度器启动前 SysTick 不操作内核数据(否则 pxCurrentTCB 为 NULL 会 HardFault),
//调度器启动后才执行真正的节拍处理
void SysTick_Handler(void)
{
	if(xTaskGetSchedulerState()!=taskSCHEDULER_NOT_STARTED)//系统已经运行
	{
		xPortSysTickHandler();
	}
}

//初始化延迟函数
//SYSTICK的时钟固定为AHB时钟，基础例程里面SYSTICK时钟频率为AHB/8
//这里为了兼容FreeRTOS，所以将SYSTICK的时钟频率改为AHB的频率！
//SYSCLK:系统时钟频率
void delay_init(u8 SYSCLK)
{
	u32 reload;
 	SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK); //处理器时钟168MHz   外部参考时钟 /8
	fac_us=SYSCLK;							//不论是否使用OS,fac_us都需要使用
	reload=SYSCLK;							//每秒钟的计数次数 单位为M	   
	reload*=1000000/configTICK_RATE_HZ;		//根据configTICK_RATE_HZ设定溢出时间  168000
	//reload为24位寄存器,最大值:16777216,在168M下,约合0.0998s左右	
	fac_ms=1000/configTICK_RATE_HZ;			//代表OS可以延时的最少单位	   
	SysTick->CTRL|=SysTick_CTRL_TICKINT_Msk;//开启SYSTICK中断
	SysTick->LOAD=reload; 					//每1/configTICK_RATE_HZ断一次	
	SysTick->CTRL|=SysTick_CTRL_ENABLE_Msk; //开启SYSTICK     
}								    
 
//延时nus
//nus:要延时的us数.	
//nus:0~204522252(最大值即2^32/fac_us@fac_us=168)	    								   
void delay_us(u32 nus)
{		
	u32 ticks;
	u32 told,tnow,tcnt=0;
	u32 reload=SysTick->LOAD;				//LOAD的值	    	 
	ticks=nus*fac_us; 						//需要的节拍数 
	told=SysTick->VAL;        				//刚进入时的计数器值168000 ~ 0
	while(1)
	{
		tnow=SysTick->VAL;
		if(tnow!=told)
		{	    
			if(tnow<told)tcnt+=told-tnow;	//这里注意一下SYSTICK是一个递减的计数器就可以了.
			else tcnt+=reload-tnow+told;	    
			told=tnow;
			if(tcnt>=ticks)break;			//时间超过/等于要延迟的时间,则退出.
		} 
	}										    
}  
//延时nms
//nms:要延时的ms数
//nms:0~65535
void delay_ms(u32 nms)
{	
	if(xTaskGetSchedulerState()!=taskSCHEDULER_NOT_STARTED)//系统已经运行
	{		
		if(nms>=fac_ms)						//延时的时间大于OS的最少时间周期 
		{ 
   			vTaskDelay(nms/fac_ms);	 		//FreeRTOS延时
		}
		nms%=fac_ms;						//OS已经无法提供这么小的延时了,采用普通方式延时    
	}
	delay_us((u32)(nms*1000));				//普通方式延时
}
 
 
//延时nms,不会引起任务调度
//nms:要延时的ms数
void delay_xms(u32 nms)
{
	u32 i;
	for(i=0;i<nms;i++) delay_us(1000);
}
#else
/*****************
函数名称：SysTick_Delay_us
函数功能：配置系统时钟 us计时		-- 外部	800000	内部 100000
函数返回值：void
函数参数：u32 us
*****************/
void SysTick_delay_us(u32 us)
{
//	选择时钟源    		外部参数/系统内部
	SysTick->CTRL &= ~(1<<2);
//	写入重装置值寄存器  需要计算的us时间总数 外部 21*us-1 内部168*us-1 
	SysTick->LOAD = (21*us-1);
//	清除当前值寄存器	
	SysTick->VAL = 0;
//	使能当前值寄存器
	SysTick->CTRL |= (1<<0);
//	等待当前值寄存器由于1->0 	通过控制和状态寄存器的低16bit
	while((SysTick->CTRL & (1<<16)) == 0);
//	关闭当前值寄存器
	SysTick->CTRL &= ~(1<<0);
}
/*****************
函数名称：SysTick_Delay_ms
函数功能：配置系统时钟 ms计时		-- 外部	800	内部 100
函数返回值：void
函数参数：u16 ms
*****************/
void SysTick_delay_ms(u16 ms)
{
//	选择时钟源    		外部参数/系统内部
	SysTick->CTRL &= ~(1<<2);
//	写入重装置值寄存器  需要计算的us时间总数 外部 21*us-1 内部168*us-1 
	SysTick->LOAD = (21000*ms-1);
//	清除当前值寄存器	
	SysTick->VAL = 0;
//	使能当前值寄存器
	SysTick->CTRL |= (1<<0);
//	等待当前值寄存器由于1->0 	通过控制和状态寄存器的低16bit
	while((SysTick->CTRL & (1<<16)) == 0);
//	关闭当前值寄存器
	SysTick->CTRL &= ~(1<<0);
}
	
/*****************
函数名称：delay_us
函数功能：计时任意us
函数返回值：void
函数参数：u32 us
*****************/
void delay_us(u32 us)
{
	//任意长度的us  -- xus
	while(us--)
		//循环 xus--
		///延时1us
		SysTick_delay_us(1);
}		
/*****************
函数名称：delay_ms
函数功能：计时任意ms
函数返回值：void
函数参数：u32 ms
*****************/
void delay_ms(u32 ms)
{
	while(ms--)
		SysTick_delay_ms(1);
}	

/*****************
函数名称：SysTick_Inter_Delay_ms
函数功能：配置系统时钟 ms计时并且配置中断		-- 外部	800	内部 100
函数返回值：void
函数参数：u16 ms
*****************/
void SysTick_Inter_delay_ms(u16 ms)
{
//	选择时钟源    		外部参数/系统内部
	SysTick->CTRL &= ~(1<<2);
//	写入重装置值寄存器  需要计算的us时间总数 外部 21*us-1 内部168*us-1 
	SysTick->LOAD = (21000*ms-1);
//	清除当前值寄存器	,因为在中断服务函数中已经将第16位清零了，所以不需要再将VAL清零
//	SysTick->VAL = 0;
	
	//开启中断
	SysTick->CTRL |= (1<<1);
	
////	使能当前值寄存器
	SysTick->CTRL |= (1<<0);
//	等待当前值寄存器由于1->0 	通过控制和状态寄存器的低16bit
//	while((SysTick->CTRL & (1<<16)) == 0);
////	关闭当前值寄存器
//	SysTick->CTRL &= ~(1<<0);
	//配置中断
	NVIC_SetPriority(SysTick_IRQn ,NVIC_EncodePriority(7-2,2,3));
}

/*****************
函数名称：SysTick_Handler
函数功能：SysTick系统时钟的中断服务函数
函数返回值：void
函数参数：void
备注：每301ms 切换LED1 状态
			每520ms 切换LED2 状态
			每655ms 切换LED3 状态
			每900ms 切换LED4 状态
*****************/
//SYSTICK_INFO SysTick_info;
//void SysTick_Handler(void)
//{
//	if(SysTick->CTRL & (1<<16))
//	{
//		SysTick_info.count[0]++;
//		SysTick_info.count[1]++;
//		SysTick_info.count[2]++;
//		SysTick_info.count[3]++;
//		
//		if(SysTick_info.count[0]==301)
//		{
//			LED1_TOGGLE;
//			SysTick_info.count[0] = 0;
//		}
//		if(SysTick_info.count[1]==520)
//		{
//			LED2_TOGGLE;
//			SysTick_info.count[1] = 0;
//		}
//		if(SysTick_info.count[2]==655)
//		{
//			LED3_TOGGLE;
//			SysTick_info.count[2] = 0;
//		}
//		if(SysTick_info.count[3]==900)
//		{
//			LED4_TOGGLE;
//			SysTick_info.count[3] = 0;
//		}
//	}
//}
#endif