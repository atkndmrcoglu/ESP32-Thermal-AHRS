#ifndef HW_INTERFACES_H
#define HW_INTERFACES_H

#if defined(ARDUINO)
    #include <Arduino.h>
    #include <Wire.h>
    #include <SPI.h>
#else
    #include <cstdint>
    #include <cstddef>
    #include <cmath>
#endif

#include "config/pins_and_constants.h"

/**
 * @file hw_interfaces.h
 * @brief Donanım Sürücüleri, I2C Veriyolu Kurtarma ve Hata Enjeksiyonlu Mock Motoru
 * 
 * Bu sınıf; donanımsal I2C/SPI/ADC başlatma, SDA kilitlenmelerinde 9-clock bus recovery
 * protokolü, MPU yazmaç düzeyinde sorgulama, Box-Muller Gauss gürültülü 6-DOF sentetik
 * veri simülasyonu ve canlı arıza enjeksiyonu (Fault Injection) yeteneklerini sunar.
 */

// Sensör Telemetri Veri Paketi
struct SensorPacket {
    float acc[3];           // [m/s^2] X, Y, Z ivme (Gövde ekseninde)
    float gyro[3];          // [deg/s] X, Y, Z açısal hız
    float analog_voltage;   // [Volt] Giriş gerilimi
    float temperature;      // [°C] Kalıp (Die) sıcaklığı
    uint32_t timestamp_us;  // Mikrosaniye çözünürlüklü zaman damgası
    uint32_t sample_index;  // Ardışık örnek sayacı
    bool is_mock;           // Veri kaynağı göstergesi
    bool bus_ok;            // Veriyolu iletişim sağlığı
};

// Donanım Alt Sistemi Durumu
enum class HardwareStatus : uint8_t {
    UNINITIALIZED = 0,
    PHYSICAL_ONLINE,
    BUS_DEGRADED,
    BUS_RECOVERED,
    MOCK_ACTIVE,
    SIMULATED_FAILURE
};

class HardwareManager {
public:
    HardwareManager();
    ~HardwareManager() = default;

    /**
     * @brief Donanım pinlerini, I2C veriyolunu ve ADC'yi başlatır.
     *        Gerektiğinde bus recovery çalıştırır; aygıt yoksa kontrollü Mock moduna geçer.
     */
    bool begin();

    /**
     * @brief Sensör verisini okur (Fiziksel veya Mock)
     */
    bool readSensors(SensorPacket& outPacket);

    /**
     * @brief I2C Veriyolunu donanımsal 9-clock darbesiyle askıdan kurtarır
     * @return Kurtarma başarılı ise true
     */
    bool recoverI2CBus();

    /**
     * @brief Canlı arıza enjeksiyonu tanımlar
     */
    void setInjectedFault(InjectedFault fault) { _activeFault = fault; }
    InjectedFault getActiveFault() const { return _activeFault; }

    /**
     * @brief Mock modunu manuel açıp kapatır
     */
    void setMockMode(bool enable);
    bool isMockMode() const { return _mockEnabled; }

    /**
     * @brief Alt sistem durumunu döner
     */
    HardwareStatus getStatus() const { return _status; }

    /**
     * @brief Donanım Durum LED'ini yönetir
     */
    void setStatusLed(bool on);
    void toggleStatusLed();
    void setFaultLed(bool on);

    /**
     * @brief I2C veriyolu cihaz taraması yapar
     */
    uint8_t scanI2CBus();

    /**
     * @brief Batarya ve TP4056 Şarj Durumu Metodları
     */
    float getBatteryVoltage() const { return _latestBatteryVoltage; }
    uint8_t getBatteryPercentage() const;
    bool isBatteryCharging() const { return _isCharging; }
    void setChargingSimulation(bool charging) {
        _isCharging = charging;
        _latestBatteryVoltage = charging ? 4.18f : 4.02f;
    }
    const char* getBatteryStatusString() const;

    /**
     * @brief Ayrıntılı donanım ve yazmaç durum raporu basar
     */
    void printDiagnostics();

private:
    bool _mockEnabled;
    HardwareStatus _status;
    InjectedFault _activeFault;
    bool _ledStatusState;
    bool _ledFaultState;
    uint8_t _detectedI2CDevices;
    uint32_t _sampleCounter;
    uint32_t _busRecoveryCount;

    // Batarya ve TP4056 Durumu
    float _latestBatteryVoltage;
    bool  _isCharging;

    // Gauss gürültüsü ve termal sürüklenme için durum değişkenleri
    float _gyroDriftBias[3];
    float _simulatedTemp;

    void initGPIO();
    void initI2C();
    void initADC();

    bool readRegister(uint8_t devAddr, uint8_t regAddr, uint8_t* buffer, size_t len);
    bool writeRegister(uint8_t devAddr, uint8_t regAddr, uint8_t val);
    bool verifyIMUIdentity();

    void generateSyntheticDynamics(SensorPacket& packet);
    bool readPhysicalRegisters(SensorPacket& packet);

    // Kutu-Muller (Box-Muller) Gauss beyaz gürültü üreteci
    float generateGaussianNoise(float mean, float stdDev);
};

#endif // HW_INTERFACES_H
