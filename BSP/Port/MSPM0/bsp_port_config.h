#ifndef BSP_PORT_CONFIG_H
#define BSP_PORT_CONFIG_H

#include "ti_msp_dl_config.h"

/**
 * @file bsp_port_config.h
 * @brief MSPM0 板级硬件配置集中管理
 *
 * 当换MSPM0新板子或改硬件连接时，只需修改此文件中的宏定义即可。
 * 其他BSP模块无需修改源码，只需更新此配置文件。
 */

//=====================================================================================
// Legacy external motor-board UART backend
//=====================================================================================
#define BSP_USE_LEGACY_MOTOR_UART    0

#if BSP_USE_LEGACY_MOTOR_UART
#define BSP_MOTOR_UART_INST           UART_1_INST
#define BSP_MOTOR_UART_INT_IRQn       UART_1_INST_INT_IRQN
#define BSP_MOTOR_DMA_INST            DMA
#define BSP_MOTOR_DMA_CHAN_ID         DMA_CH0_CHAN_ID
#endif

//=====================================================================================
// Active UART instance mappings
//=====================================================================================

#define BSP_OPENMV_UART_INST          UART_3_INST
#define BSP_OPENMV_UART_INT_IRQn      UART_3_INST_INT_IRQN

#define BSP_DEBUG_UART_INST           UART_0_INST
#define BSP_DEBUG_UART_INT_IRQn       UART_0_INST_INT_IRQN

#define BSP_BLUETOOTH_UART_INST       BLUETOOTH_UART_INST
#define BSP_BLUETOOTH_UART_INT_IRQn   BLUETOOTH_UART_INST_INT_IRQN
#define BSP_BLUETOOTH_UART_IRQ_PRIORITY 2U

//=====================================================================================
// NRF24L01 software-SPI configuration
//=====================================================================================
// Kept disabled until the user adds CE/CSN/SCK/MOSI/MISO in SysConfig and
// regenerates ti_msp_dl_config.h/.c manually. The port placeholder fails safe.
#define BSP_USE_NRF24L01              0

//=====================================================================================
// TM1650 software two-wire GPIO configuration
//=====================================================================================
// User-confirmed final wiring: SCL=PA9, SDA=PA8. The generated pin names were
// read back after manual SysConfig generation. This remains driver-only and is
// not automatically initialized or called by RaceController.
#define BSP_USE_TM1650                1
#define BSP_TM1650_I2C_HALF_PERIOD_US 5U

#if BSP_USE_TM1650
#define BSP_TM1650_GPIO_PORT          TM1650_GPIO_PORT
#define BSP_TM1650_SCL_PIN            TM1650_GPIO_I2C1_SCL0_PIN
#define BSP_TM1650_SDA_PIN            TM1650_GPIO_I2C1_SDA0_PIN
#define BSP_TM1650_SCL_IOMUX          TM1650_GPIO_I2C1_SCL0_IOMUX
#define BSP_TM1650_SDA_IOMUX          TM1650_GPIO_I2C1_SDA0_IOMUX
#endif

//=====================================================================================
// High-power MOSFET driver module GPIO configuration
//=====================================================================================
// Keep the legacy module buildable, but prevent it from touching PB2 until a
// dedicated MOSFET pin is assigned in SysConfig.
#define BSP_USE_MOSFET_DRIVER         0

#if BSP_USE_MOSFET_DRIVER
#define BSP_MOSFET_DRIVER_PORT        MOSFET_DRIVER_PORT
#define BSP_MOSFET_DRIVER_PIN         MOSFET_DRIVER_PIN_10_PIN
#endif

//=====================================================================================
// L520 dual motor open-loop configuration
//=====================================================================================
// The generated instance names retain the historical TB6612 label, but the
// connected power stage must be rated for the L520 motor's 3.2 A stall current.
#define BSP_USE_L520_MOTOR                 1

#if BSP_USE_L520_MOTOR
#define BSP_L520_PWM_TIMER_INST            TB6612_PWM_INST
#define BSP_L520_PWM_CHANNEL_A             GPIO_TB6612_PWM_C0_IDX
#define BSP_L520_PWM_CHANNEL_B             GPIO_TB6612_PWM_C1_IDX
#define BSP_L520_DIRECTION_PORT            TB6612_DIR_PORT
#define BSP_L520_AIN1_PIN                  TB6612_DIR_AIN1_PIN
#define BSP_L520_AIN2_PIN                  TB6612_DIR_AIN2_PIN
#define BSP_L520_BIN1_PIN                  TB6612_DIR_BIN1_PIN
#define BSP_L520_BIN2_PIN                  TB6612_DIR_BIN2_PIN
#define BSP_L520_ENABLE_PORT               TB6612_STBY_PORT
#define BSP_L520_ENABLE_PIN                TB6612_STBY_PIN_4_PIN

#endif

#define BSP_L520_PWM_PERIOD_COUNTS         3200U
#define BSP_L520_PWM_RUN_LIMIT_COUNTS      2560U
#define BSP_L520_MOTOR_POLARITY_A         -1
#define BSP_L520_MOTOR_POLARITY_B         -1

//=====================================================================================
// I2C 实例映射
//=====================================================================================
#define BSP_OLED_I2C_INST             I2C_1_INST
#define BSP_OLED_I2C_ADDR             0x3C    // OLED SSD1306 I2C地址

//=====================================================================================
// MPU6050 software-I2C configuration
//=====================================================================================
#define BSP_USE_MPU6050               1
#define BSP_MPU6050_GPIO_PORT         I2C_PORT
#define BSP_MPU6050_SDA_PIN           I2C_SDA_PIN
#define BSP_MPU6050_SCL_PIN           I2C_SCL_PIN
#define BSP_MPU6050_SDA_IOMUX         I2C_SDA_IOMUX
#define BSP_MPU6050_SCL_IOMUX         I2C_SCL_IOMUX
#define BSP_MPU6050_I2C_HALF_PERIOD_US 5U

//=====================================================================================
// YbImu software-I2C configuration (shared physical PA0/PA1 bus)
//=====================================================================================
#define BSP_USE_YBIMU                  1
#define BSP_YBIMU_GPIO_PORT            BSP_MPU6050_GPIO_PORT
#define BSP_YBIMU_SDA_PIN              BSP_MPU6050_SDA_PIN
#define BSP_YBIMU_SCL_PIN              BSP_MPU6050_SCL_PIN
#define BSP_YBIMU_SDA_IOMUX            BSP_MPU6050_SDA_IOMUX
#define BSP_YBIMU_SCL_IOMUX            BSP_MPU6050_SCL_IOMUX
#define BSP_YBIMU_EDGE_DELAY_US         1U
#define BSP_YBIMU_CLOCK_DELAY_US        5U
#define BSP_YBIMU_ACK_POLL_COUNT        10U

//=====================================================================================
// GPIO 灰度传感器映射（8通道多路复用）
//=====================================================================================
#define BSP_GRAYSENSOR_PORT           GrayS_PORT

// 通道选择引脚（AD0, AD1, AD2）
#define BSP_GRAYSENSOR_AD0_PIN        GrayS_PIN_0_PIN
#define BSP_GRAYSENSOR_AD1_PIN        GrayS_PIN_1_PIN
#define BSP_GRAYSENSOR_AD2_PIN        GrayS_PIN_2_PIN

// 数据输出引脚（OUT）
#define BSP_GRAYSENSOR_OUT_PIN        GrayS_PIN_3_PIN

//=====================================================================================
// 灰度传感器配置
//=====================================================================================
// 灰度值极性：1表示OUT低电平为黑线（取反），0表示OUT高电平为黑线
#define BSP_GRAYSCALE_ACTIVE_LOW      1

// 通道切换后的稳定延时，单位：微秒
#define BSP_GRAYSCALE_SETTLE_US       50

//=====================================================================================
// OLED 显示配置
//=====================================================================================
#define BSP_OLED_I2C_ADDR             0x3C    // OLED I2C从机地址
#define BSP_OLED_CTRL_BYTE            0x00    // 控制字节（命令）
#define BSP_OLED_DATA_BYTE            0x40    // 数据字节

//=====================================================================================
// Servo Configuration (双舵机控制)
//=====================================================================================
#define BSP_USE_SERVO                 1       // 使能舵机功能

// 硬件资源配置
#define BSP_SERVO_TIMER_INST          PWM_Servo_INST      // TIMA0 实例
#define BSP_SERVO_CH0_INDEX           DL_TIMER_CC_0_INDEX // 180° 舵机（通道0）
#define BSP_SERVO_CH1_INDEX           DL_TIMER_CC_1_INDEX // 270° 舵机（通道1）

// 舵机类型参数
#define BSP_SERVO1_MAX_ANGLE          180     // 180° 舵机最大角度
#define BSP_SERVO1_CENTER_ANGLE       90      // 180° 舵机中心角度
#define BSP_SERVO2_MAX_ANGLE          270     // 270° 舵机最大角度
#define BSP_SERVO2_CENTER_ANGLE       135     // 270° 舵机中心角度

// PWM 信号参数
#define BSP_SERVO_MIN_PULSE_US        500     // 最小脉宽 (0°)
#define BSP_SERVO_MAX_PULSE_US        2500    // 最大脉宽 (180°/270°)
#define BSP_SERVO_PWM_FREQ_HZ         50      // PWM 频率 50Hz (20ms周期)

//=====================================================================================
// Buzzer PWM Configuration
//=====================================================================================
// 0: disabled until a dedicated BUZZER PWM instance is added in SysConfig and generated.
// 1: enable PWM buzzer output through the Buzzer driver.
#define BSP_USE_BUZZER_PWM            1

#define BSP_BUZZER_PWM_PERIOD_COUNTS  13000U
#define BSP_BUZZER_ON_COMPARE         390U
#define BSP_BUZZER_OFF_COMPARE        0U

#if BSP_USE_BUZZER_PWM
// SysConfig: BUZZER -> TIMG12_CCP1 on PB24.
#define BSP_BUZZER_TIMER_INST         BUZZER_INST
#define BSP_BUZZER_CC_INDEX           GPIO_BUZZER_C1_IDX
#endif

//=====================================================================================
// Key GPIO Input Configuration
//=====================================================================================
// 0: disabled until KEY_K1..KEY_K4 are added in SysConfig and generated.
// 1: K1-K4 key inputs can be read through the Key driver.
#define BSP_USE_KEY_INPUT             1

#if BSP_USE_KEY_INPUT
#define BSP_KEY_COUNT                 4

#define BSP_KEY_K1_PORT               KEY_K1_PORT
#define BSP_KEY_K1_PIN                KEY_K1_PIN_7_PIN
#define BSP_KEY_K2_PORT               KEY_K2_PORT
#define BSP_KEY_K2_PIN                KEY_K2_PIN_6_PIN
#define BSP_KEY_K3_PORT               KEY_K3_PORT
#define BSP_KEY_K3_PIN                KEY_K3_PIN_8_PIN
#define BSP_KEY_K4_PORT               KEY_K4_PORT
#define BSP_KEY_K4_PIN                KEY_K4_PIN_9_PIN

#define BSP_KEY_ACTIVE_HIGH           1
#endif


#endif // BSP_PORT_CONFIG_H
