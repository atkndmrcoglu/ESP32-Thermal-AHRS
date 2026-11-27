#ifndef ESP32_COMPAT_FREERTOS_QUEUE_H
#define ESP32_COMPAT_FREERTOS_QUEUE_H

#include "FreeRTOS.h"

typedef void* QueueHandle_t;

static inline QueueHandle_t xQueueCreate(UBaseType_t uxQueueLength, UBaseType_t uxItemSize) {
    (void)uxQueueLength; (void)uxItemSize;
    static int dummy = 1;
    return (QueueHandle_t)&dummy;
}

static inline BaseType_t xQueueSend(QueueHandle_t xQueue, const void* pvItemToQueue, TickType_t xTicksToWait) {
    (void)xQueue; (void)pvItemToQueue; (void)xTicksToWait;
    return pdTRUE;
}

static inline BaseType_t xQueueReceive(QueueHandle_t xQueue, void* pvBuffer, TickType_t xTicksToWait) {
    (void)xQueue; (void)pvBuffer; (void)xTicksToWait;
    return pdTRUE;
}

#endif // ESP32_COMPAT_FREERTOS_QUEUE_H
