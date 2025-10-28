 #ifndef __SERIAL_H_
#define __SERIAL_H_
#include <stdio.h>
#include <stdarg.h>//封装sprintf
#include "stm32f10x_usart.h"

#define U0_RX_SIZE 2048
#define U0_TX_SIZE 2048
#define U0_RX_MAX 256
#define NUM  10

typedef struct{
	uint8_t *start;
	uint8_t *end;
}UCB_URxBuffptr;//接收缓冲区位置指向的标记位

typedef struct{
	uint16_t URxCounter;//计算接收到的数据量
	UCB_URxBuffptr URxDataPtr[NUM];
	UCB_URxBuffptr *URxDataIN;
	UCB_URxBuffptr *URxDataOUT;
	UCB_URxBuffptr *URxDataEND;
}UCB_CB;//Ctrol blog

extern UCB_CB U0CB;
extern uint8_t U0_RxBuff[U0_RX_SIZE];

void Usart0_Init(uint32_t bandrate);
void U0Rx_PtrInit(void);
void USART1_IRQHandler(void);
void MyMDA_Transfer(void);
void Serial_Printf(char *format,...);




//extern char Serial_RxPacket[];
//extern uint8_t Serial_RxFlag;

//void Serial_Init(void);
//void Serial_SendByte(uint8_t Byte);
//void Serial_SendArray(uint8_t *Array,uint16_t Lenght);
//void Serial_SendString(char *String);
//void Serial_SendNumber(uint32_t Number,uint8_t Lenght);
//void Serial_Printf(char *format,...);

#endif
