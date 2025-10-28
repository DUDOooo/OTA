#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "MyI2C.h"
#include "AT24C02.h"
#include "main.h"
#include "string.h"

#define AT24C02_ADDRESS    0XA0

/**
* @brief  AT24C02写入一个字节
* @param  WordAddress要写入的地址
* @param  Data要写入的数据
* @retval 无
*/
void AT24C02_WriteByte(uint8_t WordAddress,uint8_t wData)//根据数据帧内容
{
	MyI2C_Start();
	MyI2C_SendByte(AT24C02_ADDRESS);
	MyI2C_ReceiveAck();
	MyI2C_SendByte(WordAddress);
	MyI2C_ReceiveAck();
	MyI2C_SendByte(wData);
	MyI2C_ReceiveAck();
	MyI2C_Stop();
}	

/**
* @brief  AT24C02写入一页
* @param  WordAddress要写入的地址
* @param  Data要写入的数据
* @retval 无
*/
void AT24C02_WritePage(uint8_t WordAddress,uint8_t *wData)//根据数据帧内容
{
	uint8_t i;
	MyI2C_Start();
	MyI2C_SendByte(AT24C02_ADDRESS);
	MyI2C_ReceiveAck();
	MyI2C_SendByte(WordAddress);
	MyI2C_ReceiveAck();
	for(i=0;i<8;i++)//AT24c02一页8字节
	{
		MyI2C_SendByte(wData[i]);
		MyI2C_ReceiveAck();
	}
	MyI2C_Stop();
}	

/**
* @brief  AT24C02读出一个字节,random随机读
* @param  WordAddress要读出的地址
* @retval 读出的数据
*/
uint8_t AT24C02_ReadByte(uint8_t WordAddress)
{
	uint8_t rData;
	MyI2C_Start();
	MyI2C_SendByte(AT24C02_ADDRESS);
	MyI2C_ReceiveAck();
	MyI2C_SendByte(WordAddress);  
	MyI2C_ReceiveAck();
	MyI2C_Start();
	MyI2C_SendByte(AT24C02_ADDRESS|0x01);
	MyI2C_ReceiveAck();
	rData=MyI2C_ReceiveAck();
	MyI2C_SendAck(1);
	MyI2C_Stop();
	return rData;
}

/**
* @brief  AT24C02读出一个字节
* @param  WordAddress要读出的地址
* @retval 读出的数据
*/
uint8_t  AT24C02_ReadData(uint8_t WordAddress, uint8_t *rData, uint8_t Datalen)
{
	uint8_t i;
	MyI2C_Start();
	MyI2C_SendByte(AT24C02_ADDRESS);
	MyI2C_ReceiveAck();
	for(i=0;i<Datalen-1;i++)
	{
		rData[i]=MyI2C_Read_Byte(1);//逻辑真
		MyI2C_ReceiveAck();
	}
	rData[Datalen-1]=MyI2C_Read_Byte(0);
	MyI2C_Stop();
	return 0;
}


void AT24C02_ReadOTAInfo()
{
	memset(&OTA_Info,0,OTA_INFOCB_SIZE);//memset对数组中的每一个元素赋相同的值
	AT24C02_ReadData(0,(uint8_t*)&OTA_Info,OTA_INFOCB_SIZE);
}

void AT24C02_WriteOTAInfo()
{
	uint8_t i;
	uint8_t *wptr;
	
	for(i=0;i<OTA_INFOCB_SIZE/8;i++)
	{
		AT24C02_WritePage(i*8,wptr+i*8);
		Delay_ms(5);
	}
}


