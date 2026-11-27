#ifndef BLE_TELEMETRY_H
#define BLE_TELEMETRY_H

#include <cstdint>
#include <cstddef>
#include "config/pins_and_constants.h"
#include "core/state_estimator.h"
#include "hardware/thermal_camera.h"

/**
 * @file ble_telemetry.h
 * @brief ESP32-C6 Bluetooth 5.0 Low Energy (BLE) Telemetri ve Komut Arayüzü
 * 
 * Bu sınıf; Wi-Fi SoftAP ve HTTP Web Sunucusuna ek olarak kablosuz Bluetooth LE
 * üzerinden canlı oryantasyon (Roll, Pitch, Yaw), termal kamera istatistikleri
 * (Min, Max, Ortalama Sıcaklık) ve FDI arıza kodlarının mobil/PC cihazlara
 * Nordic UART Service (NUS) uyumlu karakteristikler üzerinden aktarılmasını sağlar.
 */

// Nordic UART Service (NUS) Standart UUID Tanımları
#define BLE_SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E" // NUS Service
#define BLE_CHAR_RX_UUID           "6E400002-B5A3-F393-E0A9-E50E24DCCA9E" // Komut Alma (Write)
#define BLE_CHAR_TX_UUID           "6E400003-B5A3-F393-E0A9-E50E24DCCA9E" // Telemetri Gönderim (Notify)

class BleTelemetryManager {
public:
    BleTelemetryManager();
    ~BleTelemetryManager() = default;

    /**
     * @brief BLE sunucusunu, NUS servisini ve advertising akışını başlatır
     */
    bool begin();

    /**
     * @brief Güncel AHRS, Termal ve Batarya durum paketini BLE Notify ile aboneye yayınlar
     */
    void updateTelemetry(const EstimatedState& state, const ThermalFrame& frame, float batV = 4.14f, uint8_t batPct = 93);

    /**
     * @brief Bluetooth istemci bağlantı durumunu sorgular
     */
    bool isConnected() const { return _deviceConnected; }

    /**
     * @brief Bağlantı durumu geri çağrımı için bayrak güncelleyici
     */
    void setConnected(bool connected) { _deviceConnected = connected; }

private:
    bool _isInitialized;
    bool _deviceConnected;
    uint32_t _lastNotifyMs;
    void* _pServer;
    void* _pTxCharacteristic;
    void* _pRxCharacteristic;
};

#endif // BLE_TELEMETRY_H
