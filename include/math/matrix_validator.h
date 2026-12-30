#pragma once

#include <cstddef>
#include <cstdint>
#include "config/pins_and_constants.h"

namespace uav_thermal {

struct MatrixStats {
    size_t rows = 0;
    size_t cols = 0;
    size_t sampleCount = 0;
    float minVal = 0.0f;
    float maxVal = 0.0f;
    float meanVal = 0.0f;
    float traceVal = 0.0f;
    bool dimensionOk = false;
    bool finiteOk = false;
};

struct MatrixTestReport {
    bool allPassed = false;
    uint8_t passedCount = 0;
    uint8_t totalCount = 0;
};

class MatrixValidator {
public:
    MatrixValidator();

    // Kayan N x M (4x4) matrise yeni tek noktali sicaklik ornegi ekler.
    void pushSample(float valueC);

    // Kayan matrisi sifirlar.
    void reset();

    // Kayan matrisin guncel istatistiklerini hesaplar.
    MatrixStats analyzeSlidingMatrix() const;

    // Genel amacli matris dogrulama: boyut, NaN/Inf, min/max/ortalama/iz (trace).
    static MatrixStats analyzeBuffer(const float* data,
                                     size_t rows,
                                     size_t cols,
                                     size_t expectedRows,
                                     size_t expectedCols);

    // Epsilon toleransli referans test paketini calistirir ve sonucu seri porta yazar.
    static MatrixTestReport runReferenceTests(float epsilon = MATRIX_TEST_EPSILON);

    // Kayan matrisi seri monitore okunakli sekilde yazdirir.
    void printSlidingMatrix() const;

#if COMPAT_32X24_MOCK
    // Eski MLX90640 (32x24) matris dogrulama uyumluluk kontrolu (yalnizca sentetik/mock).
    static MatrixStats runCompat32x24Check(float latestSinglePointObjC,
                                           float latestAmbientC,
                                           bool sourceIsMock);
#endif

    size_t getFilledCount() const { return filledCount_; }

private:
    float slidingData_[SLIDING_MATRIX_SIZE];
    size_t filledCount_ = 0;
};

}  // namespace uav_thermal
