#ifndef THERMAL_CAMERA_H
#define THERMAL_CAMERA_H

#if defined(ARDUINO)
    #include <Arduino.h>
    #include <Wire.h>
#else
    #include "esp32_compat/Arduino.h"
#endif

#include "config/pins_and_constants.h"

/**
 * @file thermal_camera.h
 * @brief MLX90640 / AMG8833 Uyumlu Kızılötesi (IR) Termal Kamera ve Isı Haritası Motoru
 * 
 * 24x32 (768 Piksel) çözünürlüğünde termal matris okuma, Gaussian uzaysal ısı dağılımı
 * ile insan/makine simülasyonu, en sıcak (hotspot) ve en soğuk (coldspot) koordinat takibi,
 * izoterm eşik alarmı ve web/mobil JSON serileştirmesini yönetir.
 */

constexpr uint8_t THERMAL_ROWS = 24;
constexpr uint8_t THERMAL_COLS = 32;
constexpr size_t  THERMAL_PIXEL_COUNT = THERMAL_ROWS * THERMAL_COLS; // 768 Piksel

// Termal Kare Veri Yapısı
struct ThermalFrame {
    float pixels[THERMAL_ROWS][THERMAL_COLS]; // [°C] Kalibre edilmiş sıcaklık matrisi
    float min_temp;                            // En düşük sıcaklık (°C)
    float max_temp;                            // En yüksek sıcaklık (°C)
    float mean_temp;                           // Ortalama sahne sıcaklığı (°C)
    uint8_t hotspot_x;                         // En sıcak piksel sütun indisi (0-31)
    uint8_t hotspot_y;                         // En sıcak piksel satır indisi (0-23)
    uint8_t coldspot_x;                        // En soğuk piksel sütun indisi (0-31)
    uint8_t coldspot_y;                        // En soğuk piksel satır indisi (0-23)
    bool isotherm_alert;                       // Eşik üzeri sıcaklık alarmı (Yangın / Aşırı Isınma)
    uint32_t frame_index;                      // Kare sayacı
    uint32_t timestamp_ms;                     // Zaman damgası
    bool is_mock;                              // Veri kaynağı
};

class ThermalCameraManager {
public:
    ThermalCameraManager();
    ~ThermalCameraManager() = default;

    /**
     * @brief Termal kamera donanımını başlatır veya Mock moduna geçer
     */
    bool begin();

    /**
     * @brief Güncel termal matrisi okur ve istatistiklerini hesaplar
     */
    bool readFrame(ThermalFrame& outFrame);

    /**
     * @brief Mock modunu değiştirir
     */
    void setMockMode(bool enable) { _mockEnabled = enable; }
    bool isMockMode() const { return _mockEnabled; }

    /**
     * @brief İzoterm alarm eşiğini belirler (Varsayılan: 38.0 °C)
     */
    void setIsothermThreshold(float thresholdC) { _isothermThresholdC = thresholdC; }
    float getIsothermThreshold() const { return _isothermThresholdC; }

    /**
     * @brief Web ve mobil istemciler için optimize edilmiş kompakt JSON üretir
     * @param frame İşlenmiş termal kare
     * @param buffer Çıktının yazılacağı bellek alanı
     * @param maxLen Bellek kapasitesi
     * @return Yazılan karakter sayısı
     */
    size_t serializeFrameCompactJson(const ThermalFrame& frame, char* buffer, size_t maxLen);

private:
    bool _mockEnabled;
    bool _hardwareDetected;
    uint32_t _frameCounter;
    float _isothermThresholdC;

    // Dinamik hedef simülasyon değişkenleri
    float _targetPosX;
    float _targetPosY;
    float _targetSpeedX;
    float _targetSpeedY;

    void generateSyntheticHeatmap(ThermalFrame& frame);
    void computeFrameStatistics(ThermalFrame& frame);
};

#endif // THERMAL_CAMERA_H
