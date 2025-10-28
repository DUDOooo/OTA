#include "stm32f10x.h"                  // Device header
#include "fsmc.h"
#include "stm32f10x_fsmc.h"
#include "stm32f10x_flash.h"
#include "FSMC.h"

void stm32_EraseFlash(uint32_t start,uint32_t num)
{
	uint32_t i;
	FLASH_Unlock();
	for(i=0;i<num;i++)
	{
		FLASH_ErasePage((0x8000000+start*1024)+(1024*i));//0x8000000Flash的起始地址，0x8000000+start*1024为start的首地址
	}
		FLASH_Lock();
}

void stm32_WriteFlash(uint32_t saddr,uint32_t *wdata,uint32_t wnum)//saddr起始地址，传入数据数组首地址，wnum写入了多少数据
{
	FLASH_Unlock();
	while(wnum)
	{
		FLASH_ProgramWord(saddr,*wdata);
		wnum-=4;
		saddr+=4;
		wdata++;
	}
			FLASH_Lock();
}

