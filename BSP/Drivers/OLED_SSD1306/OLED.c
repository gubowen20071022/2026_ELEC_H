#include "OLED.h"
#include <stddef.h>
#include "ti_msp_dl_config.h"
#include "oledfont.h"
#include "../../Port/MSPM0/bsp_port_i2c.h"

#define OLED_ADDR   0x3C
#define OLED_PAGE_COUNT 8U
#define OLED_WIDTH 128U
#define OLED_ASCII_FIRST 32U
#define OLED_ASCII_LAST 126U

static bool oled_write_cmd(unsigned char command)
{
    return (bsp_port_i2c_write_byte(OLED_ADDR, 0x00U, command) == 0);
}

static bool oled_write_data(unsigned char data)
{
    return (bsp_port_i2c_write_byte(OLED_ADDR, 0x40U, data) == 0);
}

static bool oled_set_pos_checked(unsigned char x, unsigned char y)
{
    if ((x >= OLED_WIDTH) || (y >= OLED_PAGE_COUNT)) {
        return false;
    }

    return oled_write_cmd((unsigned char)(0xB0U + y)) &&
           oled_write_cmd((unsigned char)(((x & 0xF0U) >> 4U) | 0x10U)) &&
           oled_write_cmd((unsigned char)((x & 0x0FU) | 0x01U));
}

void OLED_I2C_Init(void)
{

}

//写指令
void WriteCmd(unsigned char I2C_Command)
{
    (void)oled_write_cmd(I2C_Command);
}

//写数据
void WriteData(unsigned char I2C_Data)
{
    (void)oled_write_data(I2C_Data);
}
												 
//厂家初始化代码
void OLED_Init(void)
{
    (void)OLED_InitChecked();
}

bool OLED_InitChecked(void)
{
    static const unsigned char init_commands[] = {
        0xAEU, 0x00U, 0x10U, 0x40U, 0x81U, 0xCFU, 0xA1U, 0xC8U,
        0xA6U, 0xA8U, 0x3FU, 0xD3U, 0x00U, 0xD5U, 0x80U, 0xD9U,
        0xF1U, 0xDAU, 0x12U, 0xDBU, 0x40U, 0x20U, 0x02U, 0x8DU,
        0x14U, 0xA4U, 0xA6U, 0xAFU
    };
    unsigned int index;

    OLED_I2C_Init();
    delay_cycles(16000000);

    for (index = 0U;
         index < (unsigned int)(sizeof(init_commands) / sizeof(init_commands[0]));
         index++) {
        if (!oled_write_cmd(init_commands[index])) {
            return false;
        }
    }
    return true;
}

//设置光标起始坐标（x,y）
void OLED_SetPos(unsigned char x,unsigned char y)
{
        WriteCmd(0xb0+y);
        WriteCmd( (x & 0xf0) >> 4 | 0x10 );
        WriteCmd( (x & 0x0f) | 0x01 );
}

//填充整个屏幕
void OLED_Fill(unsigned char Fill_Data)
{
        unsigned char m,n;

        for(m=0;m<8;m++)
        {
                WriteCmd(0xb0+m);
                WriteCmd(0x00);
                WriteCmd(0x10);

                for(n=0;n<128;n++)
                {
                        WriteData(Fill_Data);
                }
        }
}

//清屏
void OLED_CLS(void)
{
        (void)OLED_ClearChecked();
}

bool OLED_ClearChecked(void)
{
    unsigned char page;
    unsigned char column;

    for (page = 0U; page < OLED_PAGE_COUNT; page++) {
        if (!oled_write_cmd((unsigned char)(0xB0U + page)) ||
            !oled_write_cmd(0x00U) || !oled_write_cmd(0x10U)) {
            return false;
        }

        for (column = 0U; column < OLED_WIDTH; column++) {
            if (!oled_write_data(0x00U)) {
                return false;
            }
        }
    }
    return true;
}

//将OLED从休眠中唤醒
void OLED_ON(void)
{
        WriteCmd(0xAF);
        WriteCmd(0x8D);
        WriteCmd(0x14);
}

//让OLED休眠 -- 休眠模式下,OLED功耗不到10uA
void OLED_OFF(void)
{
        WriteCmd(0xAE);
        WriteCmd(0x8D);
        WriteCmd(0x10);
}

void OLED_ShowStr(unsigned char x,unsigned char y,unsigned char ch[],unsigned char TextSize)
{
    (void)OLED_ShowStrChecked(x, y, ch, TextSize);
}

bool OLED_ShowStrChecked(unsigned char x, unsigned char y,
                         const unsigned char ch[], unsigned char TextSize)
{
    unsigned char glyph;
    unsigned char index;
    unsigned int text_index = 0U;

    if ((ch == NULL) || ((TextSize != 1U) && (TextSize != 2U))) {
        return false;
    }

    while (ch[text_index] != '\0') {
        if ((ch[text_index] < OLED_ASCII_FIRST) ||
            (ch[text_index] > OLED_ASCII_LAST)) {
            return false;
        }
        glyph = (unsigned char)(ch[text_index] - OLED_ASCII_FIRST);

        if (TextSize == 1U) {
            if (x > 126U) {
                x = 0U;
                y++;
            }
            if (!oled_set_pos_checked(x, y)) {
                return false;
            }
            for (index = 0U; index < 6U; index++) {
                if (!oled_write_data(F6x8[glyph][index])) {
                    return false;
                }
            }
            x = (unsigned char)(x + 6U);
        } else {
            if (x > 120U) {
                x = 0U;
                y++;
            }
            if ((y >= (OLED_PAGE_COUNT - 1U)) ||
                !oled_set_pos_checked(x, y)) {
                return false;
            }
            for (index = 0U; index < 8U; index++) {
                if (!oled_write_data(F8X16[(unsigned int)glyph * 16U + index])) {
                    return false;
                }
            }
            if (!oled_set_pos_checked(x, (unsigned char)(y + 1U))) {
                return false;
            }
            for (index = 0U; index < 8U; index++) {
                if (!oled_write_data(
                        F8X16[(unsigned int)glyph * 16U + index + 8U])) {
                    return false;
                }
            }
            x = (unsigned char)(x + 8U);
        }
        text_index++;
    }
    return true;
}

void OLED_ShowCN(unsigned char x,unsigned char y,unsigned char N)
{
        unsigned char i = 0;
        unsigned char addr = 32*N;

        OLED_SetPos(x,y);

        for(i=0;i<16;i++)
        {
                WriteData(F16X16[addr]);
                addr += 1;
        }

        OLED_SetPos(x,y+1);

        for(i=0;i<16;i++)
        {
                WriteData(F16X16[addr]);
                addr += 1;
        }
}

void OLED_ShowBMP(unsigned char x0,unsigned char y0,unsigned char x1,unsigned char y1,unsigned char BMP[])
{
        unsigned char x,y;
        unsigned int j = 0;

        if(y1 % 8 == 0)
        {
                y = y1 / 8;
        }
        else
        {
                y = y1 / 8+1;
        }

        for(y=y0;y<y1;y++)
        {
                OLED_SetPos(x0,y);

                for(x=x0;x<x1;x++)
                {
                        WriteData(BMP[j++]);
                }
        }
}





