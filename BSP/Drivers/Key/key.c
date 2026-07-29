#include "key.h"
#include "bsp_port_key.h"

void Key_Init(void)
{
    bsp_port_key_init();
}

void Key_EnableIrq(void)
{
    bsp_port_key_enable_irq();
}

bool Key_IsPressed(KeyId_t key)
{
    return bsp_port_key_is_pressed((uint8_t)key);
}

uint8_t Key_ReadMask(void)
{
    return bsp_port_key_read_mask();
}

uint8_t Key_TakeEventMask(void)
{
    return bsp_port_key_take_event_mask();
}
