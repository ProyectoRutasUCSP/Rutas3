
#ifndef ADC_POT_H
#define ADC_POT_H
#include "stm32f4xx_hal.h"
#include <stdint.h>
HAL_StatusTypeDef Pot_Init(void);
uint16_t Pot_Read(void);
#endif
