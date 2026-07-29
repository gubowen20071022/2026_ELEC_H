# Four-Key GPIO Input Migration Report

## Source Feature

- Source document: `modeule_extract_from_others/feature_extraction_key.md`
- Behavior migrated in this target: poll four key inputs: K1 on PA2, K2 on PB19, K3 on PB20, K4 on PA23.
- Behavior intentionally removed: PB2 LED output control, per target project requirement.
- Runtime interrupts: none. The source SysConfig enabled rising-edge status for PA18, but the application used polling only.

## Target Mapping

| Source | Target | Notes |
| --- | --- | --- |
| `KEY` / PA18 input | K1 / PA2, K2 / PB19, K3 / PB20, K4 / PA23 | SysConfig-managed GPIO inputs with pulldown |
| `LED1` / PB2 output | Not migrated | LED control was removed |
| `DL_GPIO_readPins()` in `main()` | `Key_IsPressed()` / `Key_ReadMask()` | Available to application code when enabled |

## Code Added

- `BSP/Drivers/Key/key.h`
- `BSP/Drivers/Key/key.c`
- `BSP/Port/MSPM0/bsp_port_key.h`
- `BSP/Port/MSPM0/bsp_port_key.c`

## Manual SysConfig Change Request

Apply these changes in `empty.syscfg` through SysConfig/CCS and regenerate the generated files manually:

1. Add GPIO instance `KEY_K1`, configure it on `PORTA`, pin `PA2`.
2. Add GPIO instance `KEY_K2`, configure it on `PORTB`, pin `PB19`.
3. Add GPIO instance `KEY_K3`, configure it on `PORTB`, pin `PB20`.
4. Add GPIO instance `KEY_K4`, configure it on `PORTA`, pin `PA23`.
5. Set all four pins to input.
6. Set all four pins to internal pulldown for active-high keys. If the hardware is wired active-low, use pullup and set `BSP_KEY_ACTIVE_HIGH` to `0`.
7. Keep input inversion disabled.
8. Hysteresis may stay disabled to match the source, or be enabled if the physical buttons are noisy.
9. Do not enable NVIC handling for this feature. Runtime behavior is polling.

Expected generated identifiers:

- `KEY_K1_PORT`
- `KEY_K1_PIN_7_PIN`
- `KEY_K2_PORT`
- `KEY_K2_PIN_6_PIN`
- `KEY_K3_PORT`
- `KEY_K3_PIN_8_PIN`
- `KEY_K4_PORT`
- `KEY_K4_PIN_9_PIN`

After regeneration, keep `BSP_USE_KEY_INPUT` set to `1` in `BSP/Port/MSPM0/bsp_port_config.h`.

## Verification

- Build with `BSP_USE_KEY_INPUT == 1` after manual SysConfig generation.
- Hardware test: `Key_IsPressed(KEY_ID_K1)` through `Key_IsPressed(KEY_ID_K4)` return false when the corresponding input is low and true when it is high.
- `Key_ReadMask()` bit mapping: bit0=K1, bit1=K2, bit2=K3, bit3=K4.
- Check that PA2, PB19, PB20, and PA23 do not conflict with existing UART, I2C, grayscale, ultrasonic, servo, SWD, or DMA resources.
