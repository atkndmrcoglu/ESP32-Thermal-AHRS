#include "math/matrix_engine.h"
#include <cmath>
#include <cstring>

#if defined(ARDUINO)
    #if defined(ESP32)
        #if __has_include("esp_cpu.h")
            #include "esp_cpu.h"
            #define GET_CPU_CYCLES() esp_cpu_get_cycle_count()
        #else
            #define GET_CPU_CYCLES() ESP.getCycleCount()
        #endif
    #else
        #define GET_CPU_CYCLES() 0
    #endif
#else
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
    #define GET_CPU_CYCLES() 0
#endif

// =============================================================================
// DenseMatrix Temel Metotları
// =============================================================================
DenseMatrix::DenseMatrix() : rows(0), cols(0) {
    setZero();
}

DenseMatrix::DenseMatrix(uint8_t r, uint8_t c) : rows(r), cols(c) {
    setZero();
}

void DenseMatrix::setZero() {
    for (uint8_t i = 0; i < MATRIX_MAX_DIM; ++i) {
        for (uint8_t j = 0; j < MATRIX_MAX_DIM; ++j) {
            data[i][j] = 0.0f;
        }
    }
}

void DenseMatrix::setIdentity() {
    setZero();
    uint8_t minDim = (rows < cols) ? rows : cols;
    for (uint8_t i = 0; i < minDim; ++i) {
        data[i][i] = 1.0f;
    }
}

void DenseMatrix::setFromFlat(const float* flatArray, uint8_t r, uint8_t c) {
    rows = (r > MATRIX_MAX_DIM) ? MATRIX_MAX_DIM : r;
    cols = (c > MATRIX_MAX_DIM) ? MATRIX_MAX_DIM : c;
    for (uint8_t i = 0; i < rows; ++i) {
        for (uint8_t j = 0; j < cols; ++j) {
            data[i][j] = flatArray[i * cols + j];
        }
    }
}

float DenseMatrix::get(uint8_t r, uint8_t c) const {
    if (r < rows && c < cols) {
        return data[r][c];
    }
    return 0.0f;
}

void DenseMatrix::set(uint8_t r, uint8_t c, float val) {
    if (r < rows && c < cols) {
        data[r][c] = val;
    }
}

// =============================================================================
// MatrixEngine Mantıksal ve Matematiksel Fonksiyonlar
// =============================================================================
namespace MatrixEngine {

bool checkDimensionMatch(const DenseMatrix& A, const DenseMatrix& B) {
    if (A.rows == 0 || A.cols == 0 || B.rows == 0 || B.cols == 0) {
        return false;
    }
    return (A.cols == B.rows);
}

bool multiply(const DenseMatrix& A, const DenseMatrix& B, DenseMatrix& Out) {
    if (!checkDimensionMatch(A, B)) {
        return false;
    }

    Out.rows = A.rows;
    Out.cols = B.cols;
    Out.setZero();

    for (uint8_t i = 0; i < A.rows; ++i) {
        for (uint8_t j = 0; j < B.cols; ++j) {
            float sum = 0.0f;
            for (uint8_t k = 0; k < A.cols; ++k) {
                sum += A.data[i][k] * B.data[k][j];
            }
            Out.data[i][j] = sum;
        }
    }
    return true;
}

bool transpose(const DenseMatrix& In, DenseMatrix& Out) {
    if (In.rows == 0 || In.cols == 0) return false;
    Out.rows = In.cols;
    Out.cols = In.rows;
    for (uint8_t i = 0; i < In.rows; ++i) {
        for (uint8_t j = 0; j < In.cols; ++j) {
            Out.data[j][i] = In.data[i][j];
        }
    }
    return true;
}

float determinant3x3(const DenseMatrix& A) {
    if (A.rows != 3 || A.cols != 3) return 0.0f;

    // Sarrus Kuralı / Kofaktör Açılımı
    float det = A.data[0][0] * (A.data[1][1] * A.data[2][2] - A.data[1][2] * A.data[2][1])
              - A.data[0][1] * (A.data[1][0] * A.data[2][2] - A.data[1][2] * A.data[2][0])
              + A.data[0][2] * (A.data[1][0] * A.data[2][1] - A.data[1][1] * A.data[2][0]);

    return det;
}

bool invert3x3(const DenseMatrix& A, DenseMatrix& OutInv, float epsilon) {
    if (A.rows != 3 || A.cols != 3) {
        return false;
    }

    float det = determinant3x3(A);
    if (std::fabs(det) < epsilon) {
        // Matris tekil (singular), tersi alınamaz!
        return false;
    }

    float invDet = 1.0f / det;
    OutInv.rows = 3;
    OutInv.cols = 3;

    // Klasik Adjugate (Ek Matris) Transpozu Elemanları
    OutInv.data[0][0] = (A.data[1][1] * A.data[2][2] - A.data[1][2] * A.data[2][1]) * invDet;
    OutInv.data[0][1] = (A.data[0][2] * A.data[2][1] - A.data[0][1] * A.data[2][2]) * invDet;
    OutInv.data[0][2] = (A.data[0][1] * A.data[1][2] - A.data[0][2] * A.data[1][1]) * invDet;

    OutInv.data[1][0] = (A.data[1][2] * A.data[2][0] - A.data[1][0] * A.data[2][2]) * invDet;
    OutInv.data[1][1] = (A.data[0][0] * A.data[2][2] - A.data[0][2] * A.data[2][0]) * invDet;
    OutInv.data[1][2] = (A.data[0][2] * A.data[1][0] - A.data[0][0] * A.data[1][2]) * invDet;

    OutInv.data[2][0] = (A.data[1][0] * A.data[2][1] - A.data[1][1] * A.data[2][0]) * invDet;
    OutInv.data[2][1] = (A.data[0][1] * A.data[2][0] - A.data[0][0] * A.data[2][1]) * invDet;
    OutInv.data[2][2] = (A.data[0][0] * A.data[1][1] - A.data[0][1] * A.data[1][0]) * invDet;

    return true;
}

bool checkPositiveDefinite3x3(const DenseMatrix& P) {
    if (P.rows != 3 || P.cols != 3) return false;

    // 1. Simetri Kontrolü
    if (std::fabs(P.data[0][1] - P.data[1][0]) > MATRIX_EPSILON ||
        std::fabs(P.data[0][2] - P.data[2][0]) > MATRIX_EPSILON ||
        std::fabs(P.data[1][2] - P.data[2][1]) > MATRIX_EPSILON) {
        return false;
    }

    // 2. Sylvester Kriteri (Öncü Asal Minörler Pozitif Olmalı)
    // Minör 1: D1 = P[0][0] > 0
    float D1 = P.data[0][0];
    if (D1 <= 0.0f) return false;

    // Minör 2: D2 = P[0][0]*P[1][1] - P[0][1]*P[1][0] > 0
    float D2 = P.data[0][0] * P.data[1][1] - P.data[0][1] * P.data[1][0];
    if (D2 <= 0.0f) return false;

    // Minör 3: D3 = det(P) > 0
    float D3 = determinant3x3(P);
    if (D3 <= 0.0f) return false;

    return true;
}

bool propagateCovariance(const DenseMatrix& F_mat, const DenseMatrix& P, const DenseMatrix& Q, DenseMatrix& P_out) {
    // P_out = F * P * F^T + Q
    DenseMatrix Ft, FP, FPFt;
    if (!transpose(F_mat, Ft)) return false;
    if (!multiply(F_mat, P, FP)) return false;
    if (!multiply(FP, Ft, FPFt)) return false;

    P_out.rows = FPFt.rows;
    P_out.cols = FPFt.cols;
    for (uint8_t i = 0; i < P_out.rows; ++i) {
        for (uint8_t j = 0; j < P_out.cols; ++j) {
            P_out.data[i][j] = FPFt.data[i][j] + Q.data[i][j];
        }
    }
    return true;
}

bool weightedTransform(const DenseMatrix& W, const DenseMatrix& x, const DenseMatrix& bias, DenseMatrix& Out) {
    if (W.cols != x.rows || x.cols != 1 || bias.rows != W.rows || bias.cols != 1) {
        return false;
    }

    DenseMatrix Wx;
    if (!multiply(W, x, Wx)) {
        return false;
    }

    Out.rows = W.rows;
    Out.cols = 1;
    for (uint8_t i = 0; i < W.rows; ++i) {
        Out.data[i][0] = Wx.data[i][0] + bias.data[i][0];
    }
    return true;
}

bool normalize(DenseMatrix& mat) {
    MatrixStats stats;
    if (!computeStatistics(mat, stats)) {
        return false;
    }

    if (stats.frobenius_norm < 1e-8f) {
        return false;
    }

    float invNorm = 1.0f / stats.frobenius_norm;
    for (uint8_t i = 0; i < mat.rows; ++i) {
        for (uint8_t j = 0; j < mat.cols; ++j) {
            mat.data[i][j] *= invNorm;
        }
    }
    return true;
}

bool hasNaNOrInf(const DenseMatrix& mat) {
    for (uint8_t i = 0; i < mat.rows; ++i) {
        for (uint8_t j = 0; j < mat.cols; ++j) {
            float v = mat.data[i][j];
            if (std::isnan(v) || std::isinf(v)) {
                return true;
            }
        }
    }
    return false;
}

bool computeStatistics(const DenseMatrix& mat, MatrixStats& stats) {
    if (mat.rows == 0 || mat.cols == 0) {
        return false;
    }

    stats.min_val = 1e9f;
    stats.max_val = -1e9f;
    stats.mean_val = 0.0f;
    stats.trace = 0.0f;
    stats.frobenius_norm = 0.0f;
    stats.determinant = 0.0f;
    stats.has_nan = false;
    stats.has_inf = false;
    stats.is_in_bounds = true;
    stats.is_symmetric = (mat.rows == mat.cols);
    stats.is_positive_definite = false;

    float sum = 0.0f;
    float sumSq = 0.0f;
    size_t count = static_cast<size_t>(mat.rows) * mat.cols;

    for (uint8_t i = 0; i < mat.rows; ++i) {
        for (uint8_t j = 0; j < mat.cols; ++j) {
            float val = mat.data[i][j];

            if (std::isnan(val)) stats.has_nan = true;
            if (std::isinf(val)) stats.has_inf = true;

            if (val < VALUE_LOWER_BOUND || val > VALUE_UPPER_BOUND) {
                stats.is_in_bounds = false;
            }

            if (val < stats.min_val) stats.min_val = val;
            if (val > stats.max_val) stats.max_val = val;

            sum += val;
            sumSq += (val * val);

            if (i == j && mat.rows == mat.cols) {
                stats.trace += val;
            }

            if (mat.rows == mat.cols && std::fabs(mat.data[i][j] - mat.data[j][i]) > MATRIX_EPSILON) {
                stats.is_symmetric = false;
            }
        }
    }

    stats.mean_val = sum / static_cast<float>(count);
    stats.frobenius_norm = std::sqrt(sumSq);

    if (mat.rows == 3 && mat.cols == 3) {
        stats.determinant = determinant3x3(mat);
        stats.is_positive_definite = checkPositiveDefinite3x3(mat);
    }

    stats.is_valid = (!stats.has_nan && !stats.has_inf && stats.is_in_bounds);
    return true;
}

bool isEqual(const DenseMatrix& A, const DenseMatrix& B, float epsilon, float& maxDiff) {
    maxDiff = 0.0f;
    if (A.rows != B.rows || A.cols != B.cols) {
        return false;
    }

    bool matched = true;
    for (uint8_t i = 0; i < A.rows; ++i) {
        for (uint8_t j = 0; j < A.cols; ++j) {
            float diff = std::fabs(A.data[i][j] - B.data[i][j]);
            if (diff > maxDiff) {
                maxDiff = diff;
            }
            if (diff > epsilon) {
                matched = false;
            }
        }
    }
    return matched;
}

void printMatrix(const char* label, const DenseMatrix& mat) {
    Serial.printf("--- %s [%ux%u] ---\n", label, mat.rows, mat.cols);
    for (uint8_t i = 0; i < mat.rows; ++i) {
        Serial.print("  [ ");
        for (uint8_t j = 0; j < mat.cols; ++j) {
            Serial.printf("%8.4f ", mat.data[i][j]);
        }
        Serial.println("]");
    }
}

void printStats(const char* label, const MatrixStats& stats) {
    Serial.printf("[%s] Min:%5.2f | Max:%5.2f | Ort:%5.2f | Norm:%5.2f | İz:%5.2f | Det:%5.2f | Simetrik:%s | Poz-Tan:%s | %s\n",
                  label,
                  stats.min_val, stats.max_val, stats.mean_val,
                  stats.frobenius_norm, stats.trace, stats.determinant,
                  stats.is_symmetric ? "EVET" : "HAYIR",
                  stats.is_positive_definite ? "EVET" : "HAYIR",
                  stats.is_valid ? "[OK]" : "[HATA]");
}

TestSummary runValidationSuite() {
    TestSummary summary = {0, 0, 0, 0};
    uint32_t tStart = micros();
    uint32_t cycStart = GET_CPU_CYCLES();

    Serial.println(F("\n=========================================================================="));
    Serial.println(F("       GÖMÜLÜ MATRİS CEBRİ & SAYISAL ANALİZ DOĞRULAMA TEST PAKETİ       "));
    Serial.println(F("=========================================================================="));

    // TEST 1: Birim Matris Değişmezliği (A * I = A)
    {
        summary.total_tests++;
        DenseMatrix A(3, 3);
        const float aData[9] = {1.2f, -0.5f, 3.1f, 0.4f, 2.0f, -1.1f, 0.0f, 4.2f, 1.5f};
        A.setFromFlat(aData, 3, 3);
        DenseMatrix I(3, 3);
        I.setIdentity();
        DenseMatrix Res;
        multiply(A, I, Res);

        float maxDiff = 0.0f;
        bool pass = isEqual(A, Res, MATRIX_EPSILON, maxDiff);
        if (pass) summary.passed_tests++;
        Serial.printf("[TEST 1] Birim Matris Çarpım Değişmezliği (A * I = A) : %s (Hata: %.1e)\n",
                      pass ? "[OK: PASS]" : "[FAIL]", maxDiff);
    }

    // TEST 2: Analitik Bilinen Referans Çarpımı
    {
        summary.total_tests++;
        DenseMatrix A(2, 2), B(2, 2), C_ref(2, 2), C_calc;
        const float a[4] = {1.0f, 2.0f, 3.0f, 4.0f};
        const float b[4] = {2.0f, 0.0f, 1.0f, 2.0f};
        const float c[4] = {4.0f, 4.0f, 10.0f, 8.0f};
        A.setFromFlat(a, 2, 2);
        B.setFromFlat(b, 2, 2);
        C_ref.setFromFlat(c, 2, 2);
        multiply(A, B, C_calc);

        float maxDiff = 0.0f;
        bool pass = isEqual(C_calc, C_ref, MATRIX_EPSILON, maxDiff);
        if (pass) summary.passed_tests++;
        Serial.printf("[TEST 2] Analitik Referans Çarpımı (A * B = C)         : %s (Hata: %.1e)\n",
                      pass ? "[OK: PASS]" : "[FAIL]", maxDiff);
    }

    // TEST 3: İz (Trace) ve Frobenius Norm Doğruluğu
    {
        summary.total_tests++;
        DenseMatrix M(3, 3);
        M.setZero();
        M.data[0][0] = 3.0f;
        M.data[0][2] = 4.0f;
        M.data[2][2] = 5.0f;

        MatrixStats st;
        computeStatistics(M, st);
        bool pass = (std::fabs(st.trace - 8.0f) < MATRIX_EPSILON) &&
                    (std::fabs(st.frobenius_norm - std::sqrt(50.0f)) < MATRIX_EPSILON);
        if (pass) summary.passed_tests++;
        Serial.printf("[TEST 3] İz ve Frobenius Norm Doğruluğu (İz:8, Norm:7.07): %s\n",
                      pass ? "[OK: PASS]" : "[FAIL]");
    }

    // TEST 4: Boyut Uyuşmazlığı Reddi (3x3 * 2x3 engellenmeli)
    {
        summary.total_tests++;
        DenseMatrix A(3, 3), B(2, 3), Out;
        bool result = multiply(A, B, Out);
        bool pass = (!result);
        if (pass) summary.passed_tests++;
        Serial.printf("[TEST 4] Boyut Uyuşmazlığı Reddi (3x3 * 2x3)           : %s\n",
                      pass ? "[OK: PASS (Reddedildi)]" : "[FAIL]");
    }

    // TEST 5: 3x3 Determinant ve Matris Tersi Doğrulaması (A * A^-1 = I)
    {
        summary.total_tests++;
        DenseMatrix A(3, 3), A_inv, IdentityCheck;
        // Non-singular matris: det != 0
        const float aData[9] = {
            2.0f, -1.0f,  0.0f,
           -1.0f,  2.0f, -1.0f,
            0.0f, -1.0f,  2.0f
        };
        A.setFromFlat(aData, 3, 3);
        bool invOk = invert3x3(A, A_inv);
        multiply(A, A_inv, IdentityCheck);

        DenseMatrix I(3, 3);
        I.setIdentity();

        float maxDiff = 0.0f;
        bool pass = invOk && isEqual(IdentityCheck, I, 1e-3f, maxDiff);
        if (pass) summary.passed_tests++;
        Serial.printf("[TEST 5] 3x3 Matris Tersi (Inversion: A * A^-1 = I)   : %s (Det: %.2f, Hata: %.1e)\n",
                      pass ? "[OK: PASS]" : "[FAIL]", determinant3x3(A), maxDiff);
    }

    // TEST 6: Sylvester Pozitif-Tanımlılık Denetimi (Kovaryans Doğrulaması)
    {
        summary.total_tests++;
        DenseMatrix P_cov(3, 3);
        const float covData[9] = {
            2.0f, 0.5f, 0.0f,
            0.5f, 1.5f, 0.2f,
            0.0f, 0.2f, 1.0f
        };
        P_cov.setFromFlat(covData, 3, 3);
        bool isPosDef = checkPositiveDefinite3x3(P_cov);
        if (isPosDef) summary.passed_tests++;
        Serial.printf("[TEST 6] Sylvester Pozitif-Tanımlılık (Covariance P)  : %s\n",
                      isPosDef ? "[OK: PASS (Pozitif Tanımlı)]" : "[FAIL]");
    }

    // TEST 7: Tekil (Singular) Matrisin Tersi Alınmasının Reddi (det == 0)
    {
        summary.total_tests++;
        DenseMatrix SingularMat(3, 3), DummyInv;
        const float sData[9] = {
            1.0f, 2.0f, 3.0f,
            2.0f, 4.0f, 6.0f, // Satır 2 = 2 * Satır 1 (Lineer Bağımlı -> det=0)
            1.0f, 1.0f, 1.0f
        };
        SingularMat.setFromFlat(sData, 3, 3);
        bool invResult = invert3x3(SingularMat, DummyInv);
        bool pass = (!invResult); // Tersi alınamaz olarak reddedilmeli
        if (pass) summary.passed_tests++;
        Serial.printf("[TEST 7] Tekil Matris Reddi (det=0, Invertibility Check): %s\n",
                      pass ? "[OK: PASS (Doğru Reddedildi)]" : "[FAIL]");
    }

    // TEST 8: NaN / Sayısal Zehirleme Tespiti ve İzolasyonu
    {
        summary.total_tests++;
        DenseMatrix NanMat(2, 2);
        NanMat.data[0][0] = 1.0f;
        NanMat.data[0][1] = NAN; // NaN Enjeksiyonu
        NanMat.data[1][0] = 2.0f;
        NanMat.data[1][1] = 3.0f;

        MatrixStats st;
        computeStatistics(NanMat, st);
        bool pass = (st.has_nan && !st.is_valid);
        if (pass) summary.passed_tests++;
        Serial.printf("[TEST 8] NaN Sayısal Anomali Tespiti ve İzolasyonu     : %s (NaN Yakalandı)\n",
                      pass ? "[OK: PASS]" : "[FAIL]");
    }

    summary.duration_us = micros() - tStart;
    uint32_t cycEnd = GET_CPU_CYCLES();
    summary.total_cpu_cycles = (cycEnd >= cycStart) ? (cycEnd - cycStart) : 0;

    Serial.println(F("--------------------------------------------------------------------------"));
    Serial.printf(" Test Özeti: %u/%u Başarılı | Yürütme: %lu us | CPU Döngüsü: %lu cycles\n",
                  summary.passed_tests, summary.total_tests,
                  summary.duration_us, summary.total_cpu_cycles);
    Serial.println(F("==========================================================================\n"));

    return summary;
}

} // namespace MatrixEngine
