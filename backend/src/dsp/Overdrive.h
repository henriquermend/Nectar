#pragma once
#include <algorithm>
#include <cmath>
#include "DcBlocker.h"
#include "Oversampler.h"

struct Overdrive {
    float drive = 2.5f;
    float tone = 0.25f;   // 0..1
    float mix = 1.0f;     // 0..1

    float sr = 48000.0f;
    float lpState = 0.0f;
    DcBlocker dc;
    Oversampler oversampler;

    void prepare(double sampleRate, int osFactor = 2) {
        sr = sampleRate > 0.0 ? static_cast<float>(sampleRate) : 48000.0f;
        oversampler.prepare(sampleRate, osFactor);
        reset();
    }

    void reset() {
        lpState = 0.0f;
        dc.reset();
        oversampler.reset();
    }

    int oversamplingFactor() const { return oversampler.factor(); }
    int latencySamples() const { return oversampler.latencySamples(); }

    float processSample(float x) {
        const float bias = 0.08f;
        const float biasTanh = std::tanh(bias);
        const float d = drive;

        const float shaped = oversampler.processSample(x, [d, bias, biasTanh](float s) {
            return std::tanh(s * d + bias) - biasTanh;
        });
        const float cleanDc = dc.processSample(shaped);

        const float t = std::clamp(tone, 0.0f, 1.0f);
        const float cutoffHz = 500.0f + t * 9500.0f; // 500 Hz -> 10 kHz
        const float coeff = 1.0f - std::exp(-6.28318530718f * cutoffHz / sr);

        lpState += coeff * (cleanDc - lpState);
        if (std::fabs(lpState) < 1e-20f) lpState = 0.0f;

        const float m = std::clamp(mix, 0.0f, 1.0f);
        return x * (1.0f - m) + lpState * m;
    }
};
