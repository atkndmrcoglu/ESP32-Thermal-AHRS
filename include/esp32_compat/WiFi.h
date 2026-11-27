#ifndef ESP32_COMPAT_WIFI_H
#define ESP32_COMPAT_WIFI_H

#include "Arduino.h"

enum wifi_mode_t {
    WIFI_OFF = 0,
    WIFI_STA = 1,
    WIFI_AP = 2,
    WIFI_AP_STA = 3
};

class WiFiClass {
public:
    bool mode(wifi_mode_t m) { (void)m; return true; }
    bool softAP(const char* ssid, const char* passphrase = nullptr) {
        (void)ssid; (void)passphrase;
        return true;
    }
    IPAddress softAPIP() { return IPAddress(); }
};

extern WiFiClass WiFi;

#endif // ESP32_COMPAT_WIFI_H
