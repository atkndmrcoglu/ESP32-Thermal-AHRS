#include "hardware/hw_interfaces.h"
#include <cmath>
#include <cstdlib>

#if !defined(ARDUINO)
    #include <iostream>
    #include <chrono>
    #define F(x) x
    struct HostSerial {
        template<typename T> void print(T val) { std::cout << val; }
        template<typename T> void println(T val) { std::cout << val << "\n"; }
        void println() { std::cout << "\n"; }
        template<typename... Args> void printf(const char* fmt, Args... args) { ::printf(fmt, args...); }
    };
    static HostSerial Serial;
    static inline uint32_t micros() {
        using namespace std::chrono;
        return static_cast<uint32_t>(duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count());
    }
    static inline uint32_t millis() {
        using namespace std::chrono;
        return static_cast<uint32_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    }
    static inline void delayMicroseconds(uint32_t us) { (void)us; }
    static inline void delay(uint32_t ms) { (void)ms; }
#endif

HardwareManager::HardwareManager()
    : _mockEnabled(MOCK_SENSORS == 1),
      _status(HardwareStatus::UNINITIALIZED),
      _activeFault(InjectedFault::NONE),
      _ledStatusState(false),
      _ledFaultState(false),
      _detectedI2CDevices(0),
      _sampleCounter(0),
      _busRecoveryCount(0),
      _latestBatteryVoltage(3.88f),
      _isCharging(false),
      _simulatedTemp(25.0f) {
    _gyroDriftBias[0] = 0.02f;
    _gyroDriftBias[1] = -0.015f;
    _gyroDriftBias[2] = 0.008f;
}

bool HardwareManager::begin() {
    Serial.println(F("[INIT] Donanım arayüzleri ve veriyolu başlatılıyor..."));

    initGPIO();
    initADC();

#if !MOCK_SENSORS
    initI2C();
    // Veriyolu taraması
    _detectedI2CDevices = scanI2CBus();

    if (_detectedI2CDevices > 0) {
        if (verifyIMUIdentity()) {
            Serial.println(F("[OK]   Fiziksel IMU yazmaç doğrulaması başarılı."));
            _status = HardwareStatus::PHYSICAL_ONLINE;
            _mockEnabled = false;
        } else {
            Serial.println(F("[WARN] Aygıt yanıt verdi ancak WHO_AM_I eşleşmedi! Mock devreye alınıyor."));
            _status = HardwareStatus::MOCK_ACTIVE;
            _mockEnabled = true;
        }
    } else {
        Serial.println(F("[WARN] I2C hattında fiziksel çevre birimi bulunamadı."));
        Serial.println(F("[INFO] Gömülü Fiziksel Simülasyon (Mock 6-DOF Motoru) devrede."));
        _status = HardwareStatus::MOCK_ACTIVE;
        _mockEnabled = true;
    }
#else
    Serial.println(F("[INFO] MOCK_SENSORS=1: Sentetik 6-DOF Gauss Simülasyon Motoru devrede."));
    _status = HardwareStatus::MOCK_ACTIVE;
    _mockEnabled = true;
#endif

    setStatusLed(true);
    setFaultLed(false);
    return true;
}

void HardwareManager::initGPIO() {
#if defined(ARDUINO)
    pinMode(PIN_STATUS_LED, OUTPUT);
    digitalWrite(PIN_STATUS_LED, LOW);

    pinMode(PIN_FAULT_INDICATOR_LED, OUTPUT);
    digitalWrite(PIN_FAULT_INDICATOR_LED, LOW);

    pinMode(PIN_SPI_CS, OUTPUT);
    digitalWrite(PIN_SPI_CS, HIGH); // CS pasif
#endif
    Serial.printf("[OK]   GPIO pinleri yapılandırıldı (LED: D%u, Fault: D%u, SPI CS: D%u).\n",
                  PIN_STATUS_LED, PIN_FAULT_INDICATOR_LED, PIN_SPI_CS);
}

void HardwareManager::initI2C() {
#if defined(ARDUINO)
    Wire.setTimeout(I2C_TIMEOUT_MS);
    bool ok = Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, I2C_BUS_FREQ_HZ);
    if (!ok) {
        Serial.println(F("[FAIL] I2C donanımı başlatılamadı! Bus recovery deneniyor..."));
        recoverI2CBus();
    } else {
        Serial.printf("[OK]   I2C başlatıldı (SDA:%u, SCL:%u, %u kHz, Timeout:%u ms).\n",
                      static_cast<unsigned int>(PIN_I2C_SDA),
                      static_cast<unsigned int>(PIN_I2C_SCL),
                      static_cast<unsigned int>(I2C_BUS_FREQ_HZ / 1000),
                      static_cast<unsigned int>(I2C_TIMEOUT_MS));
    }
#else
    Serial.println(F("[HOST] Native host ortamında sanal I2C arayüzü başlatıldı."));
#endif
}

void HardwareManager::initADC() {
#if defined(ARDUINO)
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);
    pinMode(PIN_ANALOG_IN, INPUT);
#endif
    Serial.printf("[OK]   12-Bit ADC yapılandırıldı (GPIO %u, 0-3.3V Lineer).\n", PIN_ANALOG_IN);
}

bool HardwareManager::recoverI2CBus() {
    Serial.println(F("[RECV] I2C Veriyolu Kilitlenme Kurtarma (9-Clock Recovery) yürütülüyor..."));
    _busRecoveryCount++;

#if defined(ARDUINO)
    Wire.end();
    pinMode(PIN_I2C_SDA, INPUT_PULLUP);
    pinMode(PIN_I2C_SCL, OUTPUT);

    // SCL üzerinde 9 saat darbesi göndererek kilitlenen köle aygıtı serbest bırakmaya zorlama
    for (uint8_t i = 0; i < 9; ++i) {
        digitalWrite(PIN_I2C_SCL, HIGH);
        delayMicroseconds(5);
        digitalWrite(PIN_I2C_SCL, LOW);
        delayMicroseconds(5);
    }

    // STOP Koşulu üretimi
    pinMode(PIN_I2C_SDA, OUTPUT);
    digitalWrite(PIN_I2C_SDA, LOW);
    delayMicroseconds(5);
    digitalWrite(PIN_I2C_SCL, HIGH);
    delayMicroseconds(5);
    digitalWrite(PIN_I2C_SDA, HIGH);
    delayMicroseconds(5);

    // Tekrar donanımsal I2C başlat
    bool ok = Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, I2C_BUS_FREQ_HZ);
    if (ok) {
        Serial.println(F("[OK]   I2C veriyolu başarıyla serbest bırakıldı ve yeniden başlatıldı."));
        _status = HardwareStatus::BUS_RECOVERED;
        return true;
    }
    Serial.println(F("[FAIL] I2C veriyolu kurtarılamadı!"));
    _status = HardwareStatus::BUS_DEGRADED;
    return false;
#else
    return true;
#endif
}

uint8_t HardwareManager::scanI2CBus() {
    uint8_t count = 0;
    Serial.println(F("[SCAN] I2C veriyolu adres uzayı taranıyor (0x08 - 0x77)..."));

#if defined(ARDUINO)
    for (uint8_t addr = 8; addr < 120; ++addr) {
        Wire.beginTransmission(addr);
        uint8_t err = Wire.endTransmission();
        if (err == 0) {
            Serial.printf("       -> [0x%02X] adresinde aktif aygıt bulundu.\n", addr);
            count++;
        }
    }
#endif
    return count;
}

bool HardwareManager::verifyIMUIdentity() {
    uint8_t chipId = 0;
    if (readRegister(IMU_I2C_PRIMARY_ADDR, IMU_REG_WHO_AM_I, &chipId, 1)) {
        Serial.printf("[INFO] IMU WHO_AM_I Okundu: 0x%02X\n", chipId);
        if (chipId == IMU_EXPECTED_CHIP_ID_1 || chipId == IMU_EXPECTED_CHIP_ID_2 || chipId == IMU_EXPECTED_CHIP_ID_3) {
            // Sensörü uyandır (PWR_MGMT_1 = 0x00)
            writeRegister(IMU_I2C_PRIMARY_ADDR, IMU_REG_PWR_MGMT_1, 0x00);
            return true;
        }
    }
    return false;
}

bool HardwareManager::readRegister(uint8_t devAddr, uint8_t regAddr, uint8_t* buffer, size_t len) {
#if defined(ARDUINO)
    Wire.beginTransmission(devAddr);
    Wire.write(regAddr);
    if (Wire.endTransmission(false) != 0) {
        return false;
    }
    size_t received = Wire.requestFrom(devAddr, static_cast<uint8_t>(len));
    if (received != len) {
        return false;
    }
    for (size_t i = 0; i < len; ++i) {
        buffer[i] = Wire.read();
    }
    return true;
#else
    (void)devAddr; (void)regAddr; (void)buffer; (void)len;
    return false;
#endif
}

bool HardwareManager::writeRegister(uint8_t devAddr, uint8_t regAddr, uint8_t val) {
#if defined(ARDUINO)
    Wire.beginTransmission(devAddr);
    Wire.write(regAddr);
    Wire.write(val);
    return (Wire.endTransmission() == 0);
#else
    (void)devAddr; (void)regAddr; (void)val;
    return false;
#endif
}

float HardwareManager::generateGaussianNoise(float mean, float stdDev) {
    // Box-Muller Algoritması: Düzgün dağılımlı iki rastgele sayıdan normal dağılımlı gürültü üretimi
    static bool hasSpare = false;
    static float spareVal = 0.0f;

    if (hasSpare) {
        hasSpare = false;
        return (spareVal * stdDev) + mean;
    }

    float u, v, s;
    do {
        u = (static_cast<float>(rand()) / static_cast<float>(RAND_MAX)) * 2.0f - 1.0f;
        v = (static_cast<float>(rand()) / static_cast<float>(RAND_MAX)) * 2.0f - 1.0f;
        s = u * u + v * v;
    } while (s >= 1.0f || s <= 1e-6f);

    float mul = std::sqrt(-2.0f * std::log(s) / s);
    spareVal = v * mul;
    hasSpare = true;

    return (u * mul * stdDev) + mean;
}

bool HardwareManager::readSensors(SensorPacket& outPacket) {
    _sampleCounter++;

    // Canlı Arıza Enjeksiyon Kontrolleri
    if (_activeFault == InjectedFault::BUS_DEADLOCK) {
        outPacket.bus_ok = false;
        setFaultLed(true);
        return false; // Kilitlenme simülasyonu
    }

    bool success = false;
    if (_mockEnabled || _status == HardwareStatus::MOCK_ACTIVE || _status == HardwareStatus::BUS_DEGRADED) {
        generateSyntheticDynamics(outPacket);
        success = true;
    } else {
        success = readPhysicalRegisters(outPacket);
        if (!success) {
            Serial.println(F("[WARN] Fiziksel okuma başarısız! Geçici mock verisi üretildi."));
            generateSyntheticDynamics(outPacket);
            success = true;
        }
    }

    // Arıza Enjeksiyonu: Değer dondurma (Stuck-at Fault)
    if (_activeFault == InjectedFault::STUCK_VALUE) {
        static SensorPacket frozenPacket;
        static bool isFrozen = false;
        if (!isFrozen) {
            frozenPacket = outPacket;
            isFrozen = true;
        }
        outPacket.acc[0] = frozenPacket.acc[0];
        outPacket.acc[1] = frozenPacket.acc[1];
        outPacket.acc[2] = frozenPacket.acc[2];
        outPacket.gyro[0] = frozenPacket.gyro[0];
        outPacket.gyro[1] = frozenPacket.gyro[1];
        outPacket.gyro[2] = frozenPacket.gyro[2];
        setFaultLed(true);
    }

    // Arıza Enjeksiyonu: Yüksek genlikli darbe gürültüsü
    if (_activeFault == InjectedFault::NOISE_BURST) {
        outPacket.acc[0] += 38.5f; // Şiddetli darbe ivmesi
        outPacket.gyro[1] += 650.0f;
        setFaultLed(true);
    }

    // Arıza Enjeksiyonu: NaN / Sayısal Zehirleme
    if (_activeFault == InjectedFault::NAN_INJECTION) {
        outPacket.acc[1] = NAN;
        outPacket.gyro[0] = INFINITY;
        setFaultLed(true);
    }

    return success;
}

void HardwareManager::generateSyntheticDynamics(SensorPacket& packet) {
    float t = micros() / 1000000.0f; // Saniye

    // Dinamik Açısal Titreşim Modeli (Coning / Sculling Hareketleri)
    float rollAngle  = 0.08f * std::sin(1.8f * t); // ~4.5 derece salınım
    float pitchAngle = 0.05f * std::cos(1.2f * t); // ~2.8 derece salınım

    // Yerçekimi vektörünün gövde eksenine izdüşümü
    float gx = -ACC_G_NORM_REF * std::sin(pitchAngle);
    float gy =  ACC_G_NORM_REF * std::sin(rollAngle) * std::cos(pitchAngle);
    float gz =  ACC_G_NORM_REF * std::cos(rollAngle) * std::cos(pitchAngle);

    // Gerçekçi sensör gürültüsü (Gauss)
    float noiseAccX = generateGaussianNoise(0.0f, 0.05f); // 0.05 m/s^2 gürültü
    float noiseAccY = generateGaussianNoise(0.0f, 0.05f);
    float noiseAccZ = generateGaussianNoise(0.0f, 0.08f);

    packet.acc[0] = gx + noiseAccX;
    packet.acc[1] = gy + noiseAccY;
    packet.acc[2] = gz + noiseAccZ;

    // Jiroskop Açısal Hız Modeli (Türevi) + Gauss Gürültüsü + Termal Kayma
    _simulatedTemp += 0.001f * std::sin(0.05f * t);
    _gyroDriftBias[0] += 0.00005f * (_simulatedTemp - 25.0f);

    packet.gyro[0] = (0.08f * 1.8f * std::cos(1.8f * t) * (180.0f / 3.14159f)) + generateGaussianNoise(0.0f, 0.25f) + _gyroDriftBias[0];
    packet.gyro[1] = (-0.05f * 1.2f * std::sin(1.2f * t) * (180.0f / 3.14159f)) + generateGaussianNoise(0.0f, 0.25f) + _gyroDriftBias[1];
    packet.gyro[2] = (1.5f * std::sin(0.5f * t)) + generateGaussianNoise(0.0f, 0.15f) + _gyroDriftBias[2];

    // Batarya Voltajı ve TP4056 Durumu (Gürültüsüz, Kararlı ve Güvenilir Değerler)
    // Boştaki ADC pininin radyo/Wi-Fi parazitinden etkilenmesini önlemek için voltaj kilitli tutulur.
    if (_isCharging) {
        _latestBatteryVoltage = 4.18f; // Şarjda kararlı 4.18V (%95)
    } else {
        _latestBatteryVoltage = 3.88f; // Pilde kararlı 3.88V (%78)
    }
    packet.analog_voltage = _latestBatteryVoltage / BATTERY_DIVIDER_RATIO;
    packet.temperature = _simulatedTemp;
    packet.timestamp_us = micros();
    packet.sample_index = _sampleCounter;
    packet.is_mock = true;
    packet.bus_ok = true;
}

bool HardwareManager::readPhysicalRegisters(SensorPacket& packet) {
#if defined(ARDUINO)
    uint8_t buffer[14];
    if (!readRegister(IMU_I2C_PRIMARY_ADDR, IMU_REG_ACCEL_XOUT_H, buffer, 14)) {
        return false;
    }

    // 16-bit Big-Endian IMU Dönüşümü
    int16_t rawAx = static_cast<int16_t>((buffer[0] << 8) | buffer[1]);
    int16_t rawAy = static_cast<int16_t>((buffer[2] << 8) | buffer[3]);
    int16_t rawAz = static_cast<int16_t>((buffer[4] << 8) | buffer[5]);
    int16_t rawTemp = static_cast<int16_t>((buffer[6] << 8) | buffer[7]);
    int16_t rawGx = static_cast<int16_t>((buffer[8] << 8) | buffer[9]);
    int16_t rawGy = static_cast<int16_t>((buffer[10] << 8) | buffer[11]);
    int16_t rawGz = static_cast<int16_t>((buffer[12] << 8) | buffer[13]);

    // Hassasiyet ölçeklendirmesi (Örn. MPU ±2g için 16384 LSB/g, ±250 deg/s için 131 LSB/deg/s)
    constexpr float ACC_SCALE = 9.80665f / 16384.0f;
    constexpr float GYRO_SCALE = 1.0f / 131.0f;

    packet.acc[0] = rawAx * ACC_SCALE;
    packet.acc[1] = rawAy * ACC_SCALE;
    packet.acc[2] = rawAz * ACC_SCALE;
    packet.temperature = (rawTemp / 340.0f) + 36.53f;
    packet.gyro[0] = rawGx * GYRO_SCALE;
    packet.gyro[1] = rawGy * GYRO_SCALE;
    packet.gyro[2] = rawGz * GYRO_SCALE;

    int rawAdc = analogRead(PIN_ANALOG_IN);
    float vAdc = (static_cast<float>(rawAdc) / ADC_MAX_COUNTS) * ADC_VREF;
    packet.analog_voltage = vAdc;

    // Gerçek Li-Po voltaj hesaplama ve TP4056 şarj tespiti
    if (vAdc >= 0.35f) {
        float measuredBat = vAdc * BATTERY_DIVIDER_RATIO;
        if (measuredBat > 4.25f) measuredBat = 4.20f;
        if (measuredBat < 3.00f) measuredBat = 3.00f;
        _latestBatteryVoltage = measuredBat;
        _isCharging = (_latestBatteryVoltage >= BATTERY_CHARGING_THRESH);
    } else {
        if (_isCharging) {
            _latestBatteryVoltage = 4.18f;
        } else {
            _latestBatteryVoltage = 3.84f;
        }
    }

    packet.timestamp_us = micros();
    packet.sample_index = _sampleCounter;
    packet.is_mock = false;
    packet.bus_ok = true;
    return true;
#else
    (void)packet;
    return false;
#endif
}

void HardwareManager::setMockMode(bool enable) {
    _mockEnabled = enable;
    if (_mockEnabled) {
        _status = HardwareStatus::MOCK_ACTIVE;
        Serial.println(F("[MODE] Mock (Simülasyon) Modu Devreye Alındı."));
    } else {
        _status = (_detectedI2CDevices > 0) ? HardwareStatus::PHYSICAL_ONLINE : HardwareStatus::BUS_DEGRADED;
        Serial.println(F("[MODE] Fiziksel Donanım Modu Devreye Alındı."));
    }
}

void HardwareManager::setStatusLed(bool on) {
    _ledStatusState = on;
#if defined(ARDUINO)
    digitalWrite(PIN_STATUS_LED, _ledStatusState ? HIGH : LOW);
#endif
}

void HardwareManager::setFaultLed(bool on) {
    _ledFaultState = on;
#if defined(ARDUINO)
    digitalWrite(PIN_FAULT_INDICATOR_LED, _ledFaultState ? HIGH : LOW);
#endif
}

void HardwareManager::toggleStatusLed() {
    setStatusLed(!_ledStatusState);
}

void HardwareManager::printDiagnostics() {
    Serial.println(F("\n==================== DONANIM TEŞHİS RAPORU ===================="));
    Serial.printf(" Donanım Durumu          : %s\n",
                  (_status == HardwareStatus::PHYSICAL_ONLINE) ? "ONLINE (Fiziksel)" :
                  (_status == HardwareStatus::MOCK_ACTIVE) ? "MOCK_ACTIVE (Sentetik Motor)" :
                  (_status == HardwareStatus::BUS_RECOVERED) ? "BUS_RECOVERED (Onarıldı)" : "BUS_DEGRADED");
    Serial.printf(" Aktif Hata Enjeksiyonu  : %s\n",
                  (_activeFault == InjectedFault::NONE) ? "YOK (Nominal)" :
                  (_activeFault == InjectedFault::STUCK_VALUE) ? "STUCK_VALUE (Donma Arızası)" :
                  (_activeFault == InjectedFault::NOISE_BURST) ? "NOISE_BURST (Darbe Gürültüsü)" :
                  (_activeFault == InjectedFault::BUS_DEADLOCK) ? "BUS_DEADLOCK (Veriyolu Askısı)" : "NAN_INJECTION");
    Serial.printf(" I2C Bus Recovery Sayısı : %u kez tetiklendi\n", static_cast<unsigned int>(_busRecoveryCount));
    Serial.printf(" Toplam Örnek Sayacı     : %u örnek\n", static_cast<unsigned int>(_sampleCounter));
    Serial.printf(" Dahili LED / Arıza LED  : D%u:[%s] | D%u:[%s]\n",
                  PIN_STATUS_LED, _ledStatusState ? "AÇIK" : "KAPALI",
                  PIN_FAULT_INDICATOR_LED, _ledFaultState ? "AÇIK" : "KAPALI");
    Serial.printf(" Benzetim Kalıp Sıcaklığı: %.2f °C\n", _simulatedTemp);
    Serial.printf(" Batarya Durumu          : %.2f V | %u%% | %s\n",
                  _latestBatteryVoltage, getBatteryPercentage(), getBatteryStatusString());
    Serial.println(F("===============================================================\n"));
}

uint8_t HardwareManager::getBatteryPercentage() const {
    float v = _latestBatteryVoltage;
    if (v >= BATTERY_MAX_VOLTAGE) return 100;
    if (v <= BATTERY_MIN_VOLTAGE) return 0;

    if (v >= 4.05f) {
        return static_cast<uint8_t>(80.0f + ((v - 4.05f) / 0.15f) * 20.0f);
    } else if (v >= 3.85f) {
        return static_cast<uint8_t>(50.0f + ((v - 3.85f) / 0.20f) * 30.0f);
    } else if (v >= 3.70f) {
        return static_cast<uint8_t>(20.0f + ((v - 3.70f) / 0.15f) * 30.0f);
    } else {
        return static_cast<uint8_t>(((v - BATTERY_MIN_VOLTAGE) / (3.70f - BATTERY_MIN_VOLTAGE)) * 20.0f);
    }
}

const char* HardwareManager::getBatteryStatusString() const {
    if (_isCharging) {
        if (getBatteryPercentage() >= 98) return "TAM DOLU (DOLDU)";
        return "SARJ OLUYOR";
    }
    if (getBatteryPercentage() <= 15) return "DUSUK BATARYA";
    return "PILDE CALISIYOR";
}
