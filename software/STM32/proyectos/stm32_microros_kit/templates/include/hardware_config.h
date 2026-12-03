#pragma once
#include <Arduino.h>
// Mapa de conexiones previamente aprobado; no representa una prueba eléctrica.
static const PinName US_TRIG[4] = {PC_0,PC_2,PC_4,PB_0};
static const PinName US_ECHO[4] = {PC_1,PC_3,PC_5,PB_1};
static const PinName M_PWM[2] = {PA_6,PA_7};
static const PinName M_ENABLE[2] = {PD_4,PD_5};
static const PinName M_DIR[2] = {PD_6,PD_7};
static constexpr uint8_t MUX_ADDR=0x70;
static constexpr uint8_t SHARP_ADDR=0x40;
static constexpr uint8_t VL_ADDR=0x29;
static constexpr uint32_t MOTOR_WATCHDOG_MS=500;
