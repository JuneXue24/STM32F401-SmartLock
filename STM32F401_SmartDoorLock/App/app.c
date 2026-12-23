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
		if(usart1_info.flag == 1)
		{
			usart1_info.flag = 0;
			printf("接收到数据：%s\r\n",usart1_info.data);
			if(strcmp(usart1_info.data,"智能开锁") == 0)
			{
				Smart_Unlock();
				printf("已开锁\r\n");
				delay_ms(1000);
			}
			else if(strcmp(usart1_info.data,"close") == 0)
			{
				L9110_PWM_Lock();
				printf("已关锁\r\n");
				delay_ms(1500);
			}
		}
		u8 key = 0;
		key = Key_S_Or_L();
		if(key == 1)
		{
			L9110_PWM_Unlock();
			printf("已开锁\r\n");
			delay_ms(1000);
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
	Led_Init();
	Key_Init();
	delay_init(84);
	USART1_Init(115200);
	L9110_PWM_Init();
	printf("Start\r\n");
}
