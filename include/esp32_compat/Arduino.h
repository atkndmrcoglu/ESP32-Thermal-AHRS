#ifndef ESP32_COMPAT_ARDUINO_H
#define ESP32_COMPAT_ARDUINO_H

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <string>

#ifndef F
#define F(x) x
#endif

#ifndef PROGMEM
#define PROGMEM
#endif

#define HIGH 0x1
#define LOW  0x0
#define INPUT 0x0
#define OUTPUT 0x1
#define INPUT_PULLUP 0x2
#define ADC_11db 3

// Arduino Print/Serial Mock
class MockSerial {
public:
    void begin(uint32_t baud) { (void)baud; }
    int available() { return 0; }
    int read() { return -1; }
    template<typename T> void print(T val) { (void)val; }
    template<typename T> void println(T val) { (void)val; }
    void println() {}
    template<typename... Args> void printf(const char* fmt, Args... args) {
        #if !defined(ESP32_REAL_HARDWARE)
            ::printf(fmt, args...);
        #else
            (void)fmt;
        #endif
    }
};

extern MockSerial Serial;

// ESP Mock
class MockESP {
public:
    uint32_t getFreeHeap() { return 256000; }
    uint32_t getMinFreeHeap() { return 240000; }
    uint32_t getCpuFreqMHz() { return 240; }
    uint32_t getCycleCount() { return 0; }
};

extern MockESP ESP;

// IPAddress Mock
class IPAddress {
public:
    std::string toString() const { return "192.168.4.1"; }
};

// Standart Arduino API Stubs
static inline void delay(uint32_t ms) { (void)ms; }
static inline void delayMicroseconds(uint32_t us) { (void)us; }
static inline uint32_t millis() { return 1000; }
static inline uint32_t micros() { return 1000000; }
static inline void pinMode(uint8_t pin, uint8_t mode) { (void)pin; (void)mode; }
static inline void digitalWrite(uint8_t pin, uint8_t val) { (void)pin; (void)val; }
static inline int digitalRead(uint8_t pin) { (void)pin; return 0; }
static inline uint16_t analogRead(uint8_t pin) { (void)pin; return 2048; }
static inline void analogReadResolution(uint8_t bits) { (void)bits; }
static inline void analogSetAttenuation(int atten) { (void)atten; }

#endif // ESP32_COMPAT_ARDUINO_H
