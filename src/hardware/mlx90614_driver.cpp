#include "hardware/mlx90614_driver.h"

#include <Arduino.h>
#include <Wire.h>
#include <cmath>

namespace uav_thermal {

Mlx90614Driver::Mlx90614Driver() : mlx_() {}

bool Mlx90614Driver::begin() {
    // USB bagliyken veya pil hattindan bagimsiz olarak I2C pinlerini acikca baslat.
    i2cReady_ = Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    if (!i2cReady_) {
        hardwareReady_ = false;
        Serial.println("[WARN] Wire.begin(6, 7) basarisiz oldu. Sistem kilitlenmeden mock modda devam edecek.");
        return false;
    }

    Wire.setClock(I2C_CLOCK_HZ);
    delay(20);

    const uint8_t foundDevices = scanI2CBus(true);
    if (foundDevices == 0) {
        hardwareReady_ = false;
        Serial.println("[WARN] I2C hattinda hic cihaz bulunamadi (SDA=GPIO6, SCL=GPIO7). Mock fallback hazir.");
        return false;
    }

    // Adafruit_MLX90614 baslatma denemesi
    if (!mlx_.begin(MLX90614_I2C_ADDR, &Wire)) {
        hardwareReady_ = false;
        Serial.println("[WARN] MLX90614 (0x5A) baslatilamadi. Sistem kilitlenmeden mock fallback ile devam edecek.");
        return false;
    }

    hardwareReady_ = true;
    Serial.println("[OK] GY-906 MLX90614 (tek nokta IR sensor) hazir. Adres: 0x5A, SDA=6, SCL=7");
    return true;
}

uint8_t Mlx90614Driver::scanI2CBus(bool printToSerial) {
    if (!i2cReady_) {
        if (printToSerial) {
            Serial.println("[WARN] I2C baslatilmadigi icin tarama yapilamadi.");
        }
        return 0;
    }

    uint8_t deviceCount = 0;
    bool mlxDetected = false;

    for (uint8_t addr = 0x08; addr <= 0x77; ++addr) {
        Wire.beginTransmission(addr);
        const uint8_t err = Wire.endTransmission();
        if (err == 0) {
            ++deviceCount;
            if (addr == MLX90614_I2C_ADDR) {
                mlxDetected = true;
            }
            if (printToSerial) {
                Serial.print("[OK] I2C cihaz bulundu: 0x");
                if (addr < 16) {
                    Serial.print('0');
                }
                Serial.println(addr, HEX);
            }
        }
    }

    if (printToSerial) {
        if (mlxDetected) {
            Serial.println("[OK] MLX90614 adresi (0x5A) I2C hattinda dogrulandi.");
        } else {
            Serial.println("[WARN] MLX90614 adresi (0x5A) I2C taramasinda gorulmedi.");
        }
    }
    return deviceCount;
}

void Mlx90614Driver::setMockMode(bool enabled) {
    mockEnabled_ = enabled;
    if (mockEnabled_) {
        Serial.println("[MOCK] Zorunlu mock sensor modu ACIK.");
    } else {
        Serial.println("[OK] Zorunlu mock sensor modu KAPALI (gercek sensor oncelikli).");
    }
}

bool Mlx90614Driver::isTemperatureSane(float valueC) const {
    if (!std::isfinite(valueC)) {
        return false;
    }
    return (valueC >= TEMP_MIN_VALID_C) && (valueC <= TEMP_MAX_VALID_C);
}

ThermalReading Mlx90614Driver::generateMockReading(const char* reason) {
    ThermalReading reading;
    const uint32_t nowMs = millis();
    const float phase = static_cast<float>(nowMs % 60000UL) / 60000.0f * 6.2831853f;

    // Gercekci IHA ortam/nesne sicaklik salinimi (sentetik tek nokta)
    reading.ambientC = 24.5f + 0.8f * std::sin(phase);
    reading.objectC = 34.0f + 4.5f * std::sin(phase * 2.0f) + 1.2f * std::cos(phase * 3.0f);
    reading.valid = true;
    reading.isMock = true;
    reading.timestampMs = nowMs;
    reading.statusTag = "[MOCK]";
    reading.note = reason;

    ++fallbackCount_;
    return reading;
}

ThermalReading Mlx90614Driver::readTemperature() {
    ++readCount_;

    if (mockEnabled_) {
        return generateMockReading("Kullanici mock modu aktif (sentetik tek nokta)");
    }

    if (!hardwareReady_) {
        return generateMockReading("MLX90614 hazir degil, otomatik mock fallback");
    }

    const float ambient = mlx_.readAmbientTempC();
    const float object = mlx_.readObjectTempC();

    if (!isTemperatureSane(ambient) || !isTemperatureSane(object)) {
        return generateMockReading("Gecersiz okuma (NaN/Inf/aralik disi), mock fallback");
    }

    ThermalReading reading;
    reading.ambientC = ambient;
    reading.objectC = object;
    reading.valid = true;
    reading.isMock = false;
    reading.timestampMs = millis();

    if (object >= TEMP_CRIT_OBJECT_C) {
        reading.statusTag = "[WARN]";
        reading.note = "Gercek MLX90614 (tek nokta) - KRITIK sicaklik esigi asildi";
    } else if (object >= TEMP_WARN_OBJECT_C) {
        reading.statusTag = "[WARN]";
        reading.note = "Gercek MLX90614 (tek nokta) - Uyari esigi asildi";
    } else {
        reading.statusTag = "[OK]";
        reading.note = "Gercek MLX90614 (tek nokta) normal okuma";
    }

    return reading;
}

}  // namespace uav_thermal
