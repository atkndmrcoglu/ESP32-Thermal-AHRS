#include "math/matrix_validator.h"

#include <Arduino.h>
#include <cmath>
#include <limits>

namespace uav_thermal {

namespace {

bool approxEqual(float a, float b, float eps) {
    return std::isfinite(a) && std::isfinite(b) && (std::fabs(a - b) <= eps);
}

}  // namespace

MatrixValidator::MatrixValidator() {
    reset();
}

void MatrixValidator::reset() {
    for (size_t i = 0; i < SLIDING_MATRIX_SIZE; ++i) {
        slidingData_[i] = 0.0f;
    }
    filledCount_ = 0;
}

void MatrixValidator::pushSample(float valueC) {
    if (!std::isfinite(valueC)) {
        return;
    }

    if (filledCount_ < SLIDING_MATRIX_SIZE) {
        slidingData_[filledCount_] = valueC;
        ++filledCount_;
    } else {
        // Kayan pencere: en eski ornegi at, yeniyi sona ekle
        for (size_t i = 1; i < SLIDING_MATRIX_SIZE; ++i) {
            slidingData_[i - 1] = slidingData_[i];
        }
        slidingData_[SLIDING_MATRIX_SIZE - 1] = valueC;
    }
}

MatrixStats MatrixValidator::analyzeSlidingMatrix() const {
    if (filledCount_ == 0) {
        MatrixStats empty;
        empty.rows = SLIDING_MATRIX_ROWS;
        empty.cols = SLIDING_MATRIX_COLS;
        empty.dimensionOk = true;
        empty.finiteOk = true;
        return empty;
    }

    // Matris henuz tam dolmadiysa, dolu kisim uzerinden istatistik alirken
    // boyut kontrolunu koru.
    MatrixStats stats = analyzeBuffer(slidingData_,
                                      SLIDING_MATRIX_ROWS,
                                      SLIDING_MATRIX_COLS,
                                      SLIDING_MATRIX_ROWS,
                                      SLIDING_MATRIX_COLS);
    stats.sampleCount = filledCount_;
    return stats;
}

MatrixStats MatrixValidator::analyzeBuffer(const float* data,
                                           size_t rows,
                                           size_t cols,
                                           size_t expectedRows,
                                           size_t expectedCols) {
    MatrixStats stats;
    stats.rows = rows;
    stats.cols = cols;
    stats.dimensionOk = (data != nullptr) && (rows == expectedRows) && (cols == expectedCols) &&
                        (rows > 0) && (cols > 0);

    if (!stats.dimensionOk) {
        stats.finiteOk = false;
        return stats;
    }

    const size_t total = rows * cols;
    stats.sampleCount = total;
    stats.finiteOk = true;

    float minV = std::numeric_limits<float>::infinity();
    float maxV = -std::numeric_limits<float>::infinity();
    double sum = 0.0;

    for (size_t i = 0; i < total; ++i) {
        const float v = data[i];
        if (!std::isfinite(v)) {
            stats.finiteOk = false;
            continue;
        }
        if (v < minV) minV = v;
        if (v > maxV) maxV = v;
        sum += static_cast<double>(v);
    }

    if (stats.finiteOk) {
        stats.minVal = minV;
        stats.maxVal = maxV;
        stats.meanVal = static_cast<float>(sum / static_cast<double>(total));

        const size_t diagLen = (rows < cols) ? rows : cols;
        double trace = 0.0;
        for (size_t d = 0; d < diagLen; ++d) {
            trace += static_cast<double>(data[d * cols + d]);
        }
        stats.traceVal = static_cast<float>(trace);
    }

    return stats;
}

MatrixTestReport MatrixValidator::runReferenceTests(float epsilon) {
    MatrixTestReport report;
    report.totalCount = 4;
    report.passedCount = 0;

    Serial.println("[TEST] === Matris Dogrulama Referans Testleri Basliyor ===");

    // Test 1: 3x3 bilinen referans matrisi (min, max, mean, trace)
    {
        const float ref3x3[9] = {
            10.0f, 20.0f, 30.0f,
            40.0f, 50.0f, 60.0f,
            70.0f, 80.0f, 90.0f
        };
        const MatrixStats s = analyzeBuffer(ref3x3, 3, 3, 3, 3);
        const bool ok = s.dimensionOk && s.finiteOk &&
                        approxEqual(s.minVal, 10.0f, epsilon) &&
                        approxEqual(s.maxVal, 90.0f, epsilon) &&
                        approxEqual(s.meanVal, 50.0f, epsilon) &&
                        approxEqual(s.traceVal, 150.0f, epsilon);
        if (ok) ++report.passedCount;
        Serial.printf("[TEST] 1/4 Referans 3x3 (min/max/ort/iz): %s\n", ok ? "GECTI" : "KALDI");
    }

    // Test 2: NaN tespiti
    {
        const float nanMat[4] = {25.0f, NAN, 26.0f, 27.0f};
        const MatrixStats s = analyzeBuffer(nanMat, 2, 2, 2, 2);
        const bool ok = s.dimensionOk && (!s.finiteOk);
        if (ok) ++report.passedCount;
        Serial.printf("[TEST] 2/4 NaN tespit testi: %s\n", ok ? "GECTI" : "KALDI");
    }

    // Test 3: Inf tespiti
    {
        const float infMat[4] = {25.0f, INFINITY, 26.0f, 27.0f};
        const MatrixStats s = analyzeBuffer(infMat, 2, 2, 2, 2);
        const bool ok = s.dimensionOk && (!s.finiteOk);
        if (ok) ++report.passedCount;
        Serial.printf("[TEST] 3/4 Inf tespit testi: %s\n", ok ? "GECTI" : "KALDI");
    }

    // Test 4: Boyut uyusmazligi tespiti
    {
        const float dummy[4] = {1.0f, 2.0f, 3.0f, 4.0f};
        const MatrixStats s = analyzeBuffer(dummy, 2, 2, 4, 4);
        const bool ok = (!s.dimensionOk);
        if (ok) ++report.passedCount;
        Serial.printf("[TEST] 4/4 Boyut uyusmazligi testi: %s\n", ok ? "GECTI" : "KALDI");
    }

    report.allPassed = (report.passedCount == report.totalCount);
    Serial.printf("[TEST] Sonuc: %u/%u test gecti (%s, eps=%.4f)\n",
                  report.passedCount,
                  report.totalCount,
                  report.allPassed ? "BASARILI" : "HATALI",
                  epsilon);
    return report;
}

void MatrixValidator::printSlidingMatrix() const {
    Serial.printf("[OK] Kayan Zaman Penceresi Matrisi (%ux%u, dolu ornek: %u/%u, kaynak: MLX90614 tek nokta):\n",
                  static_cast<unsigned>(SLIDING_MATRIX_ROWS),
                  static_cast<unsigned>(SLIDING_MATRIX_COLS),
                  static_cast<unsigned>(filledCount_),
                  static_cast<unsigned>(SLIDING_MATRIX_SIZE));
    for (size_t r = 0; r < SLIDING_MATRIX_ROWS; ++r) {
        Serial.print("      [ ");
        for (size_t c = 0; c < SLIDING_MATRIX_COLS; ++c) {
            Serial.printf("%6.2f", slidingData_[r * SLIDING_MATRIX_COLS + c]);
            if (c + 1 < SLIDING_MATRIX_COLS) {
                Serial.print(", ");
            }
        }
        Serial.println(" ]");
    }
}

#if COMPAT_32X24_MOCK
MatrixStats MatrixValidator::runCompat32x24Check(float latestSinglePointObjC,
                                                 float latestAmbientC,
                                                 bool sourceIsMock) {
    static float compatFrame[COMPAT_MLX90640_SIZE];

    // Acik etiketleme: MLX90614 tek noktali sensordur; 32x24 cerceve yalnizca
    // eski MLX90640 hesaplama/dogrulama katmanini test etmek icin sentetik uretilir.
    for (size_t r = 0; r < COMPAT_MLX90640_ROWS; ++r) {
        for (size_t c = 0; c < COMPAT_MLX90640_COLS; ++c) {
            const float dx = static_cast<float>(c) - 15.5f;
            const float dy = static_cast<float>(r) - 11.5f;
            const float distSq = (dx * dx + dy * dy) / 80.0f;
            const float gaussian = std::exp(-distSq);
            compatFrame[r * COMPAT_MLX90640_COLS + c] =
                latestAmbientC + (latestSinglePointObjC - latestAmbientC) * gaussian;
        }
    }

    const MatrixStats stats = analyzeBuffer(compatFrame,
                                            COMPAT_MLX90640_ROWS,
                                            COMPAT_MLX90640_COLS,
                                            COMPAT_MLX90640_ROWS,
                                            COMPAT_MLX90640_COLS);

    Serial.println("[MOCK] === 32x24 MLX90640 Uyumluluk Dogrulama Raporu (SENTETIK) ===");
    Serial.printf("[MOCK] Kaynak Notu: Gercek donanim MLX90614 TEK NOKTA sensorudur (%s).\n",
                  sourceIsMock ? "su an MOCK veri" : "su an GERCEK tek nokta veri");
    Serial.printf("[MOCK] Referans tek nokta: Obj=%.2f C, Amb=%.2f C -> 32x24 sentetik matris uretildi.\n",
                  latestSinglePointObjC,
                  latestAmbientC);
    Serial.printf("[TEST] 32x24 Boyut=%s | Sonlu(NaN/Inf yok)=%s | Min=%.2f C | Max=%.2f C | Ort=%.2f C | Iz=%.2f\n",
                  stats.dimensionOk ? "OK(24x32)" : "HATA",
                  stats.finiteOk ? "OK" : "HATA",
                  stats.minVal,
                  stats.maxVal,
                  stats.meanVal,
                  stats.traceVal);
    return stats;
}
#endif

}  // namespace uav_thermal
