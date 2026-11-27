#include "core/state_estimator.h"
#include <cmath>

#if !defined(ARDUINO)
    #include <iostream>
    #define F(x) x
    struct HostSerial {
        template<typename T> void print(T val) { std::cout << val; }
        template<typename T> void println(T val) { std::cout << val << "\n"; }
        void println() { std::cout << "\n"; }
        template<typename... Args> void printf(const char* fmt, Args... args) { ::printf(fmt, args...); }
    };
    static HostSerial Serial;
#endif

// =============================================================================
// RingBuffer (Dairesel Deterministik Kayan Pencere)
// =============================================================================
RingBuffer::RingBuffer() : _head(0), _count(0) {
    reset();
}

void RingBuffer::reset() {
    _head = 0;
    _count = 0;
    for (size_t i = 0; i < RING_BUFFER_CAPACITY; ++i) {
        _buffer[i] = 0.0f;
    }
}

void RingBuffer::push(float val) {
    _buffer[_head] = val;
    _head = (_head + 1) % RING_BUFFER_CAPACITY;
    if (_count < RING_BUFFER_CAPACITY) {
        _count++;
    }
}

float RingBuffer::mean() const {
    if (_count == 0) return 0.0f;
    float sum = 0.0f;
    for (size_t i = 0; i < _count; ++i) {
        sum += _buffer[i];
    }
    return sum / static_cast<float>(_count);
}

float RingBuffer::variance(float meanVal) const {
    if (_count < 2) return 0.0f;
    float sumSq = 0.0f;
    for (size_t i = 0; i < _count; ++i) {
        float diff = _buffer[i] - meanVal;
        sumSq += (diff * diff);
    }
    return sumSq / static_cast<float>(_count - 1);
}

// =============================================================================
// StateEstimator Sınıfı
// =============================================================================
StateEstimator::StateEstimator()
    : _roll(0.0f), _pitch(0.0f), _yaw(0.0f),
      _lastTimestampUs(0),
      _P_cov(3, 3), _Q_noise(3, 3),
      _W_calib(3, 3), _b_bias(3, 1),
      _lastAccMag(9.81f),
      _stuckSampleCounter(0),
      _outlierCount(0),
      _frozenFaultCount(0) {
    init();
}

void StateEstimator::init() {
    _roll = 0.0f;
    _pitch = 0.0f;
    _yaw = 0.0f;
    _lastTimestampUs = 0;
    _stuckSampleCounter = 0;
    _outlierCount = 0;
    _frozenFaultCount = 0;
    _accNormBuffer.reset();

    // 3x3 Kalibrasyon ve Çapraz Eksen Geçiş Matrisi (Fabrika / Deneysel Veri)
    const float W_init[9] = {
        0.988f,  0.010f, -0.004f,
        0.006f,  0.994f,  0.008f,
       -0.002f,  0.005f,  1.006f
    };
    _W_calib.setFromFlat(W_init, 3, 3);

    // 3x1 Sensör Ofset Telafi Vektörü
    const float b_init[3] = {
        0.035f,
       -0.020f,
       -0.010f
    };
    _b_bias.setFromFlat(b_init, 3, 1);

    // 3x3 Başlangıç Hata Kovaryans Matrisi (P0)
    _P_cov.setIdentity();
    for (uint8_t i = 0; i < 3; ++i) {
        _P_cov.data[i][i] = DEFAULT_STATE_P_INIT;
    }

    // 3x3 Süreç Gürültüsü Kovaryansı (Q)
    _Q_noise.setIdentity();
    for (uint8_t i = 0; i < 3; ++i) {
        _Q_noise.data[i][i] = DEFAULT_PROCESS_NOISE_Q;
    }
}

FdiStatus StateEstimator::evaluateFDI(const SensorPacket& packet, float rawAccNorm, float dt) {
    // 1. Sayısal Bozulma (NaN / Inf) Kontrolü
    if (std::isnan(packet.acc[0]) || std::isnan(packet.acc[1]) || std::isnan(packet.acc[2]) ||
        std::isnan(packet.gyro[0]) || std::isnan(packet.gyro[1]) || std::isnan(packet.gyro[2])) {
        return FdiStatus::NAN_INF_CORRUPTED;
    }

    // 2. Zamanlama Kayması (Timing Jitter) Denetimi
    float expectedDt = static_cast<float>(SENSOR_PERIOD_MS) / 1000.0f;
    if (std::fabs(dt - expectedDt) > (static_cast<float>(FDI_MAX_ALLOWED_JITTER_US) / 1000000.0f)) {
        return FdiStatus::TIMING_JITTER_HIGH;
    }

    // 3. Sensör Donma (Stuck-At) Arızası Denetimi
    if (std::fabs(rawAccNorm - _lastAccMag) < 1e-4f) {
        _stuckSampleCounter++;
        if (_stuckSampleCounter >= FDI_MAX_STUCK_SAMPLES) {
            _frozenFaultCount++;
            return FdiStatus::SENSOR_FROZEN;
        }
    } else {
        _stuckSampleCounter = 0;
    }
    _lastAccMag = rawAccNorm;

    // 4. Kinematik Sınır Aşımı (Fiziksel norm denetimi)
    if (rawAccNorm < FDI_MIN_ACC_VALID_NORM || rawAccNorm > FDI_MAX_ACC_VALID_NORM) {
        return FdiStatus::NORM_OUT_OF_BOUNDS;
    }

    // 5. Kayan Pencere 3-Sigma Aykırı Değer (Outlier Rejection)
    if (_accNormBuffer.size() >= 8) {
        float m = _accNormBuffer.mean();
        float var = _accNormBuffer.variance(m);
        float stdDev = std::sqrt(var);
        if (stdDev > 0.05f) {
            float sigmaDist = std::fabs(rawAccNorm - m);
            if (sigmaDist > (FDI_OUTLIER_SIGMA_GATE * stdDev)) {
                _outlierCount++;
                return FdiStatus::OUTLIER_DETECTED;
            }
        }
    }

    return FdiStatus::NOMINAL;
}

EstimatedState StateEstimator::update(const SensorPacket& packet) {
    EstimatedState out;

    // Örnekleme periyodu hesaplama (saniye)
    float dt = 0.01f;
    if (_lastTimestampUs > 0 && packet.timestamp_us > _lastTimestampUs) {
        dt = static_cast<float>(packet.timestamp_us - _lastTimestampUs) / 1000000.0f;
    }
    _lastTimestampUs = packet.timestamp_us;

    // Ham ivme büyüklüğü
    float rawNorm = std::sqrt(packet.acc[0]*packet.acc[0] +
                              packet.acc[1]*packet.acc[1] +
                              packet.acc[2]*packet.acc[2]);

    // Hata Tespiti ve İzolasyonu (FDI) Değerlendirmesi
    FdiStatus fdi = evaluateFDI(packet, rawNorm, dt);
    out.fdi_code = fdi;
    out.est_acc_norm = rawNorm;

    // Kayan pencereye sadece geçerli normları ekle
    if (fdi != FdiStatus::OUTLIER_DETECTED && fdi != FdiStatus::NAN_INF_CORRUPTED) {
        _accNormBuffer.push(rawNorm);
    }
    out.rolling_variance = _accNormBuffer.variance(_accNormBuffer.mean());

    // 1. Ham İvme Vektörünü Kalibre Et (W * x + b)
    DenseMatrix x_raw(3, 1), x_calib(3, 1);
    x_raw.data[0][0] = packet.acc[0];
    x_raw.data[1][0] = packet.acc[1];
    x_raw.data[2][0] = packet.acc[2];
    MatrixEngine::weightedTransform(_W_calib, x_raw, _b_bias, x_calib);

    // 2. Jiroskop Açısal Hızlarını Radyana Çevir ve Entegre Et
    constexpr float kDegToRad = 3.14159265f / 180.0f;
    constexpr float kRadToDeg = 180.0f / 3.14159265f;

    float p = packet.gyro[0] * kDegToRad;
    float q = packet.gyro[1] * kDegToRad;
    float r = packet.gyro[2] * kDegToRad;

    // Euler Açısal Kinematik Diferansiyel Denklemleri
    float tanPitch = std::tan(_pitch);
    float cosPitch = std::cos(_pitch);
    if (std::fabs(cosPitch) < 1e-4f) cosPitch = 1e-4f; // Tekillik koruması

    float rollDot  = p + (q * std::sin(_roll) + r * std::cos(_roll)) * tanPitch;
    float pitchDot = q * std::cos(_roll) - r * std::sin(_roll);
    float yawDot   = (q * std::sin(_roll) + r * std::cos(_roll)) / cosPitch;

    // Tahmin Adımı (Prediction)
    if (fdi != FdiStatus::NAN_INF_CORRUPTED) {
        _roll  += rollDot * dt;
        _pitch += pitchDot * dt;
        _yaw   += yawDot * dt;
    }

    // 3. Ölçüm Güncellemesi (Correction / Complementary Fusion)
    // Sadece nominal durumlarda ve yerçekimi normuna yakınken ivmeölçerden düzeltme al
    bool useAccCorrection = (fdi == FdiStatus::NOMINAL && std::fabs(rawNorm - ACC_G_NORM_REF) < 1.8f);

    if (useAccCorrection) {
        float ax = x_calib.data[0][0];
        float ay = x_calib.data[1][0];
        float az = x_calib.data[2][0];

        float rollAcc  = std::atan2(ay, az);
        float pitchAcc = std::atan2(-ax, std::sqrt(ay * ay + az * az));

        // Adaptif filtre katsayısı: Varyans arttıkça ivmeölçer güvenini düşür
        float alpha = 0.025f;
        if (out.rolling_variance > 0.08f) {
            alpha = 0.005f; // Sarsıntıda güveni düşür
        }

        _roll  = (1.0f - alpha) * _roll  + alpha * rollAcc;
        _pitch = (1.0f - alpha) * _pitch + alpha * pitchAcc;
    }

    // 4. Kovaryans Matrisi Yayılımı (P = F * P * F^T + Q)
    DenseMatrix F_state(3, 3);
    F_state.setIdentity();
    F_state.data[0][1] = dt * tanPitch;
    F_state.data[1][0] = -dt * r;
    DenseMatrix P_next;
    MatrixEngine::propagateCovariance(F_state, _P_cov, _Q_noise, P_next);
    _P_cov = P_next;

    // Çıkış Değerlerini Hazırla
    out.roll_deg       = _roll * kRadToDeg;
    out.pitch_deg      = _pitch * kRadToDeg;
    out.yaw_deg        = _yaw * kRadToDeg;
    out.roll_rate_dps  = packet.gyro[0];
    out.pitch_rate_dps = packet.gyro[1];
    out.yaw_rate_dps   = packet.gyro[2];
    out.is_reliable    = (fdi == FdiStatus::NOMINAL || fdi == FdiStatus::TIMING_JITTER_HIGH);

    return out;
}

void StateEstimator::printStateTelemetry(const EstimatedState& state) {
    const char* fdiStr = "NOMINAL";
    switch (state.fdi_code) {
        case FdiStatus::NOMINAL:            fdiStr = "NOMINAL [OK]"; break;
        case FdiStatus::OUTLIER_DETECTED:   fdiStr = "OUTLIER_REJECTED [WARN]"; break;
        case FdiStatus::SENSOR_FROZEN:      fdiStr = "SENSOR_FROZEN [FAULT]"; break;
        case FdiStatus::NORM_OUT_OF_BOUNDS: fdiStr = "NORM_LIMIT_EXCEEDED [WARN]"; break;
        case FdiStatus::TIMING_JITTER_HIGH: fdiStr = "JITTER_WARNING [WARN]"; break;
        case FdiStatus::NAN_INF_CORRUPTED:  fdiStr = "NAN_INF_ISOLATED [CRIT]"; break;
    }

    Serial.printf("[AHRS] Roll:%6.2f° | Pitch:%6.2f° | Yaw:%6.2f° | Norm:%5.2f m/s² | Var:%.4f | FDI: %s\n",
                  state.roll_deg, state.pitch_deg, state.yaw_deg,
                  state.est_acc_norm, state.rolling_variance, fdiStr);
}
