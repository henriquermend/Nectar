#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

struct Oversampler {
    static constexpr int kMaxFactor = 4;

    void prepare(double sampleRate, int factor = 2) {
        sr_ = sampleRate > 0.0 ? sampleRate : 48000.0;
        factor_ = normalizeFactor(factor);
        updateFilters();
        reset();
    }

    void reset() {
        upFilter_.reset();
        downFilter_.reset();
    }

    int factor() const { return factor_; }
    double baseSampleRate() const { return sr_; }
    double oversampledRate() const { return sr_ * static_cast<double>(factor_); }
    int latencySamples() const { return 0; } // IIR fase mínima: sem atraso inteiro de lookahead

    void upsample(float x, float* outSubSamples) {
        if (factor_ <= 1) {
            outSubSamples[0] = x;
            return;
        }
        const float gain = static_cast<float>(factor_);
        for (int i = 0; i < factor_; ++i) {
            const float v = (i == 0) ? (x * gain) : 0.0f;
            outSubSamples[i] = upFilter_.processSample(v);
        }
    }

    float downsample(const float* inSubSamples) {
        if (factor_ <= 1) {
            return inSubSamples[0];
        }
        float out = 0.0f;
        for (int i = 0; i < factor_; ++i) {
            const float filtered = downFilter_.processSample(inSubSamples[i]);
            if (i == 0) out = filtered;
        }
        return out;
    }

    template <typename Fn>
    float processSample(float x, Fn&& fn) {
        if (factor_ <= 1) {
            return fn(x);
        }
        std::array<float, kMaxFactor> buf{};
        upsample(x, buf.data());
        for (int i = 0; i < factor_; ++i) {
            buf[static_cast<size_t>(i)] = fn(buf[static_cast<size_t>(i)]);
        }
        return downsample(buf.data());
    }

    template <typename Fn>
    void processBlock(float* samples, int numSamples, Fn&& fn) {
        if (!samples || numSamples <= 0) return;
        for (int i = 0; i < numSamples; ++i) {
            samples[i] = processSample(samples[i], fn);
        }
    }

private:
    static constexpr float kPi = 3.14159265358979323846f;
    static constexpr float kButterworthQ = 0.70710678118654752440f;
    static constexpr float kDenormalThreshold = 1e-20f;

    struct BiquadLpf {
        float b0 = 1.0f;
        float b1 = 0.0f;
        float b2 = 0.0f;
        float a1 = 0.0f;
        float a2 = 0.0f;
        float z1 = 0.0f;
        float z2 = 0.0f;

        void reset() {
            z1 = 0.0f;
            z2 = 0.0f;
        }

        void setLowPass(double sampleRate, float cutoffHz) {
            const float srF = static_cast<float>(sampleRate);
            const float safeHz = std::clamp(cutoffHz, 10.0f, srF * 0.45f);
            const float w0 = 2.0f * kPi * safeHz / srF;
            const float cosW0 = std::cos(w0);
            const float sinW0 = std::sin(w0);
            const float alpha = sinW0 / (2.0f * kButterworthQ);

            const float invA0 = 1.0f / (1.0f + alpha);
            b0 = ((1.0f - cosW0) * 0.5f) * invA0;
            b1 = (1.0f - cosW0) * invA0;
            b2 = b0;
            a1 = (-2.0f * cosW0) * invA0;
            a2 = (1.0f - alpha) * invA0;
        }

        float processSample(float x) {
            const float y = b0 * x + z1;
            z1 = flushDenormal(b1 * x - a1 * y + z2);
            z2 = flushDenormal(b2 * x - a2 * y);
            return y;
        }
    };

    double sr_ = 48000.0;
    int factor_ = 2;
    BiquadLpf upFilter_;
    BiquadLpf downFilter_;

    static int normalizeFactor(int factor) {
        if (factor <= 1) return 1;
        if (factor <= 2) return 2;
        return 4;
    }

    static float flushDenormal(float v) {
        return (std::fabs(v) < kDenormalThreshold) ? 0.0f : v;
    }

    void updateFilters() {
        if (factor_ <= 1) return;
        const double osRate = oversampledRate();
        const float cutoffHz = static_cast<float>(sr_ * 0.45);
        upFilter_.setLowPass(osRate, cutoffHz);
        downFilter_.setLowPass(osRate, cutoffHz);
    }
};
