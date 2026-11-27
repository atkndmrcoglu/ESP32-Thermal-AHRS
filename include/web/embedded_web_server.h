#ifndef EMBEDDED_WEB_SERVER_H
#define EMBEDDED_WEB_SERVER_H

#if defined(ARDUINO)
    #include <Arduino.h>
    #if defined(ESP32)
        #include <WiFi.h>
        #include <WebServer.h>
    #endif
#else
    #include <cstdint>
    #include <cstddef>
#endif

#include "hardware/thermal_camera.h"
#include "hardware/hw_interfaces.h"
#include "core/state_estimator.h"

/**
 * @file embedded_web_server.h
 * @brief ESP32 Bağımsız Wi-Fi SoftAP ve Gömülü HTTP Sunucusu
 * 
 * ESP32'nin kendi Wi-Fi ağını ('ESP32-Thermal-Vision') yayınlamasını,
 * harici bilgisayar veya internet bağlantısına ihtiyaç duymadan
 * mobil cihazlara (Safari/Chrome) ve bilgisayarlara doğrudan termal
 * ısı haritası ve AHRS telemetrisi sunmasını sağlar.
 */

class EmbeddedWebServerManager {
public:
    EmbeddedWebServerManager();
    ~EmbeddedWebServerManager() = default;

    /**
     * @brief Wi-Fi SoftAP ve HTTP Web Sunucusunu başlatır
     */
    bool begin(ThermalCameraManager* thermalMgr, StateEstimator* stateEst, HardwareManager* hwMgr = nullptr);

    /**
     * @brief HTTP istemci isteklerini dinler (Non-blocking loop)
     */
    void handleClient();

    /**
     * @brief Güncel IP adresini döner
     */
    const char* getIpAddress() const { return _ipStr; }

    /**
     * @brief SoftAP SSID adını döner
     */
    const char* getSsid() const { return _ssid; }
    const char* getPassword() const { return _password; }

private:
    ThermalCameraManager* _thermalMgr;
    StateEstimator*       _stateEst;
    HardwareManager*      _hwMgr;
    char _ipStr[24];
    const char* _ssid;
    const char* _password;

#if defined(ARDUINO) && defined(ESP32)
    WebServer* _server;
    void setupRoutes();
    void handleRoot();
    void handleApiThermal();
    void handleApiTelemetry();
    void handleApiBattery();
    void handleNotFound();
#endif
};

#endif // EMBEDDED_WEB_SERVER_H
