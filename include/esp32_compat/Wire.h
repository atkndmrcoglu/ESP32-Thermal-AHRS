#ifndef ESP32_COMPAT_WIRE_H
#define ESP32_COMPAT_WIRE_H

#include "Arduino.h"

class TwoWire {
public:
    bool begin(int sda = -1, int scl = -1, uint32_t frequency = 0) {
        (void)sda; (void)scl; (void)frequency;
        return true;
    }
    void end() {}
    void setClock(uint32_t freq) { (void)freq; }
    void setTimeout(uint32_t ms) { (void)ms; }
    void beginTransmission(uint8_t addr) { (void)addr; }
    uint8_t endTransmission(bool sendStop = true) { (void)sendStop; return 0; }
    size_t write(uint8_t data) { (void)data; return 1; }
    size_t write(const uint8_t* data, size_t quantity) { (void)data; return quantity; }
    uint8_t requestFrom(uint8_t addr, uint8_t len) { (void)addr; return len; }
    int available() { return 0; }
    int read() { return 0; }
};

extern TwoWire Wire;

#endif // ESP32_COMPAT_WIRE_H
