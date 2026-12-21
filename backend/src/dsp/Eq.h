#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

struct Eq {
    float hpfHz = 0.0f;            // <= 0 significa OFF
    float lpfHz = 0.0f;            // <= 0 significa OFF
    std::array<float, 9> bandDb{}; // eq.band0..8 (63 Hz .. 16 kHz)

    void prepare(double sampleRate) {
        sr_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        reset();
        updateAllCoefficients(true);
    }

    void reset() {
        hpf_.reset();
        lpf_.reset();
        for (auto& b : bands_) b.reset();
    }

    float processSample(float x) {
        updateAllCoefficients(false);

        float s = hpf_.processSample(x);
        s = lpf_.processSample(s);
        for (auto& b : bands_) {
            s = b.processSample(s);
        }
        return s;
    }

private:
    static constexpr float kPi = 3.14159265358979323846f;
    static constexpr float kButterworthQ = 0.70710678118654752440f;
    static constexpr float kBandQ = 1.41421356237309504880f;
    static constexpr float kFreqTol = 1e-3f;
    static constexpr float kDbTol = 1e-3f;
    static constexpr float kDenormalThreshold = 1e-20f;
    static constexpr std::array<float, 9> kBandFreqs = {
        63.0f, 125.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f, 16000.0f
    };

    struct Biquad {
        float b0 = 1.0f;
        float b1 = 0.0f;
        float b2 = 0.0f;
        float a1 = 0.0f;
        float a2 = 0.0f;
        float z1 = 0.0f;
        float z2 = 0.0f;
        bool active = false;

        void reset() {
            z1 = 0.0f;
            z2 = 0.0f;
        }

        float processSample(float x) {
            if (!active) return x;
            const float y = b0 * x + z1;
            z1 = flushDenormal(b1 * x - a1 * y + z2);
            z2 = flushDenormal(b2 * x - a2 * y);
            return y;
        }
    };

    double sr_ = 48000.0;
    Biquad hpf_;
    Biquad lpf_;
    std::array<Biquad, 9> bands_{};

    float lastHpfHz_ = -1.0f;
    float lastLpfHz_ = -1.0f;
    std::array<float, 9> lastBandDb_{};

    static float flushDenormal(float v) {
        return (std::fabs(v) < kDenormalThreshold) ? 0.0f : v;
    }

    float clampFreq(float hz) const {
        const float maxHz = static_cast<float>(sr_) * 0.45f;
        return std::clamp(hz, 10.0f, maxHz);
    }

    void updateAllCoefficients(bool force) {
        if (force || std::fabs(hpfHz - lastHpfHz_) > kFreqTol || (hpfHz > 0.0f) != hpf_.active) {
            lastHpfHz_ = hpfHz;
            setHighPass(hpf_, hpfHz);
        }

        if (force || std::fabs(lpfHz - lastLpfHz_) > kFreqTol || (lpfHz > 0.0f) != lpf_.active) {
            lastLpfHz_ = lpfHz;
            setLowPass(lpf_, lpfHz);
        }

        for (size_t i = 0; i < bands_.size(); ++i) {
            if (force || std::fabs(bandDb[i] - lastBandDb_[i]) > kDbTol) {
                lastBandDb_[i] = bandDb[i];
                setPeaking(bands_[i], kBandFreqs[i], bandDb[i]);
            }
        }
    }

    void setHighPass(Biquad& bq, float hz) const {
        if (hz <= 0.0f) {
            bq.active = false;
            bq.reset();
            return;
        }
        const float w0 = 2.0f * kPi * clampFreq(hz) / static_cast<float>(sr_);
        const float cosW0 = std::cos(w0);
        const float sinW0 = std::sin(w0);
        const float alpha = sinW0 / (2.0f * kButterworthQ);

        const float invA0 = 1.0f / (1.0f + alpha);
        bq.b0 = ((1.0f + cosW0) * 0.5f) * invA0;
        bq.b1 = (-(1.0f + cosW0)) * invA0;
        bq.b2 = bq.b0;
        bq.a1 = (-2.0f * cosW0) * invA0;
        bq.a2 = (1.0f - alpha) * invA0;
        bq.active = true;
    }

    void setLowPass(Biquad& bq, float hz) const {
        if (hz <= 0.0f) {
            bq.active = false;
            bq.reset();
            return;
        }
        const float w0 = 2.0f * kPi * clampFreq(hz) / static_cast<float>(sr_);
        const float cosW0 = std::cos(w0);
        const float sinW0 = std::sin(w0);
        const float alpha = sinW0 / (2.0f * kButterworthQ);

        const float invA0 = 1.0f / (1.0f + alpha);
        bq.b0 = ((1.0f - cosW0) * 0.5f) * invA0;
        bq.b1 = (1.0f - cosW0) * invA0;
        bq.b2 = bq.b0;
        bq.a1 = (-2.0f * cosW0) * invA0;
        bq.a2 = (1.0f - alpha) * invA0;
        bq.active = true;
    }

    void setPeaking(Biquad& bq, float hz, float db) const {
        if (std::fabs(db) < kDbTol) {
            bq.active = false;
            bq.reset();
            return;
        }
        const float clampedDb = std::clamp(db, -24.0f, 24.0f);
        const float A = std::pow(10.0f, clampedDb / 40.0f);
        const float w0 = 2.0f * kPi * clampFreq(hz) / static_cast<float>(sr_);
        const float cosW0 = std::cos(w0);
        const float sinW0 = std::sin(w0);
        const float alpha = sinW0 / (2.0f * kBandQ);

        const float invA0 = 1.0f / (1.0f + alpha / A);
        bq.b0 = (1.0f + alpha * A) * invA0;
        bq.b1 = (-2.0f * cosW0) * invA0;
        bq.b2 = (1.0f - alpha * A) * invA0;
        bq.a1 = (-2.0f * cosW0) * invA0;
        bq.a2 = (1.0f - alpha / A) * invA0;
        bq.active = true;
    }
};
