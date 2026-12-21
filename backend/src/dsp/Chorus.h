#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

struct Chorus {
    std::vector<float> buffer;
    size_t writeIdx = 0;
    double sr = 48000.0;
    double phase = 0.0;

    float rateHz = 0.8f;
    float depthMs = 4.0f;
    float baseMs = 14.0f;
    float mix = 0.35f;

    void prepare(double sampleRate, float maxSeconds = 0.2f) {
        sr = sampleRate > 0.0 ? sampleRate : 48000.0;
        const size_t size = std::max<size_t>(2, static_cast<size_t>(sr * maxSeconds) + 1);
        buffer.assign(size, 0.0f);
        writeIdx = 0;
        phase = 0.0;
    }

    void reset() {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        writeIdx = 0;
        phase = 0.0;
    }

    float processSample(float x) {
        if (buffer.size() < 2) return x;

        const float lfo = 0.5f * (1.0f + static_cast<float>(std::sin(2.0 * 3.14159265359 * phase)));
        phase += static_cast<double>(rateHz) / sr;
        if (phase >= 1.0) phase -= 1.0;

        const double modSamples = std::clamp(
            static_cast<double>(baseMs + lfo * depthMs) * 0.001 * sr,
            1.0,
            static_cast<double>(buffer.size() - 2)
        );
        const size_t d0 = static_cast<size_t>(modSamples);
        const float frac = static_cast<float>(modSamples - static_cast<double>(d0));

        const size_t n = buffer.size();
        const size_t idx0 = (writeIdx + n - d0) % n;
        const size_t idx1 = (idx0 + n - 1) % n;
        const float wet = buffer[idx0] + frac * (buffer[idx1] - buffer[idx0]);

        buffer[writeIdx] = x;
        writeIdx = (writeIdx + 1) % n;

        const float m = std::clamp(mix, 0.0f, 1.0f);
        return x * (1.0f - m) + wet * m;
    }
};