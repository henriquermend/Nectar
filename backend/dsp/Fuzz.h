#pragma once
#include <algorithm>
#include <cmath>
#include "DcBlocker.h"

struct Fuzz {
    float gain = 8.0f;
    float mix = 1.0f;
    DcBlocker dc;

    void prepare(double) { reset(); }
    void reset() { dc.reset(); }

    float processSample(float x) {
        const float g = std::max(0.0f, gain);
        const float s0 = x * g;
        // Soft-clipping com leve assimetria para não virar parede quadrada
        const float shaped = std::tanh(s0 * 1.4f + 0.05f * s0 * s0) / std::tanh(1.4f);
        const float clean = dc.processSample(shaped);
        const float m = std::clamp(mix, 0.0f, 1.0f);
        return x * (1.0f - m) + clean * m;
    }
};