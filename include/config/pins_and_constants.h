#pragma once

#include <cstddef>
#include <cstdint>

namespace uav_thermal {

// ============================================================================
// Donanim Pinleri ve Seri Haberlesme (nanoESP32-C6 v1.0)
// ============================================================================
constexpr int I2C_SDA_PIN = 6;
constexpr int I2C_SCL_PIN = 7;
constexpr uint32_t I2C_CLOCK_HZ = 100000;        // MLX90614 icin guvenli 100 kHz
constexpr uint8_t MLX90614_I2C_ADDR = 0x5A;      // GY-906 varsayilan 7-bit adres
constexpr uint32_t SERIAL_BAUD_RATE = 115200;

// ============================================================================
// Calisma Modu Bayraklari
// ============================================================================
// 1: Baslangicta mock aktif (veya sensor yoksa otomatik fallback her zaman calisir)
// 0: Baslangicta gercek MLX90614 okumayi dener, hata/yoklukta mock'a duser
#ifndef MOCK_SENSOR
#define MOCK_SENSOR 0
#endif

// 1: Eski MLX90640 (32x24) matris dogrulama/karsilastirma uyumluluk modunu acar
#ifndef COMPAT_32X24_MOCK
#define COMPAT_32X24_MOCK 1
#endif

// ============================================================================
// Sicaklik Sinirlari ve Esik Degerleri (Santigrat)
// ============================================================================
constexpr float TEMP_MIN_VALID_C = -40.0f;       // MLX90614 ortam alt siniri
constexpr float TEMP_MAX_VALID_C = 380.0f;       // MLX90614 nesne ust siniri
constexpr float TEMP_WARN_OBJECT_C = 45.0f;      // IHA termal anomali uyari esigi
constexpr float TEMP_CRIT_OBJECT_C = 65.0f;      // Kritik sicaklik esigi

// ============================================================================
// Zaman Pencereli Kayan Matris (N x M) ve Uyumluluk Boyutlari
// ============================================================================
// Tek noktali MLX90614 okumalarindan olusturulan 4x4 gecmis/tarama matrisi
constexpr size_t SLIDING_MATRIX_ROWS = 4;
constexpr size_t SLIDING_MATRIX_COLS = 4;
constexpr size_t SLIDING_MATRIX_SIZE = SLIDING_MATRIX_ROWS * SLIDING_MATRIX_COLS;

// Eski MLX90640 32x24 uyumluluk dogrulama boyutlari (yalnizca sentetik/mock)
constexpr size_t COMPAT_MLX90640_ROWS = 24;
constexpr size_t COMPAT_MLX90640_COLS = 32;
constexpr size_t COMPAT_MLX90640_SIZE = COMPAT_MLX90640_ROWS * COMPAT_MLX90640_COLS;

// ============================================================================
// Zamanlama ve Dogrulama Sabitleri
// ============================================================================
constexpr uint32_t SAMPLE_INTERVAL_MS = 1000;    // Periyodik okuma periyodu (1 sn)
constexpr float MATRIX_TEST_EPSILON = 1e-3f;     // Referans testi toleransi

}  // namespace uav_thermal
