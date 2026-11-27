#ifndef ESP32_COMPAT_ESP_SYSTEM_H
#define ESP32_COMPAT_ESP_SYSTEM_H

#include <cstdint>

static inline uint32_t esp_get_minimum_free_heap_size() {
    return 240000;
}

#endif // ESP32_COMPAT_ESP_SYSTEM_H
