#ifndef ESP32_COMPAT_FREERTOS_TASK_H
#define ESP32_COMPAT_FREERTOS_TASK_H

#include "FreeRTOS.h"

typedef void (*TaskFunction_t)(void*);
typedef void* TaskHandle_t;

static inline TickType_t xTaskGetTickCount() { return 0; }
static inline void vTaskDelay(const TickType_t xTicksToDelay) {
    (void)xTicksToDelay;
}
static inline void vTaskDelayUntil(TickType_t* prev, const TickType_t inc) {
    (void)prev; (void)inc;
}
static inline BaseType_t xTaskCreatePinnedToCore(
    TaskFunction_t pxTaskCode,
    const char* pcName,
    const uint32_t usStackDepth,
    void* pvParameters,
    UBaseType_t uxPriority,
    TaskHandle_t* pxCreatedTask,
    const BaseType_t xCoreID) {
    (void)pxTaskCode; (void)pcName; (void)usStackDepth; (void)pvParameters;
    (void)uxPriority; (void)pxCreatedTask; (void)xCoreID;
    return pdTRUE;
}

#endif // ESP32_COMPAT_FREERTOS_TASK_H
