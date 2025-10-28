#ifndef _AT24C02_H_
#define _AT24C02_H_
	
void AT24C02_WriteByte(unsigned char WordAddress,uint8_t Data);
void AT24C02_WritePage(unsigned char WordAddress,uint8_t *Data);
unsigned char AT24C02_ReadByte(unsigned char WordAddress);
uint8_t  AT24C02_ReadData(uint8_t WordAddress, uint8_t *rData, uint8_t Datalen);
void AT24C02_ReadOTAInfo();
void AT24C02_WriteOTAInfo();

#endif

