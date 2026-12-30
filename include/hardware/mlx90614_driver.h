#pragma once

#include <cstdint>
#include <Adafruit_MLX90614.h>
#include "config/pins_and_constants.h"

namespace uav_thermal {

struct ThermalReading {
    float ambientC = 0.0f;
    float objectC = 0.0f;
    bool valid = false;
    bool isMock = false;
    uint32_t timestampMs = 0;
    const char* statusTag = "[WARN]";
    const char* note = "Henuz okuma yapilmadi";
};

class Mlx90614Driver {
public:
    Mlx90614Driver();

    // I2C (GPIO 6/7) ve MLX90614 baslatir; basarisiz olursa sistemi kilitlemez.
    bool begin();

    // I2C hattini tarar, bulunan cihaz sayisini doner ve MLX90614 varligini gunceller.
    uint8_t scanI2CBus(bool printToSerial = true);

    // Guvenli okuma: gercek sensor -> NaN/Inf/aralik kontrolu -> gerekirse mock fallback.
    ThermalReading readTemperature();

    void setMockMode(bool enabled);
    bool isMockMode() const { return mockEnabled_; }
    bool isHardwareReady() const { return hardwareReady_; }
    bool isI2CReady() const { return i2cReady_; }
    uint32_t getReadCount() const { return readCount_; }
    uint32_t getFallbackCount() const { return fallbackCount_; }

private:
    bool isTemperatureSane(float valueC) const;
    ThermalReading generateMockReading(const char* reason);

    Adafruit_MLX90614 mlx_;
    bool i2cReady_ = false;
    bool hardwareReady_ = false;
    bool mockEnabled_ = (MOCK_SENSOR != 0);
    uint32_t readCount_ = 0;
    uint32_t fallbackCount_ = 0;
};

}  // namespace uav_thermal
