#pragma once
#include "freertos/FreeRTOS.h"
struct HostSemaphore {};
typedef HostSemaphore *SemaphoreHandle_t;
inline SemaphoreHandle_t xSemaphoreCreateMutex() { return new HostSemaphore; }
inline BaseType_t xSemaphoreTake(SemaphoreHandle_t, TickType_t) { return pdTRUE; }
inline BaseType_t xSemaphoreGive(SemaphoreHandle_t) { return pdTRUE; }
inline void vSemaphoreDelete(SemaphoreHandle_t handle) { delete handle; }
