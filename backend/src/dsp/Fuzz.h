#pragma once
#include <algorithm>
#include <cmath>
#include "DcBlocker.h"
#include "Oversampler.h"

struct Fuzz {
    float gain = 8.0f;
    float mix = 1.0f;
    DcBlocker dc;
    Oversampler oversampler;

    void prepare(double sampleRate, int osFactor = 4) {
        oversampler.prepare(sampleRate, osFactor);
        reset();
    }

    void reset() {
        dc.reset();
        oversampler.reset();
    }

    int oversamplingFactor() const { return oversampler.factor(); }
    int latencySamples() const { return oversampler.latencySamples(); }

    float processSample(float x) {
        const float g = std::max(0.0f, gain);
        const float norm = std::tanh(1.4f);

        // Soft-clipping com leve assimetria para não virar parede quadrada
        const float shaped = oversampler.processSample(x, [g, norm](float s) {
            const float s0 = s * g;
            return std::tanh(s0 * 1.4f + 0.05f * s0 * s0) / norm;
        });

        const float clean = dc.processSample(shaped);
        const float m = std::clamp(mix, 0.0f, 1.0f);
        return x * (1.0f - m) + clean * m;
    }
};
