#include "MG200.h"

/*****************
函数名称：FingerPrint_Init
函数功能：MG200指纹模块初始化
函数返回值：void
函数参数：void
备注：
    引脚：
	MG200_TX  --  USART6_RX  -- PC7	-- AF8  通信/驱动 数据线
	MG200_RX  --  USART6_TX	 -- PC6 -- AF8	通信/驱动 数据线
	ZY002_DETECT -- PC0 输入	指纹检测IO口 	 高电平有指纹 低电平无指纹
	ZY002_PWR -- PC1 推挽输出	指纹模块电源开关 高电平工作   低电平不工作
*******************/
void FingerPrint_Init(void)
{
    //使能GPIOC
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE);
	GPIO_InitTypeDef GPIO_InitStruct = {0};
    //配置PC0：通用输入配置下拉电阻，低电平有效
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStruct.GPIO_Speed = GPIO_Low_Speed;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_DOWN;
    GPIO_Init(GPIOC,&GPIO_InitStruct);
    //配置PC1推挽输出
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_Init(GPIOC,&GPIO_InitStruct);
    USART6_Init();
    //开启指纹模块
    FingerPrint_ON;
}

/*****************
函数名称：FingerPrint_SendData
函数功能：MG200指纹模块发送数据
函数返回值：void
函数参数：u8 cmd, u8 par
备注：
发送数据包函数（u8 参数1，u8 参数2）
串口6发送起始地址 		-- 0x6C
串口6发送MCU地址 		-- 0x63
串口6发送模块地址 		-- 0x62
串口6发送指令			-- 参数1
串口6发送给到指令的参数	-- 参数2
串口6发送预留码			-- 0x00
串口6发送(0x6c+0x63+0x62+cmd+par+res)&0xff
*******************/
void FingerPrint_SendData(u8 cmd,u8 par)
{
    u8 check = 0;
    USART6_SendByte(0x6C);
    USART6_SendByte(0x63);
    USART6_SendByte(0x62);
    USART6_SendByte(cmd);
    USART6_SendByte(par);
    USART6_SendByte(0x00);
    check = ((0x63+0x62+cmd+par+0x00)   & 0xff);
    USART6_SendByte(check);
   
    // 清除接收完成标志
    usart6_info.flag = 0;
}

/*****************
函数名称：FingerPrint_AnalyseData
函数功能：MG200指纹模块发送数据
函数返回值：u8 判断哪一步发送有错误
函数参数：u8 cmd,u8 *ret,u8 *par
备注：
判断第一个数据是否是起始地址 		-- 0x6C
判断第二个数据是否是送MCU地址 		-- 0x63
判断第三个数据是否是送模块地址 		-- 0x62
判断第四个数据是否是对应指令		-- 参数1
第五个数据是返回值 	 临时存放返回值         -- 参数2的地址保存 返回值
第六个数据返回参数   临时存放返回参数 		-- 参数3的地址保存 返回参数 
判断第八个数据校验和是否正确 
*******************/
u8 FingerPrint_AnalyseData(u8 cmd,u8 *ret,u8 *par)
{
    // 等待上一次数据发送完成
    while(usart6_info.flag == 0);
   usart6_info.flag = 0;
    u8 check = 0;
    if(usart6_info.data[0] != 0x6C) return 1;
    if(usart6_info.data[1] != 0x62) return 2;
    if(usart6_info.data[2] != 0x63) return 3;
    //if(usart6_info.data[3] != cmd)  return 4;
    u8 recv_cmd = usart6_info.data[3];
    if(recv_cmd != cmd)
    {
        printf("期望CMD：0X%02X\r\n", cmd);
        printf("实际CMD：0X%02X\r\n", recv_cmd);
        printf("接收标志：%d\r\n", usart6_info.flag);

        return 4;
    }
    *ret = usart6_info.data[4];
    *par = usart6_info.data[5];
    check = ((0x62+0x63+cmd+*ret+*par) & 0xff);
    if(usart6_info.data[7] != check) return 5;

    return 0;
}

/*****************
函数名称：FingerPrint_CaptureExtract
函数功能：MG200指纹模块采集指纹
函数返回值：u8 进展，0表示无误
函数参数：u8 par
备注：
    u8 返回值为状态
*******************/
u8 FingerPrint_CaptureExtract(u8 par)
{
    u8 res = 0, ack_par = 0, ret = 0;
    //发送采集指纹指令
    FingerPrint_SendData(0x51,par);
    //接收解析数据包指令
    ret = FingerPrint_AnalyseData(0x51,&res,&ack_par);
    if(ret)
    {
        printf("通信失败，失败原因：%d\r\n",ret);
        return 0xff;
    }
    	switch (res)
	{
		case 0x00: printf("抓取指纹图像及特征量提取成功！\r\n"); break;
		case 0xb1: printf("指纹过小(small finger)！\r\n"); break;
		case 0xb2: printf("无指纹(no finger)！\r\n"); break;
		case 0xb3: printf("指纹位置过于靠左, 需要将手指靠右边摁按(left finger)！\r\n"); break;
		case 0xb4: printf("指纹位置过于靠右, 需要将手指靠左边摁按(right finger)！\r\n"); break;
		case 0xb5: printf("指纹位置过于靠上, 需要将手指靠下边摁按(up finger)！\r\n"); break;
		case 0xb6: printf("指纹位置过于靠下, 需要将手指靠上边摁按(down finger)！\r\n"); break;
		case 0xb7: printf("手指过湿(指纹表面出汗或者水渍过多)(wet finger)！\r\n"); break;
		case 0xb8: printf("干燥手指(dry finger)！\r\n"); break;
		case 0xc0: printf("特征提取错误！\r\n"); break;
		case 0xc2: printf("特征提取错误(图像质量差)！\r\n"); break;
		default:   printf("抓取指纹图像及特征量提取错误！\r\n"); break;
	}
return 0;
}

/*****************
函数名称：FingerPrint_Enroll
函数功能：MG200指纹模块注册
函数返回值：u8 进展，0表示无误
函数参数：u8 id
备注：
    u8 返回值为状态
*******************/
u8 FingerPrint_Enroll(u8 id)
{
    u8 num = 3, i = 0;
    u8 res = 0, ack_par = 0, ret = 0;
    while(num)
    { 
       // NV400_SendCMD(0x10);
        printf("请放下手指，完成第%d次指纹采集\r\n",i+1);
        while(!FingerPrint_READ);
        FingerPrint_SendData(0x51,0x00+i);
        ret = FingerPrint_AnalyseData(0x51,&res,&ack_par);
        if(ret==0&&res==0)
        {
            printf("第%d次指纹采集采集成功！\r\n",i+1);
           // NV400_SendCMD(0x1C);
            num--;
            i++;
        }
        else
        {
            printf("第%d次指纹采集采集失败，请重新采集\r\n",i+1);
            printf("失败原因：%d\r\n",ret);
            printf("串口6接收到的信息：");
				//NV400_SendCMD(0x1A);
				for(u8 i = 0;i<8;i++)
					printf("0X%X ",usart6_info.data[i]);
				printf("\r\n");
          //  NV400_SendCMD(0x1A);
        }
        while(FingerPrint_READ);
    }
    //发送采集指纹指令
    FingerPrint_SendData(0x7F,id);
    //接收解析数据包指令
    ret = FingerPrint_AnalyseData(0x7F,&res,&ack_par);
    if(ret)
    {
        printf("通信失败，失败原因：%d\r\n",ret);
        return 0xff;
    }
    	switch(res)
	{
		case 0x00: printf("注册指纹成功！\r\n");NV400_SendCMD(0x1c);break;
		case 0x83: printf("ID 错误(ID < 0 或 ID > 最大用户数)或通信错误\r\n"); break;
		case 0x91: printf("注册失败(用户区域已满)\r\n"); break;
		case 0x93: printf("已经注册的 ID\r\n"); break;
		case 0x94: printf("指纹提取次数 < 3\r\n"); break;
	}
    return 0;
}

/*****************
函数名称：FingerPrint_Match1N
函数功能：MG200指纹模块指纹对比
函数返回值：u8 进展，0表示无误
函数参数：u8 *id
备注：
    u8 返回值为状态
*******************/
u8 FingerPrint_Match1N(u8 *id)
{
    if(FingerPrint_READ)
    {
        u8 res = 0, ack_par = 0, ret = 0;
        //发送采集指纹指令
        FingerPrint_SendData(0x71,0x00);
        //接收解析数据包指令
        ret = FingerPrint_AnalyseData(0x71,&res,&ack_par);
        if(ret)
        {
            printf("通信失败，失败原因：%d\r\n",ret);
            return 0xff;
        }
        switch(res)
			{
			    case 0x00: printf("对比成功！ID:%d\r\n",*id);Smart_Unlock();NV400_SendCMD(0x12);
				            break;
			    case 0x92: printf("对比失败！\r\n"); break;
				default:   printf("对比失败！\r\n"); break;
			}
    }
    return 0;
}

/*****************
函数名称：FingerPrint_EraseOne
函数功能：MG200指纹模块删除指定ID用户
函数返回值：u8 进展，0表示无误
函数参数：u8 id
备注：
    u8 返回值为状态
*******************/
u8 FingerPrint_EraseOne(u8 id)
{
    u8 res = 0, ack_par = 0, ret = 0;
   //发送采集指纹指令
    FingerPrint_SendData(0x73,id);
    //接收解析数据包指令
    ret = FingerPrint_AnalyseData(0x73,&res,&ack_par);
    if(ret)
    {
        printf("通信失败，失败原因：%d\r\n",ret);
        return 0xff;
    }  
    switch(res)
	{
	case 0x00: printf("删除成功！\r\n");NV400_SendCMD(0x05);break;
	case 0x83: printf("参数错误！\r\n");break;
	case 0x90: printf("未注册用户！\r\n"); break;
	case 0xff: printf("写入ROM错误！\r\n"); break;	
	default:   printf("删除失败！\r\n"); break;
	}
    return 0;
}

/*****************
函数名称：FingerPrint_EraseAll
函数功能：MG200指纹模块删除指定ID用户
函数返回值：u8 进展，0表示无误
函数参数：void
备注：
    u8 返回值为状态
*******************/
u8 FingerPrint_EraseAll(void)
{
    u8 res = 0, ack_par = 0, ret = 0;
   //发送采集指纹指令
    FingerPrint_SendData(0x54,0x00);
    //接收解析数据包指令
    ret = FingerPrint_AnalyseData(0x54,&res,&ack_par);
    if(ret)
    {
        printf("通信失败，失败原因：%d\r\n",ret);
        return 0xff;
    }
    switch(res)
	{
	case 0x00: printf("删除成功！\r\n");NV400_SendCMD(0x05);break;
	case 0x90: printf("删除失败！case 0x90\r\n"); break;
	default:   printf("删除失败！默认情况\r\n"); break;
	}
	return 0;
}