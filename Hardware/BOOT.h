#ifndef __BOOT_H_
#define __BOOT_H_

void BootLoader_Brance(void);
typedef void (*load_a)(void);//用调用函数的方式更改PC指针,直接调用指针load_a实现函数调用
__asm void MSR_SP(uint32_t addr);
void LOAD_A(uint32_t addr);
void BootLoader_Clear(void);	
uint8_t BootLoader_Enter(uint8_t timeout);
void BootLoader_Info(void);
void BootLoader_Event(uint8_t *data,uint16_t datalen);
uint16_t Xmodem_CRC16(uint8_t *data,uint16_t datalen);
  
#endif

