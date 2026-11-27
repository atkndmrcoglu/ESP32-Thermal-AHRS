#ifndef MATRIX_ENGINE_H
#define MATRIX_ENGINE_H

#if defined(ARDUINO)
    #include <Arduino.h>
#else
    #include <cstdint>
    #include <cstddef>
    #include <cstdio>
    #include <cmath>
#endif

#include "config/pins_and_constants.h"

/**
 * @file matrix_engine.h
 * @brief ESP32 Deterministik Gömülü Matris Cebri ve Doğrulama Motoru
 * 
 * Dinamik bellek (heap) kullanmaksızın $O(1)$ deterministik stack bellek ile çalışan;
 * 3x3 ve 4x4 matris çarpımı, Cramer/Adjugate 3x3 matris tersi (inversion),
 * Sylvester Pozitif-Tanımlılık (Positive-Definiteness) denetimi, kovaryans yayılımı
 * ($P = FPF^T + Q$) ve CPU döngü hassasiyetinde başarım ölçümünü içerir.
 */

struct DenseMatrix {
    uint8_t rows;
    uint8_t cols;
    float data[MATRIX_MAX_DIM][MATRIX_MAX_DIM];

    DenseMatrix();
    DenseMatrix(uint8_t r, uint8_t c);

    void setZero();
    void setIdentity();
    void setFromFlat(const float* flatArray, uint8_t r, uint8_t c);
    float get(uint8_t r, uint8_t c) const;
    void set(uint8_t r, uint8_t c, float val);
};

// Matris İstatistiksel ve Cebirsel Bütünlük Göstergeleri
struct MatrixStats {
    float min_val;
    float max_val;
    float mean_val;
    float trace;
    float frobenius_norm;
    float determinant;
    bool  is_symmetric;
    bool  is_positive_definite;
    bool  has_nan;
    bool  has_inf;
    bool  is_in_bounds;
    bool  is_valid;
};

// Doğrulama Test Özeti
struct TestSummary {
    uint8_t total_tests;
    uint8_t passed_tests;
    uint32_t duration_us;
    uint32_t total_cpu_cycles;
};

namespace MatrixEngine {

    bool checkDimensionMatch(const DenseMatrix& A, const DenseMatrix& B);
    bool multiply(const DenseMatrix& A, const DenseMatrix& B, DenseMatrix& Out);
    bool transpose(const DenseMatrix& In, DenseMatrix& Out);

    /**
     * @brief 3x3 Matris Determinantı Hesaplar
     */
    float determinant3x3(const DenseMatrix& A);

    /**
     * @brief 3x3 Matris Tersi (Cramer/Adjugate yöntemi ile)
     *        Tekillik (Singularity) durumunda false döner.
     */
    bool invert3x3(const DenseMatrix& A, DenseMatrix& OutInv, float epsilon = MATRIX_SINGULAR_DET_TOL);

    /**
     * @brief Sylvester Kriteri ile Pozitif-Tanımlılık (Positive-Definiteness) Denetimi
     *        Kovaryans matrislerinin geçerliliği için kritik önemdedir: D1 > 0, D2 > 0, D3 > 0
     */
    bool checkPositiveDefinite3x3(const DenseMatrix& P);

    /**
     * @brief Kovaryans Zaman Yayılımı: P_out = F * P * F^T + Q
     */
    bool propagateCovariance(const DenseMatrix& F_mat, const DenseMatrix& P, const DenseMatrix& Q, DenseMatrix& P_out);

    /**
     * @brief Sensör Ağırlıklı Dönüşümü: Out = (W * x) + Bias
     */
    bool weightedTransform(const DenseMatrix& W, const DenseMatrix& x, const DenseMatrix& bias, DenseMatrix& Out);

    bool normalize(DenseMatrix& mat);
    bool hasNaNOrInf(const DenseMatrix& mat);
    bool computeStatistics(const DenseMatrix& mat, MatrixStats& stats);
    bool isEqual(const DenseMatrix& A, const DenseMatrix& B, float epsilon, float& maxDiff);

    void printMatrix(const char* label, const DenseMatrix& mat);
    void printStats(const char* label, const MatrixStats& stats);

    /**
     * @brief 8 Kademeli Matematiksel ve Sayısal Doğrulama Paketi
     */
    TestSummary runValidationSuite();
}

#endif // MATRIX_ENGINE_H
