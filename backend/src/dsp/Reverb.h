#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

struct Solstice {
    std::array<std::vector<float>, 4> combs;
    std::array<size_t, 4> combIdx{};
    std::array<std::vector<float>, 2> allpasses;
    std::array<size_t, 2> apIdx{};

    double sr = 48000.0;
    float decay = 0.65f;     // 0..0.95
    float damping = 0.35f;   // 0..1
    float mix = 0.25f;       // 0..1
    std::array<float, 4> dampState{};

    void prepare(double sampleRate) {
        sr = sampleRate > 0.0 ? sampleRate : 48000.0;
        const std::array<size_t, 4> combLens = {1557, 1617, 1491, 1422};
        const std::array<size_t, 2> apLens = {225, 556};

        float scale = static_cast<float>(sr / 44100.0);
        for (size_t i = 0; i < 4; ++i) {
            size_t len = std::max<size_t>(1, static_cast<size_t>(combLens[i] * scale));
            combs[i].assign(len, 0.0f);
            combIdx[i] = 0;
            dampState[i] = 0.0f;
        }
        for (size_t i = 0; i < 2; ++i) {
            size_t len = std::max<size_t>(1, static_cast<size_t>(apLens[i] * scale));
            allpasses[i].assign(len, 0.0f);
            apIdx[i] = 0;
        }
    }

    void reset() {
        for (auto& b : combs) std::fill(b.begin(), b.end(), 0.0f);
        for (auto& b : allpasses) std::fill(b.begin(), b.end(), 0.0f);
        combIdx.fill(0);
        apIdx.fill(0);
        dampState.fill(0.0f);
    }

    float processSample(float x) {
        if (combs[0].empty()) return x;

        float fb = std::clamp(decay, 0.0f, 0.95f);
        float damp = std::clamp(damping, 0.0f, 1.0f);
        float sum = 0.0f;

        for (size_t i = 0; i < 4; ++i) {
            auto& buf = combs[i];
            size_t idx = combIdx[i];
            float delayed = buf[idx];

            dampState[i] = delayed * (1.0f - damp) + dampState[i] * damp;
            buf[idx] = x + dampState[i] * fb;
            combIdx[i] = (idx + 1) % buf.size();
            sum += delayed;
        }

        float wet = sum * 0.25f;
        const float g = 0.5f;
        for (size_t i = 0; i < 2; ++i) {
            auto& buf = allpasses[i];
            size_t idx = apIdx[i];
            float delayed = buf[idx];
            float v = wet + g * delayed;
            buf[idx] = v;
            apIdx[i] = (idx + 1) % buf.size();
            wet = delayed - g * v;
        }

        return x * (1.0f - mix) + wet * mix;
    }
};