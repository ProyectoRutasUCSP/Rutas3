#ifndef US100_H
#define US100_H
#include "stm32f4xx_hal.h"
#include <stdint.h>
HAL_StatusTypeDef US100_Init(void);
uint32_t US100_ReadMicroseconds(void);
#endif
