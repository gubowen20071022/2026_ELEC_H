#ifndef _APP_IRTRACKING_H_
#define _APP_IRTRACKING_H_

#include <stdbool.h>
#include <stdint.h>

#define IR_I2C_ADDR 0x12
extern int g_line_speed;
extern int g_debug_err;         // 导出err值用于调试显示
extern int g_debug_pid_out;     // 导出PID输出值用于调试显示
//void IRI2C_WriteByte(uint8_t addr, uint8_t dat);
//uint8_t IRI2C_ReadByte(uint8_t addr);
//void printf_i2c_data(void);
bool LineWalking(uint16_t *sensor_data);
#endif

