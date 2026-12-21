#pragma once
#include <algorithm>
#include <cmath>
#include "DcBlocker.h"

struct Overdrive {
    float drive = 2.5f;
    float tone = 0.25f;   // 0..1
    float mix = 1.0f;     // 0..1

    float sr = 48000.0f;
    float lpState = 0.0f;
    DcBlocker dc;

    void prepare(double sampleRate) {
        sr = sampleRate > 0.0 ? static_cast<float>(sampleRate) : 48000.0f;
        dc.reset();
        reset();
    }

    void reset() {
        lpState = 0.0f;
        dc.reset();
    }

    float processSample(float x) {
        const float bias = 0.08f;
        const float shaped = std::tanh(x * drive + bias) - std::tanh(bias);
        const float cleanDc = dc.processSample(shaped);

        const float t = std::clamp(tone, 0.0f, 1.0f);
        const float cutoffHz = 500.0f + t * 9500.0f; // 500 Hz -> 10 kHz
        const float coeff = 1.0f - std::exp(-6.28318530718f * cutoffHz / sr);

        lpState += coeff * (cleanDc - lpState);

        const float m = std::clamp(mix, 0.0f, 1.0f);
        return x * (1.0f - m) + lpState * m;
    }
};