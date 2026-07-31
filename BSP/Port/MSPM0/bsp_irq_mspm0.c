#include "bsp_port_config.h"
#include "bsp_port_encoder_sample_timer.h"
#include "bsp_port_openmv_uart.h"
#include "bsp_port_stepper42.h"
#include "bsp_port_stepper_encoder.h"
#include "bsp_port_time.h"

#include "../../Drivers/Stepper42/stepper42.h"
#include "../../Drivers/StepperEncoder/stepper_encoder.h"
#include "../../Drivers/WheelEncoder/wheel_encoder.h"

void SysTick_Handler(void)
{
    bsp_port_time_systick_irq_handler();
}

#if BSP_USE_STEPPER42
void BSP_STEPPER42_PWM_IRQHandler(void)
{
    if (bsp_port_stepper42_take_pulse_irq()) {
        Stepper42_PulseIRQHandler();
    }
}
#endif

#if BSP_USE_STEPPER_ENCODER_QEI
void BSP_STEPPER_ENCODER_PWM_IRQHandler(void)
{
    StepperEncoder_PwmIRQHandler();
}
#endif

void UART_3_INST_IRQHandler(void)
{
    if (DL_UART_getPendingInterrupt(BSP_OPENMV_UART_INST) ==
        DL_UART_IIDX_RX) {
        uint8_t rx_byte =
            DL_UART_Main_receiveData(BSP_OPENMV_UART_INST);
        bsp_port_openmv_rx_feed(rx_byte);
    }
}

void GROUP1_IRQHandler(void)
{
    (void)DL_Interrupt_getPendingGroup(DL_INTERRUPT_GROUP_1);
    WheelEncoder_IRQHandler();
#if BSP_USE_STEPPER_ENCODER_QEI
    StepperEncoder_ZIRQHandler();
#endif
}

void ENCODER_SAMPLE_TIMER_INST_IRQHandler(void)
{
    bsp_port_encoder_sample_timer_irq_handler();
}
