#include "ti_msp_dl_config.h"

#include "BSP/Portable/RaceController/race_controller.h"

int main(void)
{
    SYSCFG_DL_init();
    RaceController_Init();

    for (;;) {
        RaceController_Loop();
        __WFI();
    }
}
