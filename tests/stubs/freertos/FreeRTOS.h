// Minimal FreeRTOS stand-in so DiceModel can be compiled in host tests.
#pragma once
#include <cstdint>
typedef uint32_t TickType_t;
typedef int BaseType_t;
#define pdTRUE 1
#define pdFALSE 0
#define portMAX_DELAY 0xffffffffU
