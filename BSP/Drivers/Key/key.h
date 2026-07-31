#ifndef KEY_H
#define KEY_H

#include <stdbool.h>

typedef enum {
    KEY_ID_K1 = 0,
    KEY_ID_COUNT = 1
} KeyId_t;

void Key_Init(void);
bool Key_IsPressed(KeyId_t key);

#endif
