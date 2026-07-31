#include "key.h"

#include "../../Port/MSPM0/bsp_port_key.h"

void Key_Init(void)
{
    bsp_port_key_init();
}

bool Key_IsPressed(KeyId_t key)
{
    return bsp_port_key_is_pressed((unsigned int)key);
}
