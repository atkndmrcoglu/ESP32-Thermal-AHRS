#ifndef ESP32_COMPAT_FREERTOS_H
#define ESP32_COMPAT_FREERTOS_H

#include <cstdint>
#include <cstddef>

typedef uint32_t TickType_t;
typedef int32_t  BaseType_t;
typedef uint32_t UBaseType_t;

#define pdTRUE  1
#define pdFALSE 0
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
#define portMAX_DELAY (0xFFFFFFFFUL)

#endif // ESP32_COMPAT_FREERTOS_H
