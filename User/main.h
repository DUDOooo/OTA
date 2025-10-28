#ifndef __MAIN_H_
#define __MAIN_H_

//#include "stdint.h"

#define STM32_FLASH_SADDR 0x8000000        //FLASH的起始地址
#define STM32_PAGE_SIZE  1024             //扇区的大小
#define STM32_PAGE_NUM    64               //总扇区个数
#define STM32_B_PAGE_NUM  20               //B扇区个数
#define STM32_A_PAGE_NUM  STM32_PAGE_NUM-STM32_B_PAGE_NUM   //A扇区个数
#define STM32_A_START_SPAGE     STM32_B_PAGE_NUM                  //A从哪个扇区开始的，紧接着B区的末尾开始
#define STM32_A_SADDR     STM32_FLASH_SADDR+STM32_A_START_SPAGE*STM32_PAGE_SIZE    //A扇区起始地址

#define UPDATA_A_FLAG      0X00000001//更新A区 
#define IAP_XMODEMC_FLAG   0X00000002//xmodem协议发送大写字母C
#define IAP_XMODEMD_FLAG   0X00000004//xmodem协议开始写入数据
#define SET_VERSION_FLAG   0X00000008//版本号
#define CMD_5_FLAG         0X00000010
#define CMD5_XMODEM_FLAG   0X00000020//
#define CMD_6_FLAG         0X00000040


#define OTA_SET_FLAG       0XAABB1122//OTA

typedef struct{
	uint32_t OTA_flag;
  uint32_t Firelen[11];//做成一个数组，数组中每一个成员都记录了他对应程序的长度	，一页16字节，0-11=12,12*4=48/12=3设置12组量方便整除取整实现字节对应,0号给OTA专用
	uint8_t OTA_ver[32];//版本号保存于24C02中,按页写入，8字节一页

}OTA_InfoCB;//OTA初始化


typedef struct{
	uint8_t UpDataBuff[STM32_PAGE_SIZE];//每次拿1024个字节 
	uint32_t W25Q64_BlockNB;//1.记录；2.计算偏移量;n*64k
	uint32_t XmodemTimer;
	uint32_t XmodemNUM;//当前接受了几个数据,SIZE1024/一个包128=8包才能凑满一个扇区
	uint32_t XmodemCRC;//用于计算的CRC校验
}UpDataA_CB;//给A区更新

#define OTA_INFOCB_SIZE sizeof(OTA_InfoCB)

extern OTA_InfoCB OTA_Info;
extern UpDataA_CB UpDataA;
extern uint32_t BootStaFlag;

#endif

