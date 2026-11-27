#if __has_include(<Arduino.h>)
    #include <Arduino.h>
#elif defined(ARDUINO)
    #include <Arduino.h>
#else
    #include <cstdint>
    #include <cstddef>
    #include <cstdio>
    #include <cmath>
    #include <chrono>
    #define F(x) x
    struct HostSerial {
        void begin(uint32_t) {}
        int available() { return 0; }
        int read() { return -1; }
        template<typename T> void print(T val) { (void)val; }
        template<typename T> void println(T val) { (void)val; }
        void println() {}
        template<typename... Args> void printf(const char* fmt, Args... args) { (void)fmt; }
    };
    static HostSerial Serial;
    struct HostESP {
        uint32_t getFreeHeap() { return 250000; }
        uint32_t getCpuFreqMHz() { return 240; }
    };
    static HostESP ESP;
    static inline void delay(uint32_t) {}
    static inline uint32_t millis() { return 0; }
    static inline uint32_t micros() { return 0; }
    static inline uint32_t esp_get_minimum_free_heap_size() { return 250000; }
#endif

#if (defined(ESP32) || defined(ARDUINO_ARCH_ESP32)) && (__has_include(<freertos/FreeRTOS.h>) || __has_include("freertos/FreeRTOS.h"))
    #if __has_include(<freertos/FreeRTOS.h>)
        #include <freertos/FreeRTOS.h>
        #include <freertos/task.h>
        #include <freertos/queue.h>
        #include <freertos/semphr.h>
    #else
        #include "freertos/FreeRTOS.h"
        #include "freertos/task.h"
        #include "freertos/queue.h"
        #include "freertos/semphr.h"
    #endif
    #include "esp_system.h"
    #define HAS_FREERTOS 1
#else
    #define HAS_FREERTOS 0
    typedef void* QueueHandle_t;
    typedef void* SemaphoreHandle_t;
    typedef uint32_t TickType_t;
    typedef int32_t BaseType_t;
    typedef uint32_t UBaseType_t;
    typedef void* TaskHandle_t;
    typedef void (*TaskFunction_t)(void*);
    #ifndef pdTRUE
        #define pdTRUE 1
        #define pdFALSE 0
    #endif
    #ifndef pdMS_TO_TICKS
        #define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
    #endif
    static inline TickType_t xTaskGetTickCount() { return 0; }
    static inline void vTaskDelay(TickType_t ticks) { (void)ticks; }
    static inline void vTaskDelayUntil(TickType_t* prev, TickType_t inc) { (void)prev; (void)inc; }
    static inline BaseType_t xQueueSend(QueueHandle_t q, const void* item, TickType_t wait) { (void)q; (void)item; (void)wait; return pdTRUE; }
    static inline BaseType_t xQueueReceive(QueueHandle_t q, void* buf, TickType_t wait) { (void)q; (void)buf; (void)wait; return pdTRUE; }
    static inline BaseType_t xSemaphoreTake(SemaphoreHandle_t s, TickType_t wait) { (void)s; (void)wait; return pdTRUE; }
    static inline BaseType_t xSemaphoreGive(SemaphoreHandle_t s) { (void)s; return pdTRUE; }
    static inline QueueHandle_t xQueueCreate(UBaseType_t len, UBaseType_t sz) { (void)len; (void)sz; static int d=0; return (QueueHandle_t)&d; }
    static inline SemaphoreHandle_t xSemaphoreCreateMutex() { static int d=0; return (SemaphoreHandle_t)&d; }
    static inline BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn, const char* name, uint32_t stk, void* param, UBaseType_t prio, TaskHandle_t* handle, BaseType_t core) {
        (void)fn; (void)name; (void)stk; (void)param; (void)prio; (void)handle; (void)core; return pdTRUE;
    }
#endif

#include "config/pins_and_constants.h"
#include "hardware/hw_interfaces.h"
#include "hardware/thermal_camera.h"
#include "hardware/ble_telemetry.h"
#include "math/matrix_engine.h"
#include "core/state_estimator.h"
#include "web/embedded_web_server.h"

/**
 * @file main.cpp
 * @brief ESP32 Çift Çekirdekli FreeRTOS Durum Kestirimi, Termal Isı Haritası, BLE ve Web Sunucusu
 * 
 * Çekirdek 0: 100 Hz Sensör Örnekleme & 24x32 IR Termal Kamera Motoru (Task_Acquisition)
 * Çekirdek 1: Matris Durum Kestirimi, FDI, Wi-Fi Web Server ve Bluetooth 5.0 LE Telemetri
 */

// Global Örnekler
HardwareManager          g_hwManager;
ThermalCameraManager     g_thermalManager;
StateEstimator           g_estimator;
EmbeddedWebServerManager g_webServer;
BleTelemetryManager      g_bleManager;

#if HAS_FREERTOS
QueueHandle_t     g_sensorQueue = nullptr;
SemaphoreHandle_t g_stateMutex = nullptr;
#endif

// Paylaşılan Durum Bilgisi
EstimatedState  g_latestState;
SensorPacket    g_latestPacket;
bool            g_continuousStream = false;
bool            g_dashboardMode = false;
bool            g_csvMode = false;
uint32_t        g_cycleCount = 0;

// Fonksiyon Bildirimleri
void printBanner();
void printHelpMenu();
void printFaultMenu();
void printSystemStatus();
void printWebStatus();
void executeSingleCycleInspection();
void renderDashboard();
void processCommand(char cmd);

#if HAS_FREERTOS
// =============================================================================
// FreeRTOS Görevleri
// =============================================================================

// Çekirdek 0: Sert Gerçek Zamanlı 100 Hz Sensör Örnekleme ve Termal Akış
void Task_Acquisition(void* pvParameters) {
    (void)pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(SENSOR_PERIOD_MS);

    for (;;) {
        vTaskDelayUntil(&xLastWakeTime, xFrequency);

        SensorPacket packet;
        if (g_hwManager.readSensors(packet)) {
            if (g_sensorQueue != nullptr) {
                xQueueSend(g_sensorQueue, &packet, 0);
            }
        }
    }
}

// Çekirdek 1: Matris Durum Kestirimi, FDI ve HTTP Web İstemci Yönetimi
void Task_Estimation(void* pvParameters) {
    (void)pvParameters;
    SensorPacket rxPacket;

    for (;;) {
        if (xQueueReceive(g_sensorQueue, &rxPacket, pdMS_TO_TICKS(10)) == pdTRUE) {
            EstimatedState state = g_estimator.update(rxPacket);

            if (g_stateMutex != nullptr && xSemaphoreTake(g_stateMutex, pdMS_TO_TICKS(5)) == pdTRUE) {
                g_latestState = state;
                g_latestPacket = rxPacket;
                g_cycleCount++;
                xSemaphoreGive(g_stateMutex);
            }

            // Durum LED'i kalp atışı
            if (rxPacket.sample_index % SENSOR_SAMPLE_RATE_HZ == 0) {
                g_hwManager.toggleStatusLed();
            }

            // Telemetri Akışı
            if (g_continuousStream && (rxPacket.sample_index % (SENSOR_SAMPLE_RATE_HZ / TELEMETRY_RATE_HZ) == 0)) {
                if (g_csvMode) {
                    Serial.printf("%.2f,%.2f,%.2f,%.3f,%.4f\n",
                                  state.roll_deg, state.pitch_deg, state.yaw_deg,
                                  state.est_acc_norm, state.rolling_variance);
                } else if (g_dashboardMode) {
                    renderDashboard();
                } else {
                    g_estimator.printStateTelemetry(state);
                }
            }
        }

        // Web İstemcilerini Yönet (HTTP / API istekleri)
        g_webServer.handleClient();

        // Tek çekirdekli sistemlerde IDLE görevi ve CLI (loop) için CPU zamanı bırak
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}
#endif

// =============================================================================
// Kurulum (Setup)
// =============================================================================
void setup() {
    Serial.begin(115200);
#if defined(ARDUINO) && defined(ESP32)
    Serial.setTxTimeoutMs(10);
#endif
    delay(500);
    while (!Serial && millis() < 2000);
    printBanner();
    Serial.println(F("\n>>> ESP32-C6 SISTEM BASLATILIYOR <<<\n"));

    // 1. Donanım Arayüzlerini Başlat
    g_hwManager.begin();

    // 2. 24x32 Termal Kamera Motorunu Başlat
    g_thermalManager.begin();

    // 3. Durum Kestiriciyi Başlat
    g_estimator.init();

    // 4. Wi-Fi SoftAP ve Gömülü Web Sunucusunu Başlat
    g_webServer.begin(&g_thermalManager, &g_estimator, &g_hwManager);

    // 5. Bluetooth 5.0 Low Energy (BLE) Telemetri Sunucusunu Başlat
    g_bleManager.begin();

    // 6. Açılış Matematiksel ve Sayısal Doğrulama Paketi
    Serial.println(F("[INIT] 8 Aşamalı Matris Cebri ve Sayısal Doğrulama Testi Yürütülüyor..."));
    TestSummary testSummary = MatrixEngine::runValidationSuite();
    if (testSummary.passed_tests == testSummary.total_tests) {
        Serial.printf("[OK]   Tüm testler (%u/%u) başarıyla geçti (%lu us).\n",
                      testSummary.passed_tests, testSummary.total_tests, testSummary.duration_us);
    } else {
        Serial.printf("[WARN] Bazı testler başarısız oldu! (%u/%u)\n",
                      testSummary.passed_tests, testSummary.total_tests);
    }

#if HAS_FREERTOS
    // 6. FreeRTOS Kuyruk ve Semafor Tahsisi
    g_sensorQueue = xQueueCreate(SENSOR_QUEUE_LENGTH, sizeof(SensorPacket));
    g_stateMutex  = xSemaphoreCreateMutex();

    if (g_sensorQueue == nullptr || g_stateMutex == nullptr) {
        Serial.println(F("[CRIT] FreeRTOS bellek tahsis hatası!"));
        while (1) { delay(1000); }
    }

    // 7. Çift Çekirdekli Görevlerin Başlatılması
    xTaskCreatePinnedToCore(
        Task_Acquisition,
        "Task_Acq",
        STACK_ACQUISITION_WORDS,
        nullptr,
        PRIO_TASK_ACQUISITION,
        nullptr,
        CORE_0_ACQUISITION
    );

    xTaskCreatePinnedToCore(
        Task_Estimation,
        "Task_Est",
        STACK_FUSION_WORDS,
        nullptr,
        PRIO_TASK_FUSION,
        nullptr,
        CORE_1_ESTIMATION
    );

    Serial.println(F("[OK]   FreeRTOS Çift Çekirdekli Görevler ve Web Sunucusu Başlatıldı."));
#endif

    printWebStatus();
    printHelpMenu();
}

// =============================================================================
// Döngü (Loop) - CLI Kullanıcı Etkileşimi
// =============================================================================
void loop() {
    static uint32_t lastHeartbeat = 0;
    if (millis() - lastHeartbeat >= 1000) {
        lastHeartbeat = millis();
        Serial.printf("[HEARTBEAT] ESP32-C6 Aktif | Uptime: %lu s | Free Heap: %u B\n",
                      static_cast<unsigned long>(millis() / 1000),
                      static_cast<unsigned int>(ESP.getFreeHeap()));
    }

#if !HAS_FREERTOS
    // RTOS olmayan ortamlarda istemcileri döngüde işlet
    g_webServer.handleClient();
#endif

    // BLE Telemetri Güncellemesi (Bağlı Bluetooth istemcisi varsa 5 Hz akış)
    if (g_bleManager.isConnected()) {
        ThermalFrame thFrame;
        g_thermalManager.readFrame(thFrame);
        g_bleManager.updateTelemetry(g_latestState, thFrame, g_hwManager.getBatteryVoltage(), g_hwManager.getBatteryPercentage());
    }

    if (Serial.available() > 0) {
        char c = static_cast<char>(Serial.read());
        if (c != '\r' && c != '\n' && c != ' ') {
            processCommand(c);
        }
    }
    delay(10);
}

void processCommand(char cmd) {
    switch (cmd) {
        case 'r':
        case 'R':
            executeSingleCycleInspection();
            break;

        case 't':
        case 'T':
            MatrixEngine::runValidationSuite();
            break;

        case 'w':
        case 'W':
            printWebStatus();
            break;

        case 'b':
        case 'B':
            Serial.println(F("\n================= BATARYA & TP4056 ŞARJ DURUMU ================="));
            Serial.printf(" Li-Po Hücre Voltajı     : %.2f Volt\n", g_hwManager.getBatteryVoltage());
            Serial.printf(" Doluluk Oranı           : %%%u\n", g_hwManager.getBatteryPercentage());
            Serial.printf(" Şarj / Güç Durumu       : %s\n", g_hwManager.getBatteryStatusString());
            Serial.printf(" TP4056 Şarj Algılandı   : %s\n", g_hwManager.isBatteryCharging() ? "EVET (Şarj Devam Ediyor ⚡)" : "HAYIR (Pilden Besleniyor 🔋)");
            Serial.println(F("=================================================================\n"));
            break;

        case 'f':
        case 'F':
            printFaultMenu();
            break;

        case '0':
            g_hwManager.setInjectedFault(InjectedFault::NONE);
            g_hwManager.setFaultLed(false);
            Serial.println(F("\n[FAULT] Arıza enjeksiyonu temizlendi: NOMINAL"));
            break;

        case '1':
            g_hwManager.setInjectedFault(InjectedFault::STUCK_VALUE);
            Serial.println(F("\n[FAULT] Kasıtlı Donma (Stuck-At) Arızası Enjekte Edildi!"));
            break;

        case '2':
            g_hwManager.setInjectedFault(InjectedFault::NOISE_BURST);
            Serial.println(F("\n[FAULT] Kasıtlı Yüksek Genlikli Gürültü Darbesi Enjekte Edildi!"));
            break;

        case '3':
            g_hwManager.setInjectedFault(InjectedFault::BUS_DEADLOCK);
            Serial.println(F("\n[FAULT] Kasıtlı I2C Veriyolu Kilitlenmesi Enjekte Edildi!"));
            break;

        case '4':
            g_hwManager.setInjectedFault(InjectedFault::NAN_INJECTION);
            Serial.println(F("\n[FAULT] Kasıtlı NaN/Inf Sayısal Zehirleme Enjekte Edildi!"));
            break;

        case 'm':
        case 'M': {
            bool next = !g_hwManager.isMockMode();
            g_hwManager.setMockMode(next);
            g_thermalManager.setMockMode(next);
            break;
        }

        case 's':
        case 'S':
            printSystemStatus();
            break;

        case 'c':
        case 'C':
            g_continuousStream = !g_continuousStream;
            g_dashboardMode = false;
            Serial.printf("\n[STREAM] Sürekli Telemetri Akışı -> %s\n",
                          g_continuousStream ? "BAŞLATILDI" : "DURDURULDU");
            break;

        case 'd':
        case 'D':
            g_dashboardMode = !g_dashboardMode;
            g_continuousStream = g_dashboardMode;
            Serial.printf("\n[DASHBOARD] VT100 HUD Modu -> %s\n",
                          g_dashboardMode ? "AÇIK" : "KAPALI");
            break;

        case 'p':
        case 'P':
            g_csvMode = !g_csvMode;
            Serial.printf("\n[PLOTTER] CSV Plotter Formatı -> %s\n",
                          g_csvMode ? "AÇIK" : "KAPALI");
            break;

        case 'h':
        case 'H':
        case '?':
            printHelpMenu();
            break;

        default:
            Serial.printf("[WARN] Tanımsız komut: '%c'. Yardım için 'h' tuşlayınız.\n", cmd);
            break;
    }
}

void executeSingleCycleInspection() {
    Serial.println(F("\n================= TEK DÖNGÜ DERİNLEMESİNE DENETİM ================="));
    SensorPacket p = g_latestPacket;
    EstimatedState s = g_latestState;

    ThermalFrame tf;
    g_thermalManager.readFrame(tf);

    Serial.printf(" Örnek İndeksi         : #%u (Zaman: %lu us)\n",
                  static_cast<unsigned int>(p.sample_index),
                  static_cast<unsigned long>(p.timestamp_us));
    Serial.printf(" IMU Veri Kaynağı      : %s\n", p.is_mock ? "MOCK (Sentetik 6-DOF Motoru)" : "FİZİKSEL I2C");
    Serial.printf(" Termal Kamera Kaynağı : %s (24x32 IR Matrisi)\n", tf.is_mock ? "MOCK (Dinamik Hedef Simülasyonu)" : "FİZİKSEL MLX90640");
    Serial.printf(" Termal Sıcaklıklar    : Min: %.1f °C | Ort: %.1f °C | Max: %.1f °C\n",
                  tf.min_temp, tf.mean_temp, tf.max_temp);
    Serial.printf(" Hotspot / Coldspot    : Sıcak:[%u,%u] | Soğuk:[%u,%u] | İzoterm:%s\n",
                  tf.hotspot_x, tf.hotspot_y, tf.coldspot_x, tf.coldspot_y,
                  tf.isotherm_alert ? "[ALARM! YÜKSEK SICAKLIK]" : "[NOMINAL]");
    Serial.printf(" Kestirilen Euler      : Roll: %6.2f° | Pitch: %6.2f° | Yaw: %6.2f°\n",
                  s.roll_deg, s.pitch_deg, s.yaw_deg);
    Serial.printf(" FDI Durum Kodu        : %u | Güvenilirlik: %s\n",
                  static_cast<uint8_t>(s.fdi_code), s.is_reliable ? "GÜVENİLİR [OK]" : "ŞÜPHELİ [WARN]");
    Serial.println(F("===================================================================\n"));
}

void renderDashboard() {
    Serial.print("\033[H\033[J");
    Serial.println(F("╔══════════════════════════════════════════════════════════════════════╗"));
    Serial.println(F("║     ESP32 DUAL-CORE TERMAL ISI HARİTASI & AHRS CANLI HUD             ║"));
    Serial.println(F("╠══════════════════════════════════════════════════════════════════════╣"));
    Serial.printf("║ Döngü: #%-8u │ Uptime: %-6lu s │ Free Heap: %-6u B │ CPU: %3u MHz ║\n",
                  static_cast<unsigned int>(g_cycleCount),
                  static_cast<unsigned long>(millis() / 1000),
                  static_cast<unsigned int>(ESP.getFreeHeap()),
                  static_cast<unsigned int>(ESP.getCpuFreqMHz()));
    Serial.println(F("╟──────────────────────────────────────────────────────────────────────╢"));
    Serial.printf("║ YÖNELİM  │ Roll: %7.2f°   │ Pitch: %7.2f°   │ Yaw: %7.2f°     ║\n",
                  g_latestState.roll_deg, g_latestState.pitch_deg, g_latestState.yaw_deg);
    
    ThermalFrame tf;
    g_thermalManager.readFrame(tf);
    Serial.printf("║ TERMAL   │ Min: %5.1f°C     │ Ort: %5.1f°C     │ Max: %5.1f°C     ║\n",
                  tf.min_temp, tf.mean_temp, tf.max_temp);
    Serial.printf("║ HOTSPOT  │ X: %-2u, Y: %-2u       │ İzoterm Alarmı  │ %-16s ║\n",
                  tf.hotspot_x, tf.hotspot_y, tf.isotherm_alert ? "ALARM (AŞIRI ISI)" : "NOMINAL");
    Serial.println(F("╟──────────────────────────────────────────────────────────────────────╢"));
    Serial.printf("║ Wi-Fi Web: http://%-16s │ SSID: %-22s ║\n",
                  g_webServer.getIpAddress(), g_webServer.getSsid());
    Serial.println(F("╚══════════════════════════════════════════════════════════════════════╝"));
}

void printWebStatus() {
    Serial.println(F("\n================= CANLI TERMAL WEB SUNUCUSU ================="));
    Serial.println(F(" Bilgisayar veya akıllı telefonunuzdan bağlanmak için:"));
    Serial.printf(" 1. Wi-Fi Ağına Bağlanın : '%s'\n", g_webServer.getSsid());
    Serial.println(F("    Wi-Fi Şifresi        : '22051806'"));
    Serial.printf(" 2. Tarayıcıdan Açın     : http://%s\n", g_webServer.getIpAddress());
    Serial.println(F("-------------------------------------------------------------"));
    Serial.println(F(" Bilgisayardan harici web arayüzünü çalıştırmak için:"));
    Serial.println(F(" -> Proje dizininde: python3 web/server.py 8080"));
    Serial.println(F("=============================================================\n"));
}

void printSystemStatus() {
    Serial.println(F("\n===================== SİSTEM TELEMETRİSİ ====================="));
    Serial.printf(" Yazılım Versiyonu       : v%d.%d-%s\n", FW_VERSION_MAJOR, FW_VERSION_MINOR, FW_BUILD_REVISION);
    Serial.printf(" Uptime                  : %lu saniye\n", static_cast<unsigned long>(millis() / 1000));
    Serial.printf(" CPU Saat Frekansı       : %u MHz\n", static_cast<unsigned int>(ESP.getCpuFreqMHz()));
    Serial.printf(" Mevcut Boş Heap         : %u Bayt\n", static_cast<unsigned int>(ESP.getFreeHeap()));
#if HAS_FREERTOS
    Serial.printf(" Minimum Boş Heap Su İzi : %u Bayt\n", static_cast<unsigned int>(esp_get_minimum_free_heap_size()));
#else
    Serial.printf(" Minimum Boş Heap Su İzi : %u Bayt\n", static_cast<unsigned int>(ESP.getFreeHeap()));
#endif
    Serial.printf(" Reddedilen Aykırı Veri  : %u adet (3-Sigma Filtresi)\n", static_cast<unsigned int>(g_estimator.getOutlierRejectionCount()));

    g_hwManager.printDiagnostics();
    printWebStatus();
    Serial.println(F("==============================================================\n"));
}

void printFaultMenu() {
    Serial.println(F("\n╔═══════════════════════════════════════════════════════════════════╗"));
    Serial.println(F("║                CANLI ARIZA ENJEKSİYON (FDI) MENÜSÜ                ║"));
    Serial.println(F("╠═══════════════════════════════════════════════════════════════════╣"));
    Serial.println(F("║  0 : Arızaları Temizle (Nominal Çalışma Modu)                     ║"));
    Serial.println(F("║  1 : Sensör Donması (Stuck-At Fault) Enjekte Et                   ║"));
    Serial.println(F("║  2 : Yüksek Genlikli Gürültü Darbesi (Noise Spike) Enjekte Et    ║"));
    Serial.println(F("║  3 : I2C Veriyolu Kilitlenmesi (Bus Deadlock) Enjekte Et          ║"));
    Serial.println(F("║  4 : NaN/Inf Sayısal Zehirleme Enjekte Et                         ║"));
    Serial.println(F("╚═══════════════════════════════════════════════════════════════════╝"));
    Serial.print(F("Seçiminiz (0-4) > "));
}

void printBanner() {
    Serial.println(F("\n**************************************************************************"));
    Serial.println(F("*  ESP32 DUAL-CORE AHRS & 24x32 TERMAL ISI HARİTASI WEB SİSTEMİ (v2.4)   *"));
    Serial.println(F("*      FDI / FreeRTOS 100 Hz / Wi-Fi SoftAP / Bilinear Web Canvas        *"));
    Serial.println(F("**************************************************************************"));
}

void printHelpMenu() {
    Serial.println(F("\n[ETKİLEŞİMLİ KOMUT LİSTESİ]"));
    Serial.println(F("  r : Tek döngü derinlemesine IMU, termal kamera ve matris raporu"));
    Serial.println(F("  t : 8 aşamalı matris cebri ve sayısal analiz test paketini koştur"));
    Serial.println(F("  b : Batarya seviyesi ve TP4056 şarj durumunu sorgula"));
    Serial.println(F("  w : Wi-Fi SoftAP ve Web Sunucusu bağlantı bilgilerini bas"));
    Serial.println(F("  f : Canlı arıza enjeksiyon menüsünü aç (0:Normal, 1:Stuck, 2:Spike, 3:Deadlock, 4:NaN)"));
    Serial.println(F("  d : VT100 Canlı Gösterge (HUD Dashboard) modunu aç / kapat"));
    Serial.println(F("  c : Sürekli canlı telemetri akışını başlat / durdur"));
    Serial.println(F("  p : Seri Çizici (Serial Plotter) için CSV modunu aç / kapat"));
    Serial.println(F("  m : Mock Simülasyonu ile Fiziksel Donanım modunu değiştir"));
    Serial.println(F("  s : Sistem sağlığı, FreeRTOS yığın izleri ve bellek telemetrisi"));
    Serial.println(F("  h : Bu yardım menüsünü görüntüle\n"));
    Serial.print(F("Komut bekliyor > "));
}
