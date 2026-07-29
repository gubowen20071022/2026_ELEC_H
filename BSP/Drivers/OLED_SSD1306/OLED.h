#ifndef __OLED_H__

#define __OLED_H__

#include <stdbool.h>

void OLED_I2C_Init(void);

//int I2C_WriteByte(uint8_t addr,uint8_t data);

void WriteCmd(unsigned char I2C_Command);

void WriteData(unsigned char I2C_Data);

void OLED_Init(void);

bool OLED_InitChecked(void);

void OLED_SetPos(unsigned char x,unsigned char y);

void OLED_Fill(unsigned char Fill_Data);

void OLED_CLS(void);

bool OLED_ClearChecked(void);

void OLED_ON(void);

void OLED_OFF(void);

void OLED_ShowStr(unsigned char x,unsigned char y,unsigned char ch[],unsigned char TextSize);

bool OLED_ShowStrChecked(unsigned char x, unsigned char y,
                         const unsigned char ch[], unsigned char TextSize);

void OLED_ShowCN(unsigned char x,unsigned char y,unsigned char N);

void OLED_ShowBMP(unsigned char x0,unsigned char y0,unsigned char x1,unsigned char y1,unsigned char BMP[]);

#endif

