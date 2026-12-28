#include "at24c02.h"
/*******
函数名称：AT24C02_Init
函数功能：初始化AT24C02配置
函数返回值：void
函数参数：void
备注：
	IIC3通信
*******/
void AT24C02_Init(void)
{
	IIC3_Init();
}

/*******
函数名称：AT24C02_WriteByte
函数功能：初始化AT24C02配置
函数返回值：u8
函数参数：u8	add
					u8 	data
备注：
			u8 add 字地址
			u8 data 数据
*******/
u8 AT24C02_WriteByte(u8 add,u8 data)
{
	IIC3_Start();
	
	if(IIC3_SendByte(AT24C02_ADDRW) != IIC3_ACK)
	{
		IIC3_Stop();
		return AT24C02_ADDRW_ERROR;
	}
	
	if(IIC3_SendByte(add) != IIC3_ACK)
	{
		IIC3_Stop();
		return AT24C02_ADD_ERROR;
	}
	
	if(IIC3_SendByte(data) != IIC3_ACK)
	{
		IIC3_Stop();
		return AT24C02_DATA_ERROR;
	}
	
	IIC3_Stop();
	//添加写保护周期
	delay_ms(5);
	return AT24C02_SUCC;
}
/*******
函数名称：AT24C02_ReadByte
函数功能：AT24C02随机读
函数返回值：u8
函数参数：u8	add
					u8 	data
备注：
			u8 add 字地址
			u8 data 数据
*******/
u8 AT24C02_ReadByte(u8 add,u8 *data)
{
	//起始条件
	IIC3_Start();
	//发送器件地址+写
	if((IIC3_SendByte(AT24C02_ADDRW)) != IIC3_ACK)
	{
		IIC3_Stop();
		return AT24C02_ADDRW_ERROR;
	}
	//发送要读的字地址
	if((IIC3_SendByte(add)) != IIC3_ACK)
	{
		IIC3_Stop();
		return AT24C02_ADD_ERROR;
	}
	//再次发送起始条件
	IIC3_Start();
	//发送要器件地址+读
	if((IIC3_SendByte(AT24C02_ADDRR)) != IIC3_ACK)
	{
		IIC3_Stop();
		return AT24C02_ADDRW_ERROR;
	}
	
	//开始接收，接收完发送NACK
	*data = IIC3_RecvByte(IIC3_NACK);
	
	//发送结束信号：
	IIC3_Stop();
	return AT24C02_SUCC;
}

/*******
函数名称：AT24C02_WritePage
函数功能：AT24C02页写
函数返回值：u8 完成进度
函数参数：u8 
备注：
	返回值 -- 进展 无误0 
	参数1	 		add 字地址
	参数2			len 写多少
	参数3			data 数据
*******/
u8 AT24C02_WritePage(u8 add, u8 len, u8* data)
{
	//如果要写入的长度大于8，直接返回
	if(len>(8-(add%8)))
		return AT24C02_OVER_FLOW;
	//发送起始信号
	IIC3_Start();
	//发送器件地址+写
	if((IIC3_SendByte(AT24C02_ADDRW))!=0)
	{
		//发送停止信号
		IIC3_Stop();
		//返回错误信息
		return AT24C02_ADDRW_ERROR;
	}
	//发送字地址
	if((IIC3_SendByte(add))!=0)
	{
		//发送停止信号
		IIC3_Stop();
		//返回错误信息
		return AT24C02_ADD_ERROR;
	}
	//发送字节信息
	while(len--)
	{
		if((IIC3_SendByte(*data++))!=0)
		{
			//发送停止信号
		IIC3_Stop();
		//返回错误信息
		return AT24C02_DATA_ERROR+len;
		}
	}
	//发送停止信号
	IIC3_Stop();
	//最大写入时间保护
	delay_ms(5);
	return AT24C02_SUCC;
}
/*******
函数名称：AT24C02_RaedBytes
函数功能：AT24C02连续读
函数返回值：u8 完成进度
函数参数：u8 
备注：
	返回值 -- 进展 无误0 
	参数1	 		add 字地址
	参数2			led 读多少
	参数3			data 数据
*******/
u8 AT24C02_RaedBytes(u8 add, u8 len, u8* data)
{
	//发送起始信号
	IIC3_Start();
	//发送器件地址+写
	if((IIC3_SendByte(AT24C02_ADDRW)) != 0)
	{
		//发送结束信号
		IIC3_Stop();
		//返回错误信息
		return AT24C02_ADDRW_ERROR;
	}
	//发送字地址
	if((IIC3_SendByte(add)) != 0)
	{
		//发送结束信号
		IIC3_Stop();
		return AT24C02_ADD_ERROR;
	}
	IIC3_Start();
	//发送器件地址+读
	if((IIC3_SendByte(AT24C02_ADDRR)) != 0)
	{
		//发送结束信号
		IIC3_Stop();
		return AT24C02_ADDRW_ERROR;
	}
	//开始接收数据
	while(len--)
	{
		//最后一次接收
		if(len == 0)
		{
			*data = IIC3_RecvByte(IIC3_NACK);
			break;
		}
		*data++ = IIC3_RecvByte(IIC3_ACK);
	}
	//发送结束信号
	IIC3_Stop();
	return AT24C02_SUCC;
}

/*******
函数名称：AT24C02_WritePages
函数功能：AT24C02多页写
函数返回值：u8 完成进度
函数参数：u8 
备注：
	返回值 -- 进展 无误0 
	参数1	 		add 字地址
	参数2			led 写多少
	参数3			data 数据
*******/
u8 AT24C02_WritePages(u8 add, u8 len, u8* data)
{
	u8 first_len = (8-(add%8));
	u8 ret = 0;
	
	if((len==0) || (len>256-add))
		return AT24C02_LEN_ERROR;
	
	else if(len<=first_len)
	{
		ret = AT24C02_WritePage(add,len,data);
		if(ret!=0)
				return AT24C02_WRITE_ERROR;
	}
	else if(len>first_len)
	{
		u8 page = (len-first_len)/8;
		u8 last_len = (len-first_len)%8;
		
		//填写剩余的字节
		ret = AT24C02_WritePage(add,first_len,data);
		if(ret!=0)
				return AT24C02_WRITE_ERROR;
		add += first_len;
		data += first_len;
		
		//开始换页
		for(u8 i = 0; i<page; i++)
		{
			ret = AT24C02_WritePage(add,8,data);
			if(ret!=0)
				return AT24C02_WRITE_ERROR;
			data += 8;
			add += 8;
		}
		if(last_len>0)
		{
			//解决剩下的
			ret = AT24C02_WritePage(add,last_len,data);
			if(ret!=0)
				return AT24C02_WRITE_ERROR;
		}
		else
			return AT24C02_SUCC;
	}
	return AT24C02_SUCC;
}
u8 AT24C02_Start_Flag = 0;
#define EEPROM_INIT_ADDR    0x00
#define EEPROM_INIT_FLAG    0xA5

#define SYSTEM_NORMAL_BOOT  0
#define SYSTEM_FIRST_BOOT   1
#define SYSTEM_EEPROM_ERROR 2

/******************************
函数名称：System_IsFirstBoot
函数功能：判断系统是否完成初始化
返回值：
    0：正常开机
    1：尚未初始化
    2：EEPROM读取失败
******************************/
u8 System_IsFirstBoot(void)
{
    u8 data = 0;
    u8 ret = 0;

    // 读取EEPROM初始化标志
    ret = AT24C02_ReadByte(EEPROM_INIT_ADDR, &data);

    // 判断读取是否成功
    if(ret != AT24C02_SUCC)
    {
        return SYSTEM_EEPROM_ERROR;
    }

    // 判断初始化标志
    if(data == EEPROM_INIT_FLAG)
    {
        return SYSTEM_NORMAL_BOOT;
    }
    else
    {
        return SYSTEM_FIRST_BOOT;
    }
}