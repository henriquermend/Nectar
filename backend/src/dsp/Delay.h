#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

struct Delay {
    std::vector<float> buffer;
    size_t writeIdx = 0;
    double sr = 48000.0;

    float delayMs = 320.0f;
    float feedback = 0.35f;
    float mix = 0.3f;

    void prepare(double sampleRate, float maxSeconds = 2.0f) {
        sr = sampleRate > 0.0 ? sampleRate : 48000.0;
        const size_t size = std::max<size_t>(2, static_cast<size_t>(sr * maxSeconds) + 1);
        buffer.assign(size, 0.0f);
        writeIdx = 0;
    }

    void reset() {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        writeIdx = 0;
    }

    float processSample(float x) {
        if (buffer.size() < 2) return x;

        const double delaySamplesD = std::clamp(
            static_cast<double>(delayMs) * 0.001 * sr,
            1.0,
            static_cast<double>(buffer.size() - 2)
        );
        const size_t d0 = static_cast<size_t>(delaySamplesD);
        const float frac = static_cast<float>(delaySamplesD - static_cast<double>(d0));

        const size_t n = buffer.size();
        const size_t idx0 = (writeIdx + n - d0) % n;
        const size_t idx1 = (idx0 + n - 1) % n;
        const float delayed = buffer[idx0] + frac * (buffer[idx1] - buffer[idx0]);

        const float fb = std::clamp(feedback, -0.95f, 0.95f);
        buffer[writeIdx] = x + delayed * fb;
        writeIdx = (writeIdx + 1) % n;

        const float m = std::clamp(mix, 0.0f, 1.0f);
        return x * (1.0f - m) + delayed * m;
    }
};