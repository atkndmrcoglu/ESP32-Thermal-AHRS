#include <Arduino.h>
#include "config/pins_and_constants.h"
#include "hardware/mlx90614_driver.h"
#include "math/matrix_validator.h"

using namespace uav_thermal;

namespace {

Mlx90614Driver g_sensor;
MatrixValidator g_matrix;
ThermalReading g_lastReading;
uint32_t g_lastSampleMs = 0;

void printCommandMenu() {
    Serial.println("[OK] Komutlar: [r] Olcum+Matris | [t] Matris Testleri | [m] Mock Ac/Kapat | [c] 32x24 Uyumluluk | [s] Durum Ozeti");
}

void printReadingLine(const ThermalReading& r) {
    Serial.printf("%s t=%lu ms | Amb=%.2f C | Obj=%.2f C | Kaynak=%s | %s\n",
                  r.statusTag,
                  static_cast<unsigned long>(r.timestampMs),
                  r.ambientC,
                  r.objectC,
                  r.isMock ? "MOCK(tek-nokta)" : "MLX90614(tek-nokta)",
                  r.note);
}

void printMatrixSummary(const MatrixStats& s) {
    Serial.printf("[OK] Matris (%ux%u, dolu=%u) | Boyut=%s | Sonlu=%s | Min=%.2f C | Max=%.2f C | Ort=%.2f C | Iz=%.2f\n",
                  static_cast<unsigned>(s.rows),
                  static_cast<unsigned>(s.cols),
                  static_cast<unsigned>(s.sampleCount),
                  s.dimensionOk ? "OK" : "HATA",
                  s.finiteOk ? "OK" : "NaN/Inf",
                  s.minVal,
                  s.maxVal,
                  s.meanVal,
                  s.traceVal);
}

void takeSampleAndReport(bool verboseMatrix) {
    g_lastReading = g_sensor.readTemperature();
    if (g_lastReading.valid) {
        g_matrix.pushSample(g_lastReading.objectC);
    }

    printReadingLine(g_lastReading);

    if (verboseMatrix) {
        const MatrixStats stats = g_matrix.analyzeSlidingMatrix();
        g_matrix.printSlidingMatrix();
        printMatrixSummary(stats);
    }
}

void printStatusSummary() {
    const MatrixStats stats = g_matrix.analyzeSlidingMatrix();
    Serial.println("============================================================");
    Serial.println("[OK] IHA Termal Modul - Sistem Durum Ozeti");
    Serial.println("  MCU         : nanoESP32-C6 v1.0 (Arduino / C++17)");
    Serial.println("  Sensor Tipi : GY-906 MLX90614 (TEK NOKTA IR, 32x24 kamera DEGIL)");
    Serial.printf("  I2C Pinleri : SDA=GPIO %d, SCL=GPIO %d (%lu Hz)\n",
                  I2C_SDA_PIN,
                  I2C_SCL_PIN,
                  static_cast<unsigned long>(I2C_CLOCK_HZ));
    Serial.printf("  I2C Durumu  : %s\n", g_sensor.isI2CReady() ? "BASLATILDI" : "HATA");
    Serial.printf("  Donanim     : %s\n", g_sensor.isHardwareReady() ? "MLX90614 HAZIR (0x5A)" : "BULUNAMADI (Fallback aktif)");
    Serial.printf("  Mock Modu   : %s\n", g_sensor.isMockMode() ? "ZORUNLU ACIK" : "OTOMATIK (Gercek oncelikli)");
    Serial.printf("  Okuma/Mock  : Toplam=%lu | Fallback=%lu\n",
                  static_cast<unsigned long>(g_sensor.getReadCount()),
                  static_cast<unsigned long>(g_sensor.getFallbackCount()));
    printMatrixSummary(stats);
    printCommandMenu();
    Serial.println("============================================================");
}

void handleSerialCommand(char cmd) {
    switch (cmd) {
        case 'r':
        case 'R':
            takeSampleAndReport(true);
            break;

        case 't':
        case 'T':
            MatrixValidator::runReferenceTests(MATRIX_TEST_EPSILON);
            break;

        case 'm':
        case 'M':
            g_sensor.setMockMode(!g_sensor.isMockMode());
            break;

        case 'c':
        case 'C':
#if COMPAT_32X24_MOCK
            if (!g_lastReading.valid) {
                g_lastReading = g_sensor.readTemperature();
            }
            MatrixValidator::runCompat32x24Check(g_lastReading.objectC,
                                                 g_lastReading.ambientC,
                                                 g_lastReading.isMock);
#else
            Serial.println("[WARN] COMPAT_32X24_MOCK derleme bayragi kapali.");
#endif
            break;

        case 's':
        case 'S':
            printStatusSummary();
            break;

        default:
            if (cmd != '\r' && cmd != '\n' && cmd != ' ') {
                Serial.printf("[WARN] Bilinmeyen komut: '%c'\n", cmd);
                printCommandMenu();
            }
            break;
    }
}

}  // namespace

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    // USB-CDC seri portun acilmasi icin kisa bekleme (sistemi kilitlemez)
    delay(1200);

    Serial.println();
    Serial.println("============================================================");
    Serial.println("[OK] IHA Termal Modul Baslatiliyor (nanoESP32-C6 v1.0)");
    Serial.println("[OK] Sensor: GY-906 MLX90614 (Tek Nokta IR) | I2C: SDA=6, SCL=7");
    Serial.println("============================================================");

    g_sensor.begin();
    MatrixValidator::runReferenceTests(MATRIX_TEST_EPSILON);
    takeSampleAndReport(true);
    printCommandMenu();

    g_lastSampleMs = millis();
}

void loop() {
    while (Serial.available() > 0) {
        const char cmd = static_cast<char>(Serial.read());
        handleSerialCommand(cmd);
    }

    const uint32_t nowMs = millis();
    if (nowMs - g_lastSampleMs >= SAMPLE_INTERVAL_MS) {
        g_lastSampleMs = nowMs;
        takeSampleAndReport(false);
    }
}
