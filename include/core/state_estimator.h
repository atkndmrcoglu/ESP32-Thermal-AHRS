#ifndef STATE_ESTIMATOR_H
#define STATE_ESTIMATOR_H

#include "config/pins_and_constants.h"
#include "hardware/hw_interfaces.h"
#include "math/matrix_engine.h"

/**
 * @file state_estimator.h
 * @brief 6-DOF Yönelim Durum Kestirimi, Ring Buffer ve FDI (Hata Tespit & İzolasyon) Modülü
 * 
 * Bu sınıf; jiroskop ve ivmeölçer verilerini birleştiren hata-durum (error-state)
 * kovaryans yayılımlı yönelim filtresi, kayan pencere (sliding-window) varyans analizi,
 * 3-Sigma aykırı değer reddi ve sensör donma/kilitlenme tespiti yapar.
 */

// FDI Hata Durum Kodları
enum class FdiStatus : uint8_t {
    NOMINAL = 0,
    OUTLIER_DETECTED,
    SENSOR_FROZEN,
    NORM_OUT_OF_BOUNDS,
    TIMING_JITTER_HIGH,
    NAN_INF_CORRUPTED
};

// Estimator Çıktı Yapısı
struct EstimatedState {
    float roll_deg;          // Yuvarlanma açısı (Roll)
    float pitch_deg;         // Yunuslama açısı (Pitch)
    float yaw_deg;           // Sapma açısı (Yaw - Gyro entegrasyonu)
    float roll_rate_dps;     // Roll açısal hızı
    float pitch_rate_dps;    // Pitch açısal hızı
    float yaw_rate_dps;      // Yaw açısal hızı
    float est_acc_norm;      // Ölçülen bileşke ivme
    float rolling_variance;  // Kayan pencere varyansı
    FdiStatus fdi_code;      // Hata tespit kodu
    bool is_reliable;        // Kestirimin güvenilirlik bayrağı
};

// Sabit Boyutlu Deterministik Dairesel Tampon (Circular Ring Buffer)
class RingBuffer {
public:
    RingBuffer();
    void push(float val);
    float mean() const;
    float variance(float meanVal) const;
    size_t size() const { return _count; }
    void reset();

private:
    float _buffer[RING_BUFFER_CAPACITY];
    size_t _head;
    size_t _count;
};

class StateEstimator {
public:
    StateEstimator();
    ~StateEstimator() = default;

    void init();

    /**
     * @brief Yeni sensör paketi ile durum kestirimini ve FDI filtresini günceller
     * @param packet Gelen ham/mock sensör verisi
     * @return Güncel durum kestirimi
     */
    EstimatedState update(const SensorPacket& packet);

    /**
     * @brief Kovaryans matrisini döner (3x3)
     */
    const DenseMatrix& getCovarianceMatrix() const { return _P_cov; }

    /**
     * @brief Kalibrasyon dönüşüm matrisini döner (3x3)
     */
    const DenseMatrix& getCalibrationMatrix() const { return _W_calib; }

    /**
     * @brief İstatistiki hata sayaçlarını döner
     */
    uint32_t getOutlierRejectionCount() const { return _outlierCount; }
    uint32_t getFrozenFaultCount() const { return _frozenFaultCount; }

    void printStateTelemetry(const EstimatedState& state);

private:
    // Durum Değişkenleri
    float _roll;   // radyan
    float _pitch;  // radyan
    float _yaw;    // radyan
    uint32_t _lastTimestampUs;

    // Matris Cebri Nesneleri
    DenseMatrix _P_cov;    // 3x3 Durum Hata Kovaryansı
    DenseMatrix _Q_noise;  // 3x3 Süreç Gürültüsü
    DenseMatrix _W_calib;  // 3x3 Eksensel Çapraz Bağlantı & Kazanç Matrisi
    DenseMatrix _b_bias;   // 3x1 Ofset Telafi Vektörü

    // FDI İzleme Değişkenleri
    RingBuffer _accNormBuffer;
    float _lastAccMag;
    uint8_t _stuckSampleCounter;
    uint32_t _outlierCount;
    uint32_t _frozenFaultCount;

    FdiStatus evaluateFDI(const SensorPacket& packet, float rawAccNorm, float dt);
};

#endif // STATE_ESTIMATOR_H
