#pragma once
#include <cmath>

struct DcBlocker {
    float x1 = 0.0f;
    float y1 = 0.0f;
    float r = 0.995f;

    void prepare(double) { reset(); }

    void reset() {
        x1 = 0.0f;
        y1 = 0.0f;
    }

    float processSample(float x) {
        float y = x - x1 + r * y1;
        if (std::fabs(y) < 1e-20f) y = 0.0f;
        x1 = std::fabs(x) < 1e-20f ? 0.0f : x;
        y1 = y;
        return y;
    }
};