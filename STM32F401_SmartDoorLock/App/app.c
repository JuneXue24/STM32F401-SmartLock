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
    u8 key = 0;

    printf("Task1\r\n");

    while(1)
    {
        key = Key_S_Or_L();

        if(key == 1)
        {
            LCD_DMA_Clear(RED);
            // RFID_Register(RFID_PassID);

            // if(AT24C02_Start_Flag == 0)
            // {
            //     AT24C02_WritePages(
            //         4,4,RFID_PassID
            //     );
            // }
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void Task2(void *arg)
{
    
    printf("Task2\r\n");
    u8 KEY = 0;
    while(1)
    {
         KEY = Key_S_Or_L();

        if(KEY == 2)
            LCD_DMA_Clear(BLUE);
        TouchKey_OpenDoor();
        LCD_SetLight(90);
        delay_ms(20);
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
	FingerPrint_Init();
	SPI3_Init();
	RFID_Init();
	AT24C02_Init();
	TouchKey_Init();
    LCD_Pin_Init();
    Lcd_Light_Init();
    LCD_Init();
    W25Q64_Init();
    DMA_SPI2_Init();
	if(System_IsFirstBoot())
    {
        printf("系统首次开机\r\n");
        // 初始化完成后，写入标志位
        AT24C02_WriteByte(EEPROM_INIT_ADDR,EEPROM_INIT_FLAG);
		AT24C02_Start_Flag = 0;
    }
    else
    {
        printf("系统正常开机\r\n");
        // 读取EEPROM中保存的历史配置
       AT24C02_RaedBytes(4,4,RFID_PassID);
		AT24C02_Start_Flag = 1;
    }
	NV400_SendCMD(0x12);
}