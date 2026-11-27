#ifndef ESP32_COMPAT_ESP_CPU_H
#define ESP32_COMPAT_ESP_CPU_H

#include <cstdint>

static inline uint32_t esp_cpu_get_cycle_count() {
    return 0;
}

#endif // ESP32_COMPAT_ESP_CPU_H
