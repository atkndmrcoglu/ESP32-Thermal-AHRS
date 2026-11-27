#include "hardware/ble_telemetry.h"
#include <cstdio>
#include <cstring>

#if defined(ARDUINO) && defined(ESP32)
    #include <Arduino.h>
    #include <BLEDevice.h>
    #include <BLEServer.h>
    #include <BLEUtils.h>
    #include <BLE2902.h>

    // Statik referans
    static BleTelemetryManager* s_instance = nullptr;

    class ServerCallbacks : public BLEServerCallbacks {
        void onConnect(BLEServer* pServer) override {
            if (s_instance) s_instance->setConnected(true);
            Serial.println(F("[BLE] Mobil / PC Cihazı Bluetooth ile Bağlandı!"));
        }

        void onDisconnect(BLEServer* pServer) override {
            if (s_instance) s_instance->setConnected(false);
            Serial.println(F("[BLE] Bluetooth İstemci Bağlantısı Kesildi. Yeniden Reklam Yapılıyor..."));
            pServer->startAdvertising();
        }
    };

    class RxCallbacks : public BLECharacteristicCallbacks {
        void onWrite(BLECharacteristic* pCharacteristic) override {
            String rxValue = pCharacteristic->getValue();
            if (rxValue.length() > 0) {
                Serial.printf("[BLE RX] Komut Alındı: %s\n", rxValue.c_str());
                // Komut karakterini işle
                char cmd = rxValue[0];
                extern void processCommand(char c);
                processCommand(cmd);
            }
        }
    };
#endif

BleTelemetryManager::BleTelemetryManager()
    : _isInitialized(false),
      _deviceConnected(false),
      _lastNotifyMs(0),
      _pServer(nullptr),
      _pTxCharacteristic(nullptr),
      _pRxCharacteristic(nullptr) {}

bool BleTelemetryManager::begin() {
#if defined(ARDUINO) && defined(ESP32)
    s_instance = this;
    Serial.println(F("[BLE] Bluetooth 5.0 Low Energy (BLE) Başlatılıyor..."));

    BLEDevice::init("ESP32-Thermal-AHRS");
    BLEServer* pServer = BLEDevice::createServer();
    pServer->setCallbacks(new ServerCallbacks());
    _pServer = pServer;

    // Nordic UART Service (NUS)
    BLEService* pService = pServer->createService(BLE_SERVICE_UUID);

    // TX Characteristic (Notify - Telemetri Gönderimi)
    BLECharacteristic* pTx = pService->createCharacteristic(
        BLE_CHAR_TX_UUID,
        BLECharacteristic::PROPERTY_NOTIFY
    );
    pTx->addDescriptor(new BLE2902());
    _pTxCharacteristic = pTx;

    // RX Characteristic (Write - Komut Alma)
    BLECharacteristic* pRx = pService->createCharacteristic(
        BLE_CHAR_RX_UUID,
        BLECharacteristic::PROPERTY_WRITE
    );
    pRx->setCallbacks(new RxCallbacks());
    _pRxCharacteristic = pRx;

    pService->start();

    // Reklam (Advertising) Başlatma
    BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(BLE_SERVICE_UUID);
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);
    pAdvertising->setMinPreferred(0x12);
    BLEDevice::startAdvertising();

    _isInitialized = true;
    Serial.println(F("[OK]   BLE Telemetri Servisi Aktif! Aygıt Adı: 'ESP32-Thermal-AHRS'"));
    return true;
#else
    _isInitialized = true;
    _deviceConnected = false;
    return true;
#endif
}

void BleTelemetryManager::updateTelemetry(const EstimatedState& state, const ThermalFrame& frame, float batV, uint8_t batPct) {
#if defined(ARDUINO) && defined(ESP32)
    if (!_isInitialized || !_deviceConnected || _pTxCharacteristic == nullptr) {
        return;
    }

    uint32_t now = millis();
    if (now - _lastNotifyMs < 200) { // 5 Hz BLE Notify hızı (enerji ve bant genişliği optimizasyonu)
        return;
    }
    _lastNotifyMs = now;

    // Kompakt CSV Telemetri Paketi (Roll, Pitch, Yaw, Tmax, BatV, BatPct, FDI)
    char payload[112];
    int len = snprintf(payload, sizeof(payload),
                       "R:%.1f,P:%.1f,Y:%.1f,Tmax:%.1f,Bat:%.2fV,Pct:%u%%,FDI:%u\n",
                       state.roll_deg, state.pitch_deg, state.yaw_deg,
                       frame.max_temp, batV, batPct,
                       static_cast<uint8_t>(state.fdi_code));

    BLECharacteristic* pTx = static_cast<BLECharacteristic*>(_pTxCharacteristic);
    pTx->setValue(reinterpret_cast<uint8_t*>(payload), len);
    pTx->notify();
#else
    (void)state;
    (void)frame;
    (void)batV;
    (void)batPct;
#endif
}
