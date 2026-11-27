#ifndef PINS_AND_CONSTANTS_H
#define PINS_AND_CONSTANTS_H

#include <cstdint>
#include <cstddef>

#if __has_include(<sdkconfig.h>)
    #include <sdkconfig.h>
#endif
#if __has_include(<freertos/FreeRTOS.h>)
    #include <freertos/FreeRTOS.h>
#endif

/**
 * @file pins_and_constants.h
 * @brief ESP32 Çok Kanallı IMU Durum Kestirimi ve Matris Doğrulama Motoru Konfigürasyonu
 * 
 * Bu başlık dosyası; donanım katmanı pin haritasını, I2C/SPI/ADC veriyolu parametrelerini,
 * IMU donanım yazmaçlarını (register map), FreeRTOS görev/yığın (task/stack) boyutlarını,
 * Hata Tespiti ve İzolasyonu (FDI) eşiklerini ve matris cebirsel doğrulama toleranslarını tanımlar.
 */

// =============================================================================
// 1. DERLEME VE SİSTEM ÇALIŞMA BAYRAKLARI
// =============================================================================
#ifndef MOCK_SENSORS
    #define MOCK_SENSORS 1      // 1: Sentetik fizik motoru aktif, 0: Fiziksel I2C sensörleri oku
#endif

#define FW_VERSION_MAJOR    2
#define FW_VERSION_MINOR    4
#define FW_BUILD_REVISION   "RTOS-FDI-REL"

// =============================================================================
// 2. DONANIM PIN VE VERİYOLU HARİTASI
// =============================================================================
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ARDUINO_ESP32C6) || defined(ARDUINO_ESP32C6_DEV) || defined(ESP32C6)
// ESP32-C6 Pin Haritası
constexpr uint8_t PIN_STATUS_LED          = 15;  // Durum LED'i
constexpr uint8_t PIN_FAULT_INDICATOR_LED = 4;   // Donanım arıza uyarısı
constexpr uint8_t PIN_I2C_SDA             = 23;  // Donanımsal I2C SDA
constexpr uint8_t PIN_I2C_SCL             = 22;  // Donanımsal I2C SCL
constexpr uint8_t PIN_SPI_SCK             = 21;
constexpr uint8_t PIN_SPI_MISO            = 20;
constexpr uint8_t PIN_SPI_MOSI            = 19;
constexpr uint8_t PIN_SPI_CS              = 18;
constexpr uint8_t PIN_ANALOG_IN           = 2;   // ADC1_CH2 (GPIO 2, 0-3.3V)
#else
// ESP32 DevKit V1 (Standart Dual-Core) Pin Haritası
constexpr uint8_t PIN_STATUS_LED          = 2;   // ESP32 Dahili LED (D2)
constexpr uint8_t PIN_FAULT_INDICATOR_LED = 4;   // Donanım arıza uyarısı için rezerve GPIO
constexpr uint8_t PIN_I2C_SDA             = 21;  // Donanımsal I2C SDA
constexpr uint8_t PIN_I2C_SCL             = 22;  // Donanımsal I2C SCL
constexpr uint8_t PIN_SPI_SCK             = 18;
constexpr uint8_t PIN_SPI_MISO            = 19;
constexpr uint8_t PIN_SPI_MOSI            = 23;
constexpr uint8_t PIN_SPI_CS              = 5;
constexpr uint8_t PIN_ANALOG_IN           = 34;  // ADC1_CH6 (Giriş amaçlı, analog voltaj izleme)
#endif

// I2C Parametreleri
constexpr uint32_t I2C_BUS_FREQ_HZ        = 400000; // 400 kHz Fast-Mode
constexpr uint32_t I2C_TIMEOUT_MS         = 25;     // Veriyolu zaman aşımı

constexpr float   ADC_VREF                = 3.30f;
constexpr float   ADC_MAX_COUNTS          = 4095.0f; // 12-Bit ADC Tam Skala
constexpr float   ADC_VOLTAGE_DIVIDER_RATIO = 2.0f;  // Harici gerilim bölücü oranı

// Seri Haberleşme
constexpr uint32_t SERIAL_BAUD_RATE       = 115200;

// =============================================================================
// 3. IMU (MPU6050 / MPU9250 UYUMLU) YAZMAÇ HARİTASI
// =============================================================================
constexpr uint8_t IMU_I2C_PRIMARY_ADDR    = 0x68; // AD0 = GND
constexpr uint8_t IMU_I2C_SECONDARY_ADDR  = 0x69; // AD0 = VCC
constexpr uint8_t IMU_REG_WHO_AM_I        = 0x75; // Kimlik yazmacı (Beklenen: 0x68 veya 0x71)
constexpr uint8_t IMU_REG_PWR_MGMT_1      = 0x6B; // Güç yönetimi (0x00 ile uyandırılır)
constexpr uint8_t IMU_REG_ACCEL_CONFIG    = 0x1C; // İvmeölçer hassasiyet yapılandırması
constexpr uint8_t IMU_REG_GYRO_CONFIG     = 0x1B; // Jiroskop hassasiyet yapılandırması
constexpr uint8_t IMU_REG_ACCEL_XOUT_H    = 0x3B; // 6-bayt ivme veri bloğu başlangıcı
constexpr uint8_t IMU_REG_TEMP_OUT_H      = 0x41; // 2-bayt sıcaklık veri bloğu
constexpr uint8_t IMU_REG_GYRO_XOUT_H     = 0x43; // 6-bayt jiroskop veri bloğu

// Beklenen Donanım Kimlikleri
constexpr uint8_t IMU_EXPECTED_CHIP_ID_1  = 0x68; // MPU-6050
constexpr uint8_t IMU_EXPECTED_CHIP_ID_2  = 0x71; // MPU-9250
constexpr uint8_t IMU_EXPECTED_CHIP_ID_3  = 0x70; // MPU-6500

// =============================================================================
// 4. FreeRTOS GÖREV VE ÇEKİRDEK YAPILANDIRMASI
// =============================================================================
// Çekirdek Atamaları (Dual-Core Xtensa LX6 veya Single-Core ESP32-C6/C3 RISC-V)
#if defined(CONFIG_FREERTOS_UNICORE) || defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ARDUINO_ESP32C6_DEV) || defined(CONFIG_IDF_TARGET_ESP32C3) || defined(CONFIG_IDF_TARGET_ESP32S2) || (defined(portNUM_PROCESSORS) && portNUM_PROCESSORS == 1)
constexpr int CORE_0_ACQUISITION          = 0;
constexpr int CORE_1_ESTIMATION           = 0;
#elif defined(portNUM_PROCESSORS) && portNUM_PROCESSORS > 1
constexpr int CORE_0_ACQUISITION          = 0;
constexpr int CORE_1_ESTIMATION           = 1;
#else
constexpr int CORE_0_ACQUISITION          = 0;
constexpr int CORE_1_ESTIMATION           = 0;
#endif

// Görev Öncelikleri (Daha yüksek sayı = daha yüksek öncelik)
constexpr uint32_t PRIO_TASK_ACQUISITION  = 5; // Sert gerçek zamanlı sensör örnekleme
constexpr uint32_t PRIO_TASK_FUSION       = 4; // Matris durum kestirimi ve filtre
constexpr uint32_t PRIO_TASK_CLI          = 2; // Seri arayüz ve kullanıcı etkileşimi

// Görev Yığın (Stack) Boyutları (ESP-IDF FreeRTOS için Bayt cinsinden)
constexpr uint32_t STACK_ACQUISITION_WORDS = 8192;
constexpr uint32_t STACK_FUSION_WORDS      = 10240;
constexpr uint32_t STACK_CLI_WORDS         = 6144;

// Kuyruk ve Örnekleme Zamanlaması
constexpr uint32_t SENSOR_QUEUE_LENGTH     = 10;
constexpr uint32_t SENSOR_SAMPLE_RATE_HZ   = 100; // 100 Hz örnekleme (dt = 10 ms)
constexpr uint32_t SENSOR_PERIOD_MS        = 1000 / SENSOR_SAMPLE_RATE_HZ;
constexpr uint32_t TELEMETRY_RATE_HZ       = 10;  // 10 Hz CLI akış hızı

// =============================================================================
// 5. HESAPLAMA MATRİS VE SAYISAL LİMİT SABİTLERİ
// =============================================================================
constexpr size_t MATRIX_MAX_DIM            = 4;   // 4x4 Durum kovaryans matrisi
constexpr size_t STATE_DIM                 = 3;   // [Roll, Pitch, Yaw] veya [Ax, Ay, Az]
constexpr size_t SENSOR_DIM                = 3;

// Sayısal Doğrulama ve Eşitlik Toleransları
constexpr float MATRIX_EPSILON             = 1e-4f;
constexpr float MATRIX_SINGULAR_DET_TOL    = 1e-6f; // Determinant bu eşiğin altındaysa matris tekildir (singular)
constexpr float VALUE_LOWER_BOUND          = -500.0f;
constexpr float VALUE_UPPER_BOUND          = 500.0f;
constexpr float ACC_G_NORM_REF             = 9.80665f; // Standart yerçekimi ivmesi

// Kovaryans ve Kalman Gürültü Kovaryans Varsayılanları
constexpr float DEFAULT_PROCESS_NOISE_Q    = 1e-3f; // Süreç gürültüsü kovaryansı q
constexpr float DEFAULT_MEAS_NOISE_R       = 1e-2f; // Ölçüm gürültüsü kovaryansı r
constexpr float DEFAULT_STATE_P_INIT       = 1.0f;  // Başlangıç kestirim belirsizliği

// =============================================================================
// 6. HATA TESPİT VE İZOLASYONU (FDI - FAULT DETECTION & ISOLATION)
// =============================================================================
constexpr size_t RING_BUFFER_CAPACITY      = 16;   // Kayan pencere tampon boyutu
constexpr uint8_t FDI_MAX_STUCK_SAMPLES    = 15;   // Sensör donma arızası eşik sayısı (150 ms)
constexpr float   FDI_OUTLIER_SIGMA_GATE   = 3.0f; // 3-Sigma aykırı değer reddi eşiği

// =============================================================================
// 7. BATARYA VE TP4056 ŞARJ İZLEME SABİTLERİ
// =============================================================================
constexpr float BATTERY_DIVIDER_RATIO    = 2.0f;  // Voltaj bölücü katsayısı (örn. 100k + 100k)
constexpr float BATTERY_MAX_VOLTAGE      = 4.20f; // Tam dolu Li-Po / Li-Ion hücre voltajı (100%)
constexpr float BATTERY_NOMINAL_VOLTAGE  = 3.70f; // Nominal hücre voltajı (~25-30%)
constexpr float BATTERY_MIN_VOLTAGE      = 3.20f; // Boş/Kritik hücre voltajı (0%)
constexpr float BATTERY_CHARGING_THRESH  = 4.08f; // Şarj tespiti için voltaj eşiği
constexpr float   FDI_MAX_ACC_VALID_NORM   = 25.0f;// Maksimum kabul edilebilir darbe ivmesi (m/s^2)
constexpr float   FDI_MIN_ACC_VALID_NORM   = 2.0f; // Serbest düşüş / aşırı düşük norm eşiği
constexpr float   FDI_MAX_GYRO_VALID_DPS   = 2000.0f; // Maksimum jiroskop saturasyon eşiği
constexpr uint32_t FDI_MAX_ALLOWED_JITTER_US= 4000;// Maksimum tolere edilen dt zaman kayması (4 ms)

// =============================================================================
// 7. SENTETİK MODEL VE HATA ENJEKSİYON (FAULT INJECTION) TİPLERİ
// =============================================================================
enum class InjectedFault : uint8_t {
    NONE = 0,
    STUCK_VALUE,       // Sensör değerleri dondurulur (stuck-at fault)
    NOISE_BURST,       // Yüksek genlikli darbe gürültüsü eklenir
    BUS_DEADLOCK,      // I2C veriyolu kilitlenmesi simüle edilir
    NAN_INJECTION      // Kasıtlı NaN/Inf sayısal zehirleme yapılır
};

#endif // PINS_AND_CONSTANTS_H
