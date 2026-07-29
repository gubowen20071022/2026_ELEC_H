#ifndef KEY_H
#define KEY_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    KEY_ID_K1 = 0,
    KEY_ID_K2,
    KEY_ID_K3,
    KEY_ID_K4,
    KEY_ID_COUNT
} KeyId_t;

void Key_Init(void);
void Key_EnableIrq(void);
bool Key_IsPressed(KeyId_t key);
uint8_t Key_ReadMask(void);
uint8_t Key_TakeEventMask(void);

#endif // KEY_H
