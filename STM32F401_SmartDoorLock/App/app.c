#include "app.h"

TaskHandle_t Task1_Handle;
TaskHandle_t Task2_Handle;
//创建函数
void Start_TaskFunction(void *arg)
{
	taskENTER_CRITICAL();
	xTaskCreate(Task1,"Task1",127,NULL,0,&Task1_Handle);
	xTaskCreate(Task2,"Task2",127,NULL,0,&Task2_Handle);
	taskEXIT_CRITICAL();
	vTaskDelete(NULL);
}

void Task1(void *arg)
{
	printf("Task1\r\n");
	while(1)
	{
		taskENTER_CRITICAL();
		if(usart1_info.flag == 1)
		{
			usart1_info.flag = 0;
			printf("接收到数据：%s\r\n",usart1_info.data);
			if(strcmp(usart1_info.data,"智能开锁") == 0)
			{
				Smart_Unlock();
				delay_ms(500);
				NV400_SendCMD(0x12);
				printf("已开锁\r\n");
			}
			else if(strcmp(usart1_info.data,"关门") == 0)
			{
				NV400_SendCMD(0x13);
				printf("已关门\r\n");
				delay_ms(1500);
			}
		}
		taskEXIT_CRITICAL();
		u8 key = 0;
		key = Key_S_Or_L();
		if(key == 1)
		{
			static u8 CMD = 0x00;
			NV400_SendCMD(CMD);
			printf("开始播放：0X%x\r\n",CMD);
			CMD++;
			if(CMD>0x2d)
				CMD=0x00;
		}	
	}
}

void Task2(void *arg)
{
	while(1)
	{
		u8 key2 = 0;
		key2 = Key_S_Or_L();
		if(key2 == 2)
		{
			NV400_SendCMD(0x13);
			L9110_PWM_Lock();
			printf("已关锁\r\n");
			delay_ms(1500);
		}
	}
}

/*******初始化函数*******/
void App_Init(void)
{
	NVIC_SetPriorityGrouping(7 - 2);
	delay_init(84);
	Led_Init();
	Key_Init();
	USART1_Init(115200);
	L9110_PWM_Init();
	NV400_Init();
	printf("Start\r\n");
}
