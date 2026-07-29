#ifndef __BSP_OPENMV_USART_H_
#define __BSP_OPENMV_USART_H_

#include "ti_msp_dl_config.h"
#include <stdbool.h>
#include <stdint.h>

extern volatile int   openmv_distance;
extern volatile uint8_t openmv_new_data;

/**
 * @brief 处理OpenMV接收到的单个字节
 * @param byte 接收到的字节
 *
 * 此函数由UART ISR调用，逐字节处理OpenMV发送的距离数据。
 * 函数会在接收到完整的数据行时更新 openmv_distance 和 openmv_new_data。
 */
void OpenMV_RxByte(uint8_t byte);

/** Clear the latched startup-servo stop event before UART reception starts. */
void OpenMV_ResetStartupStopEvent(void);

/** Return true after the configured OpenMV stop line has been received. */
bool OpenMV_StartupStopEventPending(void);

#endif

