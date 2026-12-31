#include "dma.h"

/*******
函数名称：DMA_SPI2_Init
函数功能：DMA_SPI2初始化
函数返回值：void
函数参数：
		参数1：数据的地址--存储器地址
		参数2：外设的地址--DR地址
		参数3：传输数据的长度--数据大小
备注：
	DMA1--Stream4--CH0--SPI2 TX
*******/
#include "dma.h"

// DMA1 Stream4全部状态标志
#define DMA_SPI2_FLAGS (DMA_FLAG_TCIF4  | \
                        DMA_FLAG_HTIF4  | \
                        DMA_FLAG_TEIF4  | \
                        DMA_FLAG_DMEIF4 | \
                        DMA_FLAG_FEIF4)

/*******
函数名称：DMA_SPI2_Init
函数功能：DMA_SPI2初始化
函数返回值：void
函数参数：无
备注：
    DMA1--Stream4--CH0--SPI2 TX
*******/
void DMA_SPI2_Init(void)
{
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);

    DMA_Cmd(DMA1_Stream4, DISABLE);
    while(DMA1_Stream4->CR & (1 << 0));

    // 关闭SPI2 DMA发送请求
    SPI_I2S_DMACmd(SPI2, SPI_I2S_DMAReq_Tx, DISABLE);

    // 恢复默认配置
    DMA_DeInit(DMA1_Stream4);
	DMA_InitTypeDef DMA_InitStruct;
    DMA_StructInit(&DMA_InitStruct);

    DMA_InitStruct.DMA_BufferSize = 1;
    DMA_InitStruct.DMA_Channel = DMA_Channel_0;
    DMA_InitStruct.DMA_DIR = DMA_DIR_MemoryToPeripheral;
    DMA_InitStruct.DMA_Memory0BaseAddr = 0;
    DMA_InitStruct.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
    DMA_InitStruct.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStruct.DMA_Mode = DMA_Mode_Normal;
    DMA_InitStruct.DMA_PeripheralBaseAddr = (u32)&SPI2->DR;
    DMA_InitStruct.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStruct.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStruct.DMA_Priority = DMA_Priority_High;

    // 直接模式
    DMA_InitStruct.DMA_FIFOMode = DMA_FIFOMode_Disable;
    DMA_InitStruct.DMA_FIFOThreshold = DMA_FIFOThreshold_1QuarterFull;
    DMA_InitStruct.DMA_MemoryBurst = DMA_MemoryBurst_Single;
    DMA_InitStruct.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;

    DMA_Init(DMA1_Stream4, &DMA_InitStruct);
    DMA_ClearFlag(DMA1_Stream4, DMA_SPI2_FLAGS);
}

/*******
函数名称：SPI2_DMA_Transfer
函数功能：SPI2_DMA_Transfer传输数据
函数返回值：void
函数参数：
		u8 *data传输数据
		u32 size传输数据大小
备注：
	DMA1--Stream4--CH0--SPI2 TX
*******/
/*******
函数名称：SPI2_DMA_Transfer
函数功能：SPI2 DMA阻塞式传输
函数返回值：SUCCESS / ERROR
函数参数：
    data：传输数据地址
    size：传输字节数
备注：
    DMA1--Stream4--CH0--SPI2 TX
*******/
ErrorStatus SPI2_DMA_Transfer(const u8* data, u32 size)
{
    u16 chunk;
    ErrorStatus result = SUCCESS;

    // 参数检查
    if(size == 0)
        return SUCCESS;

    if(data == 0)
        return ERROR;

    while(size > 0)
    {
        // 自动限制单次DMA传输长度
        chunk = (size > DMA_MAX_SIZE)
                ? DMA_MAX_SIZE : (u16)size;

        // 1. 关闭DMA
        DMA_Cmd(DMA1_Stream4, DISABLE);
        while(DMA1_Stream4->CR & (1 << 0));

        // 2. 清除历史标志位
        DMA_ClearFlag(DMA1_Stream4, DMA_SPI2_FLAGS);

        // 3. 设置存储器地址
        DMA_MemoryTargetConfig(
            DMA1_Stream4, (u32)data, DMA_Memory_0);

        // 4. 设置传输数量
        DMA_SetCurrDataCounter(DMA1_Stream4, chunk);

        // 5. 启动DMA
        DMA_Cmd(DMA1_Stream4, ENABLE);

        // 6. 开启SPI2 DMA发送请求
        SPI_I2S_DMACmd(
            SPI2, SPI_I2S_DMAReq_Tx, ENABLE);

        // 7. 等待DMA传输完成
        while(1)
        {
            // 检测DMA传输错误
            if(DMA_GetFlagStatus(
                DMA1_Stream4, DMA_FLAG_TEIF4) == SET ||
               DMA_GetFlagStatus(
                DMA1_Stream4, DMA_FLAG_DMEIF4) == SET)
            {
                result = ERROR;
                break;
            }

            // 检测传输完成
            if(DMA_GetFlagStatus(
                DMA1_Stream4, DMA_FLAG_TCIF4) == SET)
            {
                break;
            }
        }

        // 8. 关闭DMA
        DMA_Cmd(DMA1_Stream4, DISABLE);
        while(DMA1_Stream4->CR & (1 << 0));

        // 9. 关闭SPI DMA请求
        SPI_I2S_DMACmd(
            SPI2, SPI_I2S_DMAReq_Tx, DISABLE);

        // 10. 清除DMA标志
        DMA_ClearFlag(DMA1_Stream4, DMA_SPI2_FLAGS);

        if(result == ERROR)
            break;

        // 11. 更新地址和剩余长度
        data += chunk;
        size -= chunk;
    }

    // 12. 等待SPI发送缓冲区为空
    while(SPI_I2S_GetFlagStatus(
        SPI2, SPI_I2S_FLAG_TXE) == RESET);

    // 13. 等待SPI彻底发送完成
    while(SPI_I2S_GetFlagStatus(
        SPI2, SPI_I2S_FLAG_BSY) == SET);

    // 14. 清除SPI接收溢出标志
    (void)SPI2->DR;
    (void)SPI2->SR;

    return result;
}



/*******
函数名称：LCD_DMA_Clear
函数功能：DMA快速清屏
函数返回值：void
函数参数：RGB565颜色
*******/
void LCD_DMA_Clear(u16 color)
{
    static u8 buffer[BLOCK_SIZE];

    u32 i;
    u32 chunk;
    u32 remain = (u32)LCD_W * LCD_H * 2;

    u8 color_h = color >> 8;
    u8 color_l = color & 0xFF;

    // 填充颜色缓冲区
    for(i = 0; i < BLOCK_SIZE; i += 2)
    {
        buffer[i]     = color_h;
        buffer[i + 1] = color_l;
    }

    // 设置全屏显示区域
    LCD_Address_Set(0, 0, LCD_W - 1, LCD_H - 1);

    LCD_DC_DATA;
    LCD_CS_L;

    // 分块发送颜色数据
    while(remain > 0)
    {
        chunk = (remain > BLOCK_SIZE)? BLOCK_SIZE : remain;

        if(SPI2_DMA_Transfer(buffer, chunk) == ERROR)
            break;

        remain -= chunk;
    }

    LCD_CS_H;
}

/*******
函数名称：LCD_DMA_ShowImage
函数功能：DMA显示RGB565图片
函数返回值：void
函数参数：
    x0、y0：起始坐标
    wide：图片宽度
    high：图片高度
    image：图片数据地址
*******/
void LCD_DMA_ShowImage(u16 x0, u16 y0,u16 wide, u16 high,const u8* image)
{
    u32 imagesize;

    // 参数检查
    if(image == 0 || wide == 0 || high == 0)
        return;

    // 防止显示区域超出屏幕
    if((u32)x0 + wide > LCD_W ||
       (u32)y0 + high > LCD_H)
        return;

    // 计算RGB565图片字节数
    imagesize = (u32)wide * high * 2;

    // 设置显示区域
    LCD_Address_Set(
        x0, y0, x0 + wide - 1, y0 + high - 1);

    LCD_DC_DATA;
    LCD_CS_L;

    // DMA内部自动分块
    SPI2_DMA_Transfer(image, imagesize);

    LCD_CS_H;
}

// void SPI2_DMA_Transfer(u8* data, u32 size)
// {
//     if (size == 0) return;

//     while (size > 0)
//     {
//         u16 chunk = (size > 65535) ? 65535 : (u16)size;

//         DMA_Cmd(DMA1_Stream4, DISABLE);
//         while (DMA1_Stream4->CR & (1 << 0));

//         // 1. 开启前清除 Stream4 所有状态标志（防止第2次无法启动）
//         DMA_ClearFlag(DMA1_Stream4, DMA_FLAG_TCIF4 | DMA_FLAG_HTIF4 |
//                                     DMA_FLAG_TEIF4 | DMA_FLAG_DMEIF4 | DMA_FLAG_FEIF4);

//         DMA_MemoryTargetConfig(DMA1_Stream4, (u32)data, DMA_Memory_0);
//         DMA_SetCurrDataCounter(DMA1_Stream4, chunk);

//         DMA_Cmd(DMA1_Stream4, ENABLE);

//         // 2. 等待真正的传输完成标志 TCIF4，而不是只看 EN 位
//         while (DMA_GetFlagStatus(DMA1_Stream4, DMA_FLAG_TCIF4) == RESET);
//         DMA_ClearFlag(DMA1_Stream4, DMA_FLAG_TCIF4);

//         data += chunk;
//         size -= chunk;
//     }

//     // 3. 等 SPI 移位寄存器彻底发完，防止外层提前拉高 LCD_CS_H
//     while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
//     while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) == SET);

//     // 4. 清除 SPI 接收溢出标志（OVR），防止干扰后续普通写命令函数
//     (void)SPI2->DR;
//     (void)SPI2->SR;
// }