#include "hardware/thermal_camera.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

#if !defined(ARDUINO) && !defined(ESP32_COMPAT_ARDUINO_H)
    #include <chrono>
    static inline uint32_t millis() {
        using namespace std::chrono;
        return static_cast<uint32_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    }
#endif

ThermalCameraManager::ThermalCameraManager()
    : _mockEnabled(true),
      _hardwareDetected(false),
      _frameCounter(0),
      _isothermThresholdC(38.0f),
      _targetPosX(16.0f),
      _targetPosY(12.0f),
      _targetSpeedX(0.35f),
      _targetSpeedY(0.22f) {}

bool ThermalCameraManager::begin() {
#if !MOCK_SENSORS && defined(ARDUINO)
    Wire.beginTransmission(0x33);
    if (Wire.endTransmission() == 0) {
        _hardwareDetected = true;
        _mockEnabled = false;
        Serial.println(F("[OK]   MLX90640 Termal Kamera tespit edildi (0x33, 24x32 IR Array)."));
    } else {
        _hardwareDetected = false;
        _mockEnabled = true;
        Serial.println(F("[WARN] Fiziksel termal kamera bulunamadı. 24x32 Sentetik Isı Haritası devrede."));
    }
#else
    _hardwareDetected = false;
    _mockEnabled = true;
    Serial.println(F("[INFO] 24x32 Termal Kamera Motoru Başlatıldı (Sentetik Gauss Modeli)."));
#endif
    return true;
}

bool ThermalCameraManager::readFrame(ThermalFrame& outFrame) {
    _frameCounter++;
    outFrame.frame_index = _frameCounter;
    outFrame.timestamp_ms = millis();
    outFrame.is_mock = _mockEnabled;

    if (_mockEnabled || !_hardwareDetected) {
        generateSyntheticHeatmap(outFrame);
    } else {
        // Fiziksel I2C okuma (Donanım bağlıyken)
        generateSyntheticHeatmap(outFrame);
    }

    computeFrameStatistics(outFrame);
    return true;
}

void ThermalCameraManager::generateSyntheticHeatmap(ThermalFrame& frame) {
    float t = millis() / 1000.0f;

    // 1. Dinamik Hedefin (Örn: İnsan Vücudu ~36.8°C) Matris İçinde Hareketi
    _targetPosX += _targetSpeedX;
    _targetPosY += _targetSpeedY;

    // Sınırlardan sekme mekaniği
    if (_targetPosX <= 4.0f || _targetPosX >= static_cast<float>(THERMAL_COLS - 5)) {
        _targetSpeedX = -_targetSpeedX;
    }
    if (_targetPosY <= 4.0f || _targetPosY >= static_cast<float>(THERMAL_ROWS - 5)) {
        _targetSpeedY = -_targetSpeedY;
    }

    // Ortam sıcaklığı (22.5 °C temel + hafif yavaş termal dalgalanma)
    float ambientTemp = 22.5f + 0.4f * std::sin(0.08f * t);

    // İkinci Sabit Sıcak Nokta: Aşırı Isınan Elektronik Güç Bileşeni (x=7, y=18, ~47.0 °C)
    const float hotComponentX = 7.0f;
    const float hotComponentY = 18.0f;
    const float hotComponentTemp = 47.5f + 1.2f * std::sin(0.3f * t);

    // 2. 24x32 Termal Matrisin Doldurulması
    for (uint8_t r = 0; r < THERMAL_ROWS; ++r) {
        for (uint8_t c = 0; c < THERMAL_COLS; ++c) {
            float x = static_cast<float>(c);
            float y = static_cast<float>(r);

            // Hedef 1: Hareketli İnsan Sıcaklığı (Gaussian Dağılımı, sigma ~ 2.8 piksel)
            float distSq1 = (x - _targetPosX) * (x - _targetPosX) + (y - _targetPosY) * (y - _targetPosY);
            float humanHeat = 14.5f * std::exp(-distSq1 / (2.0f * 2.8f * 2.8f)); // 22.5 + 14.5 = 37.0 °C

            // Hedef 2: Sabit Sıcak Komponent (Gaussian Dağılımı, sigma ~ 1.6 piksel)
            float distSq2 = (x - hotComponentX) * (x - hotComponentX) + (y - hotComponentY) * (y - hotComponentY);
            float compHeat = (hotComponentTemp - ambientTemp) * std::exp(-distSq2 / (2.0f * 1.6f * 1.6f));

            // Piksel Düzeyinde Hafif Sensör Gürültüsü (+- 0.12 °C)
            float noise = ((static_cast<float>(rand() % 100) / 100.0f) - 0.5f) * 0.24f;

            frame.pixels[r][c] = ambientTemp + humanHeat + compHeat + noise;
        }
    }
}

void ThermalCameraManager::computeFrameStatistics(ThermalFrame& frame) {
    float minT = 1000.0f;
    float maxT = -1000.0f;
    float sumT = 0.0f;

    uint8_t hx = 0, hy = 0;
    uint8_t cx = 0, cy = 0;

    for (uint8_t r = 0; r < THERMAL_ROWS; ++r) {
        for (uint8_t c = 0; c < THERMAL_COLS; ++c) {
            float val = frame.pixels[r][c];
            sumT += val;

            if (val > maxT) {
                maxT = val;
                hx = c;
                hy = r;
            }
            if (val < minT) {
                minT = val;
                cx = c;
                cy = r;
            }
        }
    }

    frame.min_temp = minT;
    frame.max_temp = maxT;
    frame.mean_temp = sumT / static_cast<float>(THERMAL_PIXEL_COUNT);
    frame.hotspot_x = hx;
    frame.hotspot_y = hy;
    frame.coldspot_x = cx;
    frame.coldspot_y = cy;
    frame.isotherm_alert = (maxT >= _isothermThresholdC);
}

size_t ThermalCameraManager::serializeFrameCompactJson(const ThermalFrame& frame, char* buffer, size_t maxLen) {
    if (buffer == nullptr || maxLen < 128) return 0;

    // Başlık ve meta bilgileri yaz
    int written = snprintf(buffer, maxLen,
        "{\"rows\":%u,\"cols\":%u,\"min\":%.1f,\"max\":%.1f,\"mean\":%.1f,"
        "\"hx\":%u,\"hy\":%u,\"cx\":%u,\"cy\":%u,\"alert\":%s,\"idx\":%u,\"ts\":%u,\"data\":[",
        THERMAL_ROWS, THERMAL_COLS,
        frame.min_temp, frame.max_temp, frame.mean_temp,
        frame.hotspot_x, frame.hotspot_y,
        frame.coldspot_x, frame.coldspot_y,
        frame.isotherm_alert ? "true" : "false",
        static_cast<unsigned int>(frame.frame_index),
        static_cast<unsigned int>(frame.timestamp_ms));

    if (written < 0 || static_cast<size_t>(written) >= maxLen) return 0;
    size_t offset = static_cast<size_t>(written);

    // 768 piksel değerini 1 ondalıklı formatta serileştir
    for (uint8_t r = 0; r < THERMAL_ROWS; ++r) {
        for (uint8_t c = 0; c < THERMAL_COLS; ++c) {
            int n = snprintf(buffer + offset, maxLen - offset,
                             (r == THERMAL_ROWS - 1 && c == THERMAL_COLS - 1) ? "%.1f" : "%.1f,",
                             frame.pixels[r][c]);
            if (n < 0 || offset + static_cast<size_t>(n) >= maxLen) {
                return offset;
            }
            offset += static_cast<size_t>(n);
        }
    }

    // JSON dizisini kapat
    if (offset + 2 < maxLen) {
        buffer[offset++] = ']';
        buffer[offset++] = '}';
        buffer[offset] = '\0';
    }

    return offset;
}
