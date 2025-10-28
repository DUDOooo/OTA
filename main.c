#include "stm32f10x.h"                  // Device header
#include "Delay.h"  
#include "OLED.h"  
#include "MYSPI.h" 
#include "W25Q64_INS.h"
#include "W25Q64.h"
#include "stm32f10x_it.h"
#include "serial.h"
#include <stdio.h>
#include <stdarg.h>
#include <String.h>
#include "MyDMA.h"
#include "stm32f10x_usart.h"
#include "MyI2C.h"
#include "AT24C02.h"
#include "main.h"
#include "Delay.h"
#include "BOOT.h"
#include "FSMC.h"

OTA_InfoCB OTA_Info;
UpDataA_CB UpDataA;
uint32_t BootStaFlag;//状态变化后需要做什么处理操作？32个二进制位，每个位都代表不同功能


int main(void)  
{
	uint8_t i;
	
  Delay_Init();
	Usart0_Init(921600);//
	MyI2C_Initn();
	W25Q64_Init();
	AT24C02_ReadOTAInfo();
	BootLoader_Brance();
	
	while(1)
	{
		Delay_ms(10);//直接延时，不开定时器减少资源占用
		if(U0CB.URxDataEND!=U0CB.URxDataIN)
		{
				BootLoader_Event(U0CB.URxDataOUT->start,U0CB.URxDataOUT->end-U0CB.URxDataOUT->start+1);
				U0CB.URxDataOUT++;
			if(U0CB.URxDataOUT==U0CB.URxDataEND)//判断缓冲区剩余空间还能不能满足一组数据存储
			{
				U0CB.URxDataOUT=&U0CB.URxDataPtr[0];
			}
		}
		
		
//根据步骤实现Xmodem协议通信	
	if(BootStaFlag&IAP_XMODEMC_FLAG)
		{
			if(UpDataA.XmodemTimer>=100)//
			{		
				Serial_Printf("C\r\n");//写C进入协议步骤	
				UpDataA.XmodemTimer=0;
			}
		UpDataA.XmodemTimer++;
		}
		
	}
		


	//判断A区更新传输结果	
		if(BootStaFlag&UPDATA_A_FLAG)
		{
			Serial_Printf("长度%d字节\r\n",OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]);	
			if(OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]%4==0)//前面每次写入4字节，%4为整，代表传输没问题实现字节对齐	
			{
				stm32_EraseFlash(STM32_A_START_SPAGE,STM32_A_PAGE_NUM);//FLSH写入前要先擦除，起始扇区，从这个扇区擦多少个
				for(i=0;i<OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]/STM32_PAGE_SIZE;i++)//每次拿1K=1024BIT
				{
					W25Q64_ReadData(i*STM32_PAGE_SIZE+UpDataA.W25Q64_BlockNB*64*1024,UpDataA.UpDataBuff,STM32_PAGE_SIZE);//缓冲区，地址（+多block时一次偏移64k），一次读取数
					stm32_WriteFlash(STM32_A_SADDR+i*STM32_PAGE_SIZE,(uint32_t *)UpDataA.UpDataBuff,STM32_PAGE_SIZE);//写入A区
				}
			}
			if(OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]%1024!=0)//有余数时	
			{
				W25Q64_ReadData(i*STM32_PAGE_SIZE+UpDataA.W25Q64_BlockNB*64*1024,UpDataA.UpDataBuff,OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]%1024);//缓冲区，地址（+多block时一次偏移64k），一次读取数
				stm32_WriteFlash(STM32_FLASH_SADDR+i*STM32_PAGE_SIZE,(uint32_t *)UpDataA.UpDataBuff,OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]%1024);
			}
			if(UpDataA.W25Q64_BlockNB==0)//OTA
			{
				OTA_Info.OTA_flag=0;
				AT24C02_WriteOTAInfo();//不止在RAM中改，会掉电丢失
			}
			Serial_Printf("A区更新完毕\r\n");	
		}
		else
		{
			Serial_Printf("长度错误\r\n");	
			BootStaFlag&=~UPDATA_A_FLAG;//清除标志位
		}
}


