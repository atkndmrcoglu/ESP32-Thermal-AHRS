#ifndef ESP32_COMPAT_FREERTOS_SEMPHR_H
#define ESP32_COMPAT_FREERTOS_SEMPHR_H

#include "FreeRTOS.h"

typedef void* SemaphoreHandle_t;

static inline SemaphoreHandle_t xSemaphoreCreateMutex() {
    static int dummy = 1;
    return (SemaphoreHandle_t)&dummy;
}

static inline BaseType_t xSemaphoreTake(SemaphoreHandle_t xSemaphore, TickType_t xBlockTime) {
    (void)xSemaphore; (void)xBlockTime;
    return pdTRUE;
}

static inline BaseType_t xSemaphoreGive(SemaphoreHandle_t xSemaphore) {
    (void)xSemaphore;
    return pdTRUE;
}

#endif // ESP32_COMPAT_FREERTOS_SEMPHR_H
