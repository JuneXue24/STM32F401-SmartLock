#include "main.h"

TaskHandle_t Start_TaskHandle;
int main(void)
{
	App_Init();
	//LCD_ShowPicture(0,0,240,240,gImage_photo_240x240);
	// LCD_ShowChar8X16(100,100,'C',GREEN,WHITE);
	// LCD_ShowChar16X16(120,120,X,RED,WHITE);
	// LCD_ShowChar16X16(120+16,120,Y,RED,WHITE);
	// LCD_ShowChar16X16(120+32,120,D,RED,WHITE);
	// LCD_ShowChar32X32(160,160,XUE,BLUE,WHITE);
    LCD_ShowSuperString(120,120,"\xD0\xC5\xD3\xAF\xB4\xEF",RED,WHITE,LCD_32X32);
	xTaskCreate(Start_TaskFunction,"Start_Task",127,NULL,2,&Start_TaskHandle);
	vTaskStartScheduler();
	return 0;
}

