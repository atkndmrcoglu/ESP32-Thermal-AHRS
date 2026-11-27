#if !defined(ARDUINO) || defined(HOST_TEST)

#include "esp32_compat/Arduino.h"
#include "esp32_compat/Wire.h"
#include "esp32_compat/SPI.h"
#include "esp32_compat/WiFi.h"

MockSerial Serial;
MockESP    ESP;
TwoWire    Wire;
SPIClass   SPI;
WiFiClass  WiFi;

#endif
