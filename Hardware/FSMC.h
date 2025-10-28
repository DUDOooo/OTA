#ifndef __FSMC_H_
#define __FSMC_H_

void stm32_EraseFlash(uint32_t start,uint32_t num);
void stm32_WriteFlash(uint32_t saddr,uint32_t *wdata,uint32_t wnum);


#endif

