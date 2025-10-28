#include "serial.h" 

#ifndef __MYDMA_H_
#define __MYDMA_H_

void MyDMA_Init(uint32_t AddrA,uint32_t AddrB,uint16_t Size,uint8_t U0_RxBuff[U0_RX_SIZE]);
void MyMDA_Transfer(void);

#endif
