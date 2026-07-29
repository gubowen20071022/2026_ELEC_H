#include "bsp_motor_usart.h"
#include "../../Port/MSPM0/bsp_port_motor_uart.h"

/************************************************
函数名称 ： Send_Motor_U8		Function name: Send_Motor_U8
功    能 ： USART1发送一个字符	Function: USART1 sends a character
参    数 ： Data --- 数据		Parameter: Data --- data
返 回 值 ： 无					Return value: None
*************************************************/
void Send_Motor_U8(uint8_t Data)
{
	bsp_port_motor_uart_write_byte_blocking(Data);
}

/************************************************
函数名称 ： Send_Motor_ArrayU8	Function name: Send_Motor_ArrayU8
功    能 ： 串口1发送N个字符		Function: Serial port 1 sends N characters
参    数 ： pData ---- 字符串	Parameter: pData ---- string
            Length --- 长度		Length --- length
返 回 值 ： 无					Return value: None
*************************************************/
void Send_Motor_ArrayU8(uint8_t *pData, uint16_t Length)
{
	while (Length--)
	{
		Send_Motor_U8(*pData);
		pData++;
	}
}

void UART_Console_write(uint8_t *data, uint16_t size)
{
	// 调用Port层的DMA发送接口
	bsp_port_motor_uart_write(data, size);
}
