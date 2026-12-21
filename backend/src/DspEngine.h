#pragma once
#include <array>
#include <cmath>

struct Params {
    float inputGain = 1.0f;
    float drive = 2.0f;
    float hpfHz = 0.0f;     // <= 0 significa OFF
    float lpfHz = 0.0f;     // <= 0 significa OFF
    float mix = 1.0f;
    bool bypass = false;
    std::array<float, 9> eqDb{};
};

class DspEngine {
public:
    void prepare(double sampleRate) {
        sr_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        dcX1_ = dcY1_ = hpState_ = lpState_ = 0.0f;
    }

    float processSample(float x, const Params& p) {
        if (p.bypass) return x;

        float s = x * p.inputGain;

        // 1. Saturação assimétrica leve + remoção de DC
        const float bias = 0.08f;
        float shaped = std::tanh(s * p.drive + bias) - std::tanh(bias);
        float dcY = shaped - dcX1_ + 0.995f * dcY1_;
        dcX1_ = shaped;
        dcY1_ = dcY;
        s = dcY;

        // 2. HPF / LPF de 1ª ordem (placeholder até entrar Biquad/SVF)
        if (p.hpfHz > 0.0f) {
            float a = coeffFromCutoff(p.hpfHz);
            hpState_ = a * (hpState_ + s - hpPrevIn_);
            hpPrevIn_ = s;
            s = hpState_;
        }
        if (p.lpfHz > 0.0f) {
            float a = 1.0f - coeffFromCutoff(p.lpfHz);
            lpState_ += a * (s - lpState_);
            s = lpState_;
        }

        return x * (1.0f - p.mix) + s * p.mix;
    }

private:
    double sr_ = 48000.0;
    float dcX1_ = 0.0f, dcY1_ = 0.0f;
    float hpPrevIn_ = 0.0f, hpState_ = 0.0f, lpState_ = 0.0f;

    float coeffFromCutoff(float hz) const {
        const float twoPi = 6.28318530718f;
        float rc = 1.0f / (twoPi * hz);
        float dt = 1.0f / static_cast<float>(sr_);
        return rc / (rc + dt);
    }
};