#include "CY8CMBR3116.h"

//寄存器配置数组
unsigned char CY8CMBR3116_RegPara[128] = {
    0xFFu, 0x0Fu, 0xFFu, 0x0Fu, 0x00u, 0x00u, 0x00u, 0x00u,
    0xAAu, 0xAAu, 0xAAu, 0x00u, 0x80u, 0x80u, 0x80u, 0x80u,
    0x80u, 0x80u, 0x80u, 0x80u, 0x80u, 0x80u, 0x80u, 0x80u,
    0x7Fu, 0x7Fu, 0x7Fu, 0x7Fu, 0x08u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x80u,
    0x05u, 0x00u, 0x00u, 0x02u, 0x00u, 0x02u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x1Eu, 0x1Eu, 0x00u,
    0x00u, 0x1Eu, 0x1Eu, 0x00u, 0x00u, 0x00u, 0x01u, 0x01u,
    0x00u, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu,
    0xFFu, 0x00u, 0x00u, 0x00u, 0x20u, 0x03u, 0x01u, 0x63u,
    0x00u, 0x37u, 0x03u, 0x00u, 0x00u, 0x0Au, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0xA1u, 0xD5u
};

/*******
函数名称：TouchKey_Init
函数功能：触摸键盘初始化
函数返回值：void
函数参数：void
备注：
	PA1 --- RES 推挽输出
*******/
void TouchKey_Init(void)
{
    IIC1_Init();
    //使能时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
	//GPIOA的配置
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_1;//引脚
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;//输出模式
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;//推挽输出
    GPIO_Init(GPIOA,&GPIO_InitStruct);

    //硬件复位
    TOUCHKEY_RES_H;
    delay_ms(1);
    TOUCHKEY_RES_L;
    delay_ms(1);
    TOUCHKEY_RES_H;
    //等待启动时间
    delay_ms(20);
    TouchKey_regcfg(1);
}

/*******
函数名称：TouchKey_Start
函数功能：触摸键盘起始条件
函数返回值：void
函数参数：u8 RW
备注：
*******/
void TouchKey_Start(u8 RW)
{
    u8 ack = 0;
    do{
        IIC1_Start();
        ack = IIC1_SendByte(TOUCHKEY_ADDR+RW);
    }while(ack);//等待应答成功
}

/*******
函数名称：TouchKey_WriteData
函数功能：触摸键盘写入数据
函数返回值：u8
函数参数：u8 addr,u8 len,u8 *Wbuf
备注：
*******/
u8 TouchKey_WriteData(u8 addr,u8 len,u8 *Wbuf)
{
    u8 ack = 0;
    //1.发送起始条件并应答成功
    TouchKey_Start(0);
    //2.发送寄存器地址
    ack = IIC1_SendByte(addr);
    if(ack)
    {
        IIC1_Stop();
        return 1;
    }
    //3.发送len长度的数据
    while(len--)
    {
        ack = IIC1_SendByte(*Wbuf++);
        if(ack)
        {
            IIC1_Stop();
            return 2;
        }
    }
    //4.发送数据完成，发送停止信号
    IIC1_Stop();
    return 0;
}

/*******
函数名称：TouchKey_ReadData
函数功能：触摸键盘读取数据
函数返回值：u8
函数参数：u8 addr,u8 len,u8 *Wbuf
备注：
*******/
u8 TouchKey_ReadData(u8 addr,u8 len,u8 *Rbuf)
{
     u8 ack = 0;
    //1.发送起始条件并应答成功
    TouchKey_Start(0);
    //2.发送寄存器地址
    ack = IIC1_SendByte(addr);
    if(ack)
    {
        IIC1_Stop();
        return 1;
    }
    //完成设置并且设置器件地址
    IIC1_Stop();

    //3.重新发送起始条件，读
    TouchKey_Start(1);

    while(--len)
    {
        *Rbuf = IIC1_RecvByte(0);
        Rbuf++;
    }
    //接收完最后一个数据，发送不应答
    *Rbuf = IIC1_RecvByte(1);
    //发送停止信号
    IIC1_Stop();
    return 0;
}

/******************************************************
*函 数 名：CY8CMBR3116_RdCfgStatus
*函数功能：读取配置状态
*参    数：None 
*返 回 值：返回值是0不是出厂配置     返回值是1是出厂配置
*备    注：
*******************************************************/
u8 TouchKey_RdCfgStatus(void)
{
    u8 status = 0;
    TouchKey_ReadData(SYSTEM_STATUS,1,&status);
    return status;
}

/******************************************************
*函 数 名：TouchKey_WrCmd
*函数功能：命令寄存器操作
*参    数：u8 cmd
*返 回 值：u8    返回IIC的校验值
*备    注：
*******************************************************/
u8 TouchKey_WrCmd(u8 cmd)
{
    u8 Wr_Cmd = 0;
    Wr_Cmd = TouchKey_WriteData(CTRL_CMD,1,&cmd);
    return Wr_Cmd;
}

/******************************************************
*函 数 名：TouchKey_RdCmdErr
*函数功能：读指令执行的错误状态
*参    数：None
*返 回 值：u8    
*备    注：0: 指令执行成功   
		   0xfd：对闪存写入失败  
		   0xfe：CONFIG_CRC 所存储的配置 CRC 校验和与计算得到的配置 CRC 校验和不一致  
		   0xff：指令无效
*******************************************************/
u8 TouchKey_RdCmdErr(void)
{
	u8 err_val = 0;
	TouchKey_ReadData(CTRL_CMD_ERR,1,&err_val);
	return err_val;
}

/******************************************************
*函 数 名：CY8CMBR3116_regcfg
*函数功能：配置CY8CMBR3116寄存器
*参    数：u8 dfg_flag     1:强制配置    0：根据情况决定是否配置
*返 回 值：返回值：0 配置成功    返回值：1 使用原配置  
									2：寄存器配置值推送失败 
									3：保存闪存失败
									4：总体配置失败
*备    注： 配置寄存器
			发送保存指令
			保存配置信息需要300ms
			复位生效
*******************************************************/
u8 TouchKey_regcfg(u8 dfg_flag)
{
    u8 Reg_staus = 0,ack = 0,num = 10;
    u8 err = 0,Reg_Num = 0;
    //读取出厂配置寄存器
    Reg_staus = TouchKey_RdCfgStatus();
    //判断是不是出厂配置
    if(Reg_staus)
    {
        printf("此芯片是出厂配置\r\n");
    }
    else
    {
         printf("此芯片不是出厂配置\r\n");
    }
    //判断是否需要强制配置
    if(Reg_staus == 0 && dfg_flag == 0)
    {
        printf("此芯片无需配置\r\n");
        return 1;
    }
Reg_Init:
    num = 10;
    //配置寄存器
    //不一定会答应，需要多次配置
    while(num--)
    {
        ack = TouchKey_WriteData(REGCFG_ADDR,128,CY8CMBR3116_RegPara);
        if(ack==0)break;
    }
    if(ack==0)
    {
        printf("此寄存器数据写入成功！\r\n");
        num = 10;
    }   
    else
    {
        printf("此寄存器数据写入失败！\r\n");
        return 2;
    }
    //将配置存储到非易失性存储器中
    //保持成功需要220+50ms时间
    while(num--)
    {
        ack = TouchKey_WrCmd(2);
        if(ack==0)break;
    }
    if(ack==0)
    {
        printf("此芯片寄存器数据保存指令成功！\r\n");
    }   
    else
    {
        printf("此芯片寄存器数据保存指令失败！\r\nn");
        return 3;
    }
    delay_ms(300);
    
    err = TouchKey_RdCmdErr();
    switch(err)
	{
		case 0:printf("指令执行成功\r\n");break;
		case 0xfd:printf("闪存写入失败\r\n");break;
		case 0xfe:printf("CRC校验失败\r\n");break;
		case 0xff:printf("指令无效\r\n");break;
	}

    //统计重新配置次数
    Reg_Num++;
    //如果保存失败
    if(err!=0)
    {
        if(Reg_Num<10)
            goto Reg_Init;
        else
        {
            printf("配置失败！\r\n");
            return 4;
        }
    }
    //配置成功后软件复位，重启
    ack = TouchKey_WrCmd(0xff);
    delay_ms(20);

    printf("配置成功！\r\n");
    return 0;
}


/******************************************************
*函 数 名：TouchKey_ReadKey
*函数功能：获取按键值
*参    数：void
*返 回 值：u8    
*备    注：
*******************************************************/
u8 TouchKey_ReadKey(void)
{
    u8 ack = 0;
    u8 Key_Val[2] = {0};
    u16 Key_Num = 0;
    //获取寄存器地址
    ack = TouchKey_ReadData(BUTTON_STA,2,Key_Val);
    if(ack)
    {
        printf("获取按键失败！\r\n");
        return 0xff;
    }
    Key_Num = (Key_Val[0] | (Key_Val[1]<<8));
    switch(Key_Num)
	{
			case 0x0008: return '1';
			case 0x0010: return '2';
			case 0x0100: return '3';
			case 0x0004: return '4';
			case 0x0020: return '5';
			case 0x0200: return '6';
			case 0x0001: return '7';
			case 0x0080: return '8';
			case 0x0800: return '9';
			case 0x0002: return '*';
			case 0x0040: return '0';
			case 0x0400: return '#';
			default:return 0xff;	
	}
}


void TouchKey_PlayVoice(u8 key)
{
    switch (key)
    {
        case '0': NV400_SendCMD(0x1f); break;
        case '1': NV400_SendCMD(0x20); break;
        case '2': NV400_SendCMD(0x21); break;
        case '3': NV400_SendCMD(0x22); break;
        case '4': NV400_SendCMD(0x23); break;
        case '5': NV400_SendCMD(0x24); break;
        case '6': NV400_SendCMD(0x25); break;
        case '7': NV400_SendCMD(0x26); break;
        case '8': NV400_SendCMD(0x27); break;
        case '9': NV400_SendCMD(0x28); break;
        case '*': NV400_SendCMD(0x29); break;
        case '#': NV400_SendCMD(0x2a); break;
        default:  break;
    }
}

/******************************************************
*函 数 名：TouchKey_KeyScan
*函数功能：获取按键值
*参    数：void
*返 回 值：u8    
*备    注：
*******************************************************/
u8 TouchKey_KeyScan(void)
{
    static u8 key_flag = 1;
    u8 key_num = 0xff;
    u8 keytemp = 0xff;
    key_num = TouchKey_ReadKey();
    if(key_num != 0xff && key_flag)
    {
        keytemp = key_num;
        key_flag = 0;
    }
    if(key_num == 0xff && key_flag==0)
    {
        key_flag = 1;
    }
    return keytemp;
}


u8 USSER_PASSWD[10] = {"888888"};
u8 PWD[10] = {0};
u8 PWD_NUM = 0;
/******************************************************
*函 数 名：TouchKey_KeyScan
*函数功能：密码开锁
*参    数：void
*返 回 值：void  
*备    注：
*******************************************************/
void TouchKey_OpenDoor(void)
{
    u8 key_num = 0;
    key_num = TouchKey_KeyScan();
    if(key_num != 0xff)
    {
        if(key_num == '#')//确认键
        {
            TouchKey_PlayVoice('#');
            if(strncmp(USSER_PASSWD,PWD,MAX_PWD)==0)
            {
                printf("密码正确，已开门\r\n");
                NV400_SendCMD(47);
            }
            else
            {
                printf("密码错误，验证失败！\r\n");
                NV400_SendCMD(0x1a);
            }
            memset(PWD,0,MAX_PWD);
            PWD_NUM = 0;
        }
        else if(key_num == '*')//删除键
        {
            TouchKey_PlayVoice('*');
            if(PWD_NUM>=1)
            {
                PWD_NUM--;
                PWD[PWD_NUM] = '\0';
                printf("当前输入的密码值为：%s\r\n",PWD);
            }
        }
        else
        {
            TouchKey_PlayVoice(key_num);
            if(PWD_NUM<MAX_PWD)
            {
                PWD[PWD_NUM++] = key_num;
                PWD[PWD_NUM] = '\0';
                printf("当前输入的密码值为：%s\r\n",PWD);
            }
            else
            {
                printf("密码超出长度！\r\n");
            }
        }
    }
}