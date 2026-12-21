#pragma once
#include <algorithm>
#include <cmath>
#include "DcBlocker.h"
#include "Oversampler.h"

enum class AmpModel : int {
    Clean = 0,
    Crunch = 1,
    Night = 2,
};

inline AmpModel ampModelFromIndex(int index) {
    if (index <= 0) return AmpModel::Clean;
    if (index == 1) return AmpModel::Crunch;
    return AmpModel::Night;
}

struct AmpHead {
    float gain = 5.0f;    // 0..10
    float gain2 = 5.0f;   // 0..10 (estágio extra do Night)
    int mode = 0;         // 0 = CH1, 1 = CH2 (Crunch)
    float bass = 5.0f;    // 0..10
    float mid = 5.0f;     // 0..10
    float treble = 5.0f;  // 0..10
    float master = 5.0f;  // 0..10

    void prepare(double sampleRate, int osFactor = 2) {
        sr_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        oversampler_.prepare(sr_, osFactor);
        updateVoicingCoefficients();
        reset();
    }

    void reset() {
        oversampler_.reset();
        dc_.reset();
        preHpf_.reset();
        midPeak_.reset();
        presenceShelf_.reset();
        postLpf_.reset();
        bassState_ = 0.0f;
        trebleState_ = 0.0f;
    }

    void setModel(AmpModel m) {
        if (model_ == m) return;
        model_ = m;
        updateVoicingCoefficients();
        reset();
    }

    AmpModel model() const { return model_; }
    int oversamplingFactor() const { return oversampler_.factor(); }
    int latencySamples() const { return oversampler_.latencySamples(); }

    float processSample(float x) {
        const float g1 = std::clamp(gain, 0.0f, 10.0f) * 0.1f;
        const float g2 = std::clamp(gain2, 0.0f, 10.0f) * 0.1f;
        const float mVol = std::clamp(master, 0.0f, 10.0f) * 0.1f;

        // 1. Pré-filtragem (corte de sub-graves específico por cabeçote)
        float s = preHpf_.processSample(x);

        // 2. Curva de ganho, assimetria e saturação com oversampling
        const float preDrive = computePreDrive(g1, g2);
        const float bias = computeBias();
        const float biasTanh = std::tanh(bias);
        const AmpModel active = model_;

        s = oversampler_.processSample(s, [active, preDrive, bias, biasTanh, g2](float v) {
            const float driven = v * preDrive;
            if (active == AmpModel::Clean) {
                return std::tanh(driven + bias) - biasTanh;
            }
            if (active == AmpModel::Crunch) {
                const float asym = driven + 0.06f * driven * driven;
                return std::tanh(asym + bias) - biasTanh;
            }
            // Night: 2 estágios em cascata para compressão moderna
            const float stage1 = std::tanh(driven + bias) - biasTanh;
            const float stage2Drive = 1.2f + g2 * 2.2f;
            return std::tanh(stage1 * stage2Drive - bias * 0.5f) + std::tanh(bias * 0.5f);
        });

        s = dc_.processSample(s);

        // 3. Voicing próprio do cabeçote + tone stack (bass / mid / treble)
        s = midPeak_.processSample(s);
        s = presenceShelf_.processSample(s);
        s = applyToneStack(s);
        s = postLpf_.processSample(s);

        // 4. Master volume
        return s * (0.25f + mVol * 1.15f);
    }

private:
    static constexpr float kPi = 3.14159265358979323846f;
    static constexpr float kDenormalThreshold = 1e-20f;

    struct Biquad {
        float b0 = 1.0f;
        float b1 = 0.0f;
        float b2 = 0.0f;
        float a1 = 0.0f;
        float a2 = 0.0f;
        float z1 = 0.0f;
        float z2 = 0.0f;

        void reset() { z1 = 0.0f; z2 = 0.0f; }

        void setIdentity() {
            b0 = 1.0f; b1 = 0.0f; b2 = 0.0f; a1 = 0.0f; a2 = 0.0f;
        }

        void setHighPass(double sr, float hz, float q = 0.70710678f) {
            const float w0 = 2.0f * kPi * clampHz(sr, hz) / static_cast<float>(sr);
            const float c = std::cos(w0);
            const float s = std::sin(w0);
            const float alpha = s / (2.0f * q);
            const float invA0 = 1.0f / (1.0f + alpha);
            b0 = ((1.0f + c) * 0.5f) * invA0;
            b1 = (-(1.0f + c)) * invA0;
            b2 = b0;
            a1 = (-2.0f * c) * invA0;
            a2 = (1.0f - alpha) * invA0;
        }

        void setLowPass(double sr, float hz, float q = 0.70710678f) {
            const float w0 = 2.0f * kPi * clampHz(sr, hz) / static_cast<float>(sr);
            const float c = std::cos(w0);
            const float s = std::sin(w0);
            const float alpha = s / (2.0f * q);
            const float invA0 = 1.0f / (1.0f + alpha);
            b0 = ((1.0f - c) * 0.5f) * invA0;
            b1 = (1.0f - c) * invA0;
            b2 = b0;
            a1 = (-2.0f * c) * invA0;
            a2 = (1.0f - alpha) * invA0;
        }

        void setPeaking(double sr, float hz, float q, float db) {
            if (std::fabs(db) < 1e-3f) { setIdentity(); return; }
            const float A = std::pow(10.0f, db / 40.0f);
            const float w0 = 2.0f * kPi * clampHz(sr, hz) / static_cast<float>(sr);
            const float c = std::cos(w0);
            const float s = std::sin(w0);
            const float alpha = s / (2.0f * q);
            const float invA0 = 1.0f / (1.0f + alpha / A);
            b0 = (1.0f + alpha * A) * invA0;
            b1 = (-2.0f * c) * invA0;
            b2 = (1.0f - alpha * A) * invA0;
            a1 = (-2.0f * c) * invA0;
            a2 = (1.0f - alpha / A) * invA0;
        }

        float processSample(float x) {
            const float y = b0 * x + z1;
            z1 = flush(b1 * x - a1 * y + z2);
            z2 = flush(b2 * x - a2 * y);
            return y;
        }

        static float clampHz(double sr, float hz) {
            return std::clamp(hz, 10.0f, static_cast<float>(sr) * 0.45f);
        }

        static float flush(float v) {
            return (std::fabs(v) < kDenormalThreshold) ? 0.0f : v;
        }
    };

    double sr_ = 48000.0;
    AmpModel model_ = AmpModel::Clean;
    Oversampler oversampler_;
    DcBlocker dc_;

    Biquad preHpf_;
    Biquad midPeak_;
    Biquad presenceShelf_;
    Biquad postLpf_;

    float bassState_ = 0.0f;
    float trebleState_ = 0.0f;

    float computePreDrive(float g1, float g2) const {
        switch (model_) {
            case AmpModel::Clean:
                return 0.9f + g1 * 2.6f;
            case AmpModel::Crunch: {
                const float chBoost = (mode > 0) ? 1.45f : 1.0f;
                return (1.6f + g1 * 5.8f) * chBoost;
            }
            case AmpModel::Night:
                return 2.4f + g1 * 7.5f + g2 * 2.0f;
        }
        return 1.0f;
    }

    float computeBias() const {
        switch (model_) {
            case AmpModel::Clean:  return 0.03f;
            case AmpModel::Crunch: return 0.12f;
            case AmpModel::Night:  return 0.18f;
        }
        return 0.0f;
    }

    void updateVoicingCoefficients() {
        switch (model_) {
            case AmpModel::Clean:
                preHpf_.setHighPass(sr_, 55.0f);
                midPeak_.setPeaking(sr_, 650.0f, 0.9f, -1.5f);
                presenceShelf_.setPeaking(sr_, 3500.0f, 0.7f, 2.5f);
                postLpf_.setLowPass(sr_, 9500.0f);
                break;
            case AmpModel::Crunch:
                preHpf_.setHighPass(sr_, 90.0f);
                midPeak_.setPeaking(sr_, 950.0f, 1.0f, 3.0f);
                presenceShelf_.setPeaking(sr_, 2600.0f, 0.8f, 2.0f);
                postLpf_.setLowPass(sr_, 6200.0f);
                break;
            case AmpModel::Night:
                preHpf_.setHighPass(sr_, 115.0f);
                midPeak_.setPeaking(sr_, 750.0f, 1.1f, -2.5f);
                presenceShelf_.setPeaking(sr_, 2900.0f, 0.9f, 4.0f);
                postLpf_.setLowPass(sr_, 5600.0f);
                break;
        }
    }

    float applyToneStack(float x) {
        const float srF = static_cast<float>(sr_);
        const float bassGain = (std::clamp(bass, 0.0f, 10.0f) - 5.0f) * 0.14f;
        const float midGain = (std::clamp(mid, 0.0f, 10.0f) - 5.0f) * 0.10f;
        const float trebleGain = (std::clamp(treble, 0.0f, 10.0f) - 5.0f) * 0.14f;

        const float bassCoeff = 1.0f - std::exp(-2.0f * kPi * 180.0f / srF);
        bassState_ += bassCoeff * (x - bassState_);
        if (std::fabs(bassState_) < kDenormalThreshold) bassState_ = 0.0f;

        const float trebleCoeff = 1.0f - std::exp(-2.0f * kPi * 2400.0f / srF);
        trebleState_ += trebleCoeff * (x - trebleState_);
        if (std::fabs(trebleState_) < kDenormalThreshold) trebleState_ = 0.0f;

        const float lows = bassState_;
        const float highs = x - trebleState_;
        const float mids = x - lows - highs;

        return x + lows * bassGain + mids * midGain + highs * trebleGain;
    }
};
