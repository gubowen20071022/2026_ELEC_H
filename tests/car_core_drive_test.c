#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#include "BSP/Portable/CarCore/car_core.h"

static bool g_chassis_init_ok;
static bool g_chassis_armed;
static bool g_line_ok;
static uint32_t g_line_calls;
static uint32_t g_stop_calls;

int g_line_speed = 300;
int g_debug_err;
int g_debug_pid_out;
volatile int openmv_distance;

void USART_Init(void) {}
void bsp_port_time_init(void) {}
bool ChassisDrive_Init(void) { return g_chassis_init_ok; }
bool ChassisDrive_SetArmed(bool armed)
{
    g_chassis_armed = armed;
    return true;
}
void ChassisDrive_Stop(void) { g_stop_calls++; }
void bsp_port_openmv_uart_init(void) {}
void OLED_Init(void) {}
void OLED_CLS(void) {}
void OLED_ShowStr(unsigned char x, unsigned char y, unsigned char ch[],
                  unsigned char text_size)
{
    (void)x;
    (void)y;
    (void)ch;
    (void)text_size;
}
void Servo_Init(void) {}
int Attitude_Init(void) { return 0; }
void Attitude_Task(void) {}
void Buzzer_Init(void) {}
bool MosfetDriver_Init(void) { return true; }
void Key_Init(void) {}
void Key_EnableIrq(void) {}
uint8_t LapSelector_SelectByKey1(uint32_t window_ms)
{
    (void)window_ms;
    return 3U;
}
void delay_ms(unsigned long ms) { (void)ms; }
void Grayscale_Sensor_Read_All(uint16_t *values)
{
    uint8_t index;

    for (index = 0U; index < 8U; index++) {
        values[index] = 1U;
    }
}
bool LineWalking(uint16_t *sensor_data)
{
    (void)sensor_data;
    g_line_calls++;
    return g_line_ok;
}

static void test_normal_run_and_fault_latch(void)
{
    g_chassis_init_ok = true;
    g_chassis_armed = false;
    g_line_ok = true;
    g_line_calls = 0U;
    g_stop_calls = 0U;

    car_system_init();
    assert(g_chassis_armed);
    assert(car_system_get_target_laps() == 3U);
    car_system_loop();
    assert(g_line_calls == 1U);

    g_line_ok = false;
    car_system_loop();
    assert(g_line_calls == 2U);
    assert(!g_chassis_armed);
    assert(g_stop_calls == 1U);

    g_line_ok = true;
    car_system_loop();
    assert(g_line_calls == 2U);
}

static void test_initialization_failure(void)
{
    g_chassis_init_ok = false;
    g_chassis_armed = false;
    g_line_calls = 0U;
    g_stop_calls = 0U;

    car_system_init();
    assert(!g_chassis_armed);
    assert(g_stop_calls == 1U);
    car_system_loop();
    assert(g_line_calls == 0U);
}

int main(void)
{
    test_normal_run_and_fault_latch();
    test_initialization_failure();
    return 0;
}
