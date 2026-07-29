#include "car_core.h"
#include "ti_msp_dl_config.h"
#include "../../Port/MSPM0/delay.h"
#include "../../Port/MSPM0/usart.h"
#include "../../Drivers/GrayscaleSensor/grayscale_sensor.h"
#include "../../Drivers/OLED_SSD1306/OLED.h"
#include "../../Drivers/MosfetDriver/mosfet_driver.h"
#include "../ChassisDrive/chassis_drive.h"
#include "../LineTracker/app_irtracking.h"
#include "../OpenMV/bsp_openmv_usart.h"
#include "../../Port/MSPM0/bsp_port_openmv_uart.h"
#include "../../Port/MSPM0/bsp_port_config.h"
#include "../../Port/MSPM0/bsp_port_time.h"
#include "../Attitude/attitude.h"
#include <stdio.h>
#include "BSP/Drivers/Servo/servo.h"

#if BSP_USE_KEY_INPUT
#include "../../Drivers/Key/key.h"
#include "../LapSelector/lap_selector.h"
#endif

#if BSP_USE_BUZZER_PWM
#include "../../Drivers/Buzzer/buzzer.h"
#endif
#define OLED_DISPLAY_EVERY 500     // OLED刷新间隔（主循环轮数）
#define LAP_SELECT_WINDOW_MS 3000U // 启动时K1计圈窗口

// 全局数据
static uint16_t g_sensor_data[GRAYSCALE_SENSOR_CHANNELS];
static int oled_tick = 0;
static uint8_t g_target_laps = 1U;
static bool g_drive_ready;

void car_system_init(void)
{
    // 调试串口初始化（内部调用SYSCFG_DL_init()）
    USART_Init();
    bsp_port_time_init();
    printf("please wait...\r\n");

  
    printf("=== Test Complete ===\n\n");

    g_drive_ready = ChassisDrive_Init() && ChassisDrive_SetArmed(true);
    if (!g_drive_ready) {
        ChassisDrive_Stop();
        printf("Chassis drive initialization failed\r\n");
    }

    // 初始化OpenMV UART（使能中断）
    bsp_port_openmv_uart_init();

    // OLED初始化
    OLED_Init();
    OLED_CLS();
    //servo 初始化
    Servo_Init();

#if BSP_USE_MPU6050
    {
        int attitude_status = Attitude_Init();
        printf("MPU6050 DMP init: %d\r\n", attitude_status);
    }
#endif

#if BSP_USE_BUZZER_PWM
    Buzzer_Init();
    printf("Buzzer PWM initialized\r\n");
#endif

    /* Keep the external load disabled until an explicit application command. */
    (void)MosfetDriver_Init();
    printf("MOSFET driver initialized: OFF\r\n");

#if BSP_USE_KEY_INPUT
    Key_Init();
    Key_EnableIrq();
    printf("Key input initialized\r\n");

    OLED_ShowStr(0, 0, (unsigned char *)"Press K1", 2);
    OLED_ShowStr(0, 2, (unsigned char *)"Set Laps", 2);
    printf("Press K1 within %u ms to select target laps\r\n",
           (unsigned int)LAP_SELECT_WINDOW_MS);
    g_target_laps = LapSelector_SelectByKey1(LAP_SELECT_WINDOW_MS);
    printf("Target laps: %u\r\n", (unsigned int)g_target_laps);
#endif

    OLED_ShowStr(0, 0, (unsigned char *)"8WayTrack", 2);

    delay_ms(500);

    printf("Line Tracking Mode\r\n");

    printf("Initialization Succeed\r\n");
}

uint8_t car_system_get_target_laps(void)
{
    return g_target_laps;
}

void car_system_loop(void)
{
#if BSP_USE_MPU6050
    Attitude_Task();
#endif
    //===================================================================================
    // 循迹模式
    //===================================================================================

    // 读取灰度传感器
    Grayscale_Sensor_Read_All(g_sensor_data);

    // 巡线控制
    if (g_drive_ready && !LineWalking(g_sensor_data)) {
        ChassisDrive_Stop();
        (void)ChassisDrive_SetArmed(false);
        g_drive_ready = false;
        printf("Chassis drive command failed\r\n");
    }

    // OLED刷新
    if (++oled_tick >= OLED_DISPLAY_EVERY) {
        oled_tick = 0;

        char buf[48];

        // 第2行：8路传感器原始读数（用0/1表示黑白）
        (void)snprintf(buf, sizeof(buf), "%u%u%u%u%u%u%u%u",
                       (unsigned int)(g_sensor_data[0] != 0U),
                       (unsigned int)(g_sensor_data[1] != 0U),
                       (unsigned int)(g_sensor_data[2] != 0U),
                       (unsigned int)(g_sensor_data[3] != 0U),
                       (unsigned int)(g_sensor_data[4] != 0U),
                       (unsigned int)(g_sensor_data[5] != 0U),
                       (unsigned int)(g_sensor_data[6] != 0U),
                       (unsigned int)(g_sensor_data[7] != 0U));
        OLED_ShowStr(0, 2, (unsigned char *)buf, 2);

        // 第3行：err值和PID输出
        (void)snprintf(buf, sizeof(buf), "E:%3d P:%5d",
                       g_debug_err, g_debug_pid_out);
        OLED_ShowStr(0, 3, (unsigned char *)buf, 1);

        // 第6行：固定基础速度 + OpenMV距离（仅显示，不参与控制）
        (void)snprintf(buf, sizeof(buf), "S:%d D:%dcm",
                       g_line_speed, openmv_distance);
        OLED_ShowStr(0, 6, (unsigned char *)buf, 1);
    }
}
