#include "main.h"

TaskHandle_t Start_TaskHandle;
int main(void)
{
	App_Init();
	xTaskCreate(Start_TaskFunction,"Start_Task",127,NULL,2,&Start_TaskHandle);
	vTaskStartScheduler();
	return 0;
}