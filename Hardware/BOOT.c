#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "MyI2C.h"
#include "AT24C02.h"
#include "main.h"
#include "string.h"
#include "serial.h"
#include "BOOT.h"
#include "FSMC.h"
#include "stm32f10x_usart.h"  
#include "MyDMA.h"  
#include "Delay.h"
#include "W25Q64.h"

load_a load_A;

void BootLoader_Brance(void)
{
	if(BootLoader_Enter(20)==0)//如果没有进入命令行再判断是否OTA
	{
		if(OTA_Info.OTA_flag == OTA_SET_FLAG)
		{
			Serial_Printf("OTA更新\r\n");
			BootStaFlag|=UPDATA_A_FLAG;//置位
			UpDataA.W25Q64_BlockNB=0;//偏移量，0号是OTA
		}
		else
		{
			Serial_Printf("OTA跳转到A分区\r\n");
			LOAD_A(STM32_A_SADDR);
		}
	}
	Serial_Printf("进入Bootloader命令行\r\n");
	BootLoader_Info();
}



uint8_t BootLoader_Enter(uint8_t timeout)//进入分支判断
{
	Serial_Printf("%dms内输入w进入BootLoader命令行\r\n",timeout*100);
	while(timeout--)
	{
		Delay_ms(100);
		if(U0_RxBuff[0]=='w')
		{
			return 1;//进入命令行
		}
	}
	return 0;//不进入命令行
}



void BootLoader_Info(void)//信息
{
	Serial_Printf("\r\n");
	Serial_Printf("[1]擦除A区\r\n");
	Serial_Printf("[2]串口IAP下载A区程序\r\n");
	Serial_Printf("[3]设置OTA版本号\r\n");
	Serial_Printf("[4]查询OTA版本号\r\n");
	Serial_Printf("[5]向外部Flash下载程序\r\n");
	Serial_Printf("[6]使用外部Flash内程序\r\n");
	Serial_Printf("[7]重启\r\n");
}



void BootLoader_Event(uint8_t *data,uint16_t datalen)
{
	int temp, i;
	
	if(BootStaFlag==0)//等待顶层命令给串口
	{
		if((datalen==1)&&(data[0]='1'))
		{
			Serial_Printf("擦除A区\r\n");
			stm32_EraseFlash(STM32_A_START_SPAGE,STM32_A_PAGE_NUM);
		}
		else if((datalen==1)&&(data[0]='2'))
		{
			Serial_Printf("通过Xmodem协议，串口IAP下载A区程序，请使用bin格式文件\r\n");//bin二进制
			stm32_EraseFlash(STM32_A_START_SPAGE,STM32_A_PAGE_NUM);
			BootStaFlag|=(IAP_XMODEMC_FLAG|IAP_XMODEMD_FLAG);//写C和输入数据本为一个事件整体
			UpDataA.XmodemTimer=0;
			UpDataA.XmodemNUM=0;//结束后数据包编号记录清零	
		}
		else if((datalen==1)&&(data[0]='3'))
		{
			Serial_Printf("设置版本号\r\n");//
			BootStaFlag|=SET_VERSION_FLAG;//
		}
		else if((datalen==1)&&(data[0]='4'))
		{
			Serial_Printf("查询版本号\r\n");//
			AT24C02_ReadOTAInfo();//从24C02中读取数据
			Serial_Printf("版本号：%s\r\n",OTA_Info.OTA_ver);
			BootLoader_Info();//输出版本号后显示命令表
		}
		else if((datalen==1)&&(data[0]='5'))
		{
			Serial_Printf("向外部Flash下载程序，输入需要使用的块编号（1~9）\r\n");//
			BootStaFlag|=CMD_5_FLAG;
		}
		else if((datalen==1)&&(data[0]='6'))
		{
			Serial_Printf("使用外部Flash的程序，输入需要使用的块编号（1~9）\r\n");//
			BootStaFlag|=CMD_6_FLAG;
		}
		else if((datalen==1)&&(data[0]='7'))
		{
			Serial_Printf("重启\r\n");
			Delay_ms(100);
			NVIC_SystemReset();
		}
	}
	
	
	else if(BootStaFlag&IAP_XMODEMD_FLAG)
	{
		if((datalen==133)&&(data[0]=0x01))//128个有效数据+5(桢头0x01，数据包编号+数据包编号反码+2个字节的CRC校验）=完整数据包长度133
		{
			BootStaFlag&=~IAP_XMODEMC_FLAG;//自动写C结束;
			UpDataA.XmodemCRC=Xmodem_CRC16(&data[3],128);//计算数据:从哪开始，根据数据包结构图，有效数据在桢头，编号，编号反码后面开始
			if(UpDataA.XmodemCRC==data[131]*256+data[132])//检验位是最后的第132,133位
			{
				UpDataA.XmodemNUM++;//接收到了几个数据包？
				memcpy(&UpDataA.UpDataBuff[((UpDataA.XmodemNUM-1)%(STM32_PAGE_SIZE/128))*128],&data[3],128);//多个数据包，运完第一个128要偏移到下一个数据包起始位置继续
				if(UpDataA.XmodemNUM%(STM32_PAGE_SIZE/128)==0)//没有余数，写满8个数据包凑成一个完整的扇区传输
				{
					if(BootStaFlag&CMD5_XMODEM_FLAG)
					{
						for(i=0;i<4;i++)//1page=1024k,1024/W25Q64一次256=4
						{
							W25Q64_PageProgram((UpDataA.XmodemNUM/8-1)*4+UpDataA.W25Q64_BlockNB*64*4,&UpDataA.UpDataBuff[i*256],4);//uint32_t Address,uint8_t *DataArray,uint16_t count//UpDataA.W25Q64_BlockNB*64*4页偏移量
						}
					}
				else
					{
						stm32_WriteFlash(STM32_A_SADDR+((UpDataA.XmodemNUM/(STM32_PAGE_SIZE/128))-1)*STM32_PAGE_SIZE,(uint32_t *)UpDataA.UpDataBuff,STM32_PAGE_SIZE);//凑满一个扇区后开始进行写入A区
					}
					Serial_Printf("\x06");//校验正确ACK
				}
			else
			{
				Serial_Printf("\x15");//校验结果错误NCK
			}
		}
		if((datalen==1)&&(data[0]=0x04))//EOT=0X04,收到EOT表示数据传输结束
		{
			Serial_Printf("\x06");//回复收到结束信息
			if(UpDataA.XmodemNUM%(STM32_PAGE_SIZE/128)!=0)//接收完一个扇区的数据后还有剩余的数据
			{
				if(BootStaFlag&CMD5_XMODEM_FLAG)//外部写入Flash
				{
					for(i=0;i<4;i++)//1page=1024k,1024/W25Q64一次256=4
					{
					W25Q64_PageProgram((UpDataA.XmodemNUM/8)*4+UpDataA.W25Q64_BlockNB*64*4,&UpDataA.UpDataBuff[i*256],4);
					}
				}
				else//内部写入Flash
				{
					stm32_WriteFlash(STM32_A_SADDR+((UpDataA.XmodemNUM/(STM32_PAGE_SIZE/128)))*STM32_PAGE_SIZE,(uint32_t *)UpDataA.UpDataBuff,(UpDataA.XmodemNUM%(STM32_PAGE_SIZE/128))*128);//凑满一个扇区后开始进行写入A区
				}
			}
			BootStaFlag&=~IAP_XMODEMD_FLAG;//清除
			if(BootStaFlag&CMD5_XMODEM_FLAG)
			{
				BootStaFlag&=~CMD5_XMODEM_FLAG;
				OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]=UpDataA.XmodemNUM*128;//一个包128字节
				AT24C02_WriteOTAInfo();
				Delay_ms(100);
				BootLoader_Info();//显示命令行
			}
			else
			{
				Delay_ms(100);
				NVIC_SystemReset();//重启
			}
			}
		}
	}

	
	else if(BootStaFlag&SET_VERSION_FLAG)
	{
		if(datalen==26)//设置的版本号长度为26位数
		{
			if(sscanf((char *)data,"VER-%d.%d.%d-%d/%d/%d-%d:%d",&temp,&temp,&temp,&temp,&temp,&temp,&temp,&temp)==8)
			{
				memset(OTA_Info.OTA_ver,0,32);//先清零
				memcpy(OTA_Info.OTA_ver,data,26);//清零后写入，减少覆盖失误
				AT24C02_WriteOTAInfo();//保存到AT24C02中，掉电不丢失
				Serial_Printf("版本正确");
				BootStaFlag&=~SET_VERSION_FLAG;
				BootLoader_Info();
			}
			else
				Serial_Printf("版本号格式错误");
		}		
		else
			Serial_Printf("版本号长度错误");
	}
	
	
	else if(BootStaFlag&CMD_5_FLAG)
	{
		if(datalen==1)//1-9
		{
			if((data[0]>=0x31)&&(data[9]<=0x39))//1对应的十六进制数是0X31,9是0X39
			{
				UpDataA.W25Q64_BlockNB=data[0]-0x30;
				BootStaFlag|=(IAP_XMODEMC_FLAG|IAP_XMODEMD_FLAG|CMD5_XMODEM_FLAG);
				UpDataA.XmodemTimer=0;
				UpDataA.XmodemNUM=0;
				OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]=0;
				W25Q64_SectorErase(UpDataA.W25Q64_BlockNB);
				Serial_Printf("通过Xmodem协议，向外部Flash第%d个块下载程序，请使用bin格式文件\r\n",UpDataA.W25Q64_BlockNB);
				BootStaFlag&=~CMD_5_FLAG;
			}
			else
				Serial_Printf("编号错误");
		}
		else
			Serial_Printf("数据长度错误");
	}
	
	
	else if(BootStaFlag&CMD_5_FLAG)
	{
		if(datalen==1)//1-9
		{
			if((data[0]>=0x31)&&(data[9]<=0x39))//1对应的十六进制数是0X31,9是0X39
			{
				UpDataA.W25Q64_BlockNB=data[0]-0x30;
				BootStaFlag|=(IAP_XMODEMC_FLAG|IAP_XMODEMD_FLAG|CMD5_XMODEM_FLAG);
				UpDataA.XmodemTimer=0;
				UpDataA.XmodemNUM=0;
				OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]=0;
				W25Q64_SectorErase(UpDataA.W25Q64_BlockNB);
				Serial_Printf("通过Xmodem协议，向外部Flash第%d个块下载程序，请使用bin格式文件\r\n",UpDataA.W25Q64_BlockNB);
				BootStaFlag&=~CMD_5_FLAG;
			}
			else
				Serial_Printf("编号错误");
		}
		else
			Serial_Printf("数据长度错误");
	}
	
	
	else if(BootStaFlag&CMD_5_FLAG)
	{
		if(datalen==1)//1-9
		{
			if((data[0]>=0x31)&&(data[9]<=0x39))//1对应的十六进制数是0X31,9是0X39
			{
				UpDataA.W25Q64_BlockNB=data[0]-0x30;
				BootStaFlag|=(IAP_XMODEMC_FLAG|IAP_XMODEMD_FLAG|CMD5_XMODEM_FLAG);
				UpDataA.XmodemTimer=0;
				UpDataA.XmodemNUM=0;
				OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]=0;
				W25Q64_SectorErase(UpDataA.W25Q64_BlockNB);
				Serial_Printf("通过Xmodem协议，向外部Flash第%d个块下载程序，请使用bin格式文件\r\n",UpDataA.W25Q64_BlockNB);
				BootStaFlag&=~CMD_5_FLAG;
			}
			else
				Serial_Printf("编号错误");
		}
		else
			Serial_Printf("数据长度错误");
	}
	
	
	else if(BootStaFlag&CMD_6_FLAG)
	{
		if(datalen==1)//1-9
		{
			if((data[0]>=0x31)&&(data[9]<=0x39))//1对应的十六进制数是0X31,9是0X39
			{
				UpDataA.W25Q64_BlockNB=data[0]-0x30;
				BootStaFlag|=UPDATA_A_FLAG;
				BootStaFlag&=~CMD_6_FLAG;
			}
			else
				Serial_Printf("编号错误");
		}
		else
			Serial_Printf("数据长度错误");
	}
}


__asm void MSR_SP(uint32_t addr)//__asm调用汇编函数
{
	MSR MSP,r0//把R0写入MSP主堆栈指针
	BX r14//r14是LR链接寄存器，用于保存跳转地址返回值
}

void LOAD_A(uint32_t addr)
{
	if((*(uint32_t*)addr>=0x20000000)&&(*(uint32_t*)addr<=0x20004FFF))
	{
		MSR_SP(*(uint32_t*)addr);//初始化SP
		load_A =(load_a)*(uint32_t*)(addr+4);
		BootLoader_Clear();//完成跳转前清空	
		load_A();
	}//擦除后0XFFFF FFFF
	else
	{
		Serial_Printf("跳转A分区失败\r\n");
	}	
}



void BootLoader_Clear(void)
{
	USART_DeInit(USART1);//
	GPIO_DeInit(GPIOA);//复位处理
	GPIO_DeInit(GPIOB);
	
}



uint16_t Xmodem_CRC16(uint8_t *data,uint16_t datalen)//8位一字节，一个字节一个字节的校验
{
	uint8_t i;
	uint16_t Crcinit=0x0000;//初始值
	uint16_t Crcpoly=0x1021;//多项式
	
	while(datalen--)
	{
		Crcinit	=(*data<<8)^Crcinit;//左移8位到最高位进行判断
		for(i=0;i<8;i++)
		{
			if(Crcinit&0x8000)//0x1000 0000 0000 0000
			{
				Crcinit=(Crcinit<<1)^Crcpoly;//所有计算后的值都要累加到Crcinit
			}
				else
				{
					Crcinit=(Crcinit<<1);
				}
				data++;
		}
		return Crcinit;
	}
}


