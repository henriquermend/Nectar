#pragma once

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
        x1 = x;
        y1 = y;
        return y;
    }
};