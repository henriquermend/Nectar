#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

struct TunerReading {
    bool hasSignal = false;
    bool locked = false;
    float frequencyHz = 0.0f;
    float cents = 0.0f;
    int midiNote = -1;
    const char* noteName = "--";
    int octave = 0;
};

struct Tuner {
    float referenceA4 = 440.0f;
    float threshold = 0.15f;
    float minRms = 0.008f;

    void prepare(double sampleRate, int windowSize = 2048) {
        sr_ = sampleRate > 1000.0 ? sampleRate : 48000.0;
        winSize_ = std::clamp(windowSize, 1024, 8192);
        ring_.assign(static_cast<size_t>(winSize_), 0.0f);
        yin_.assign(static_cast<size_t>(winSize_ / 2), 0.0f);
        reset();
    }

    void reset() {
        std::fill(ring_.begin(), ring_.end(), 0.0f);
        writePos_ = 0;
        samplesSinceEval_ = 0;
        smoothedFreq_ = 0.0f;
        last_ = TunerReading{};
    }

    void pushSample(float x) {
        if (ring_.empty()) return;
        ring_[writePos_] = x;
        writePos_ = (writePos_ + 1) % ring_.size();
        ++samplesSinceEval_;

        const int hop = std::max(128, winSize_ / 8);
        if (samplesSinceEval_ >= hop) {
            samplesSinceEval_ = 0;
            evaluate();
        }
    }

    TunerReading reading() const { return last_; }

private:
    static constexpr std::array<const char*, 12> kNotes = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

    double sr_ = 48000.0;
    int winSize_ = 2048;
    size_t writePos_ = 0;
    int samplesSinceEval_ = 0;
    float smoothedFreq_ = 0.0f;
    TunerReading last_{};

    std::vector<float> ring_;
    std::vector<float> yin_;

    void evaluate() {
        const int n = static_cast<int>(ring_.size());
        const int tauMax = n / 2;

        double sumSq = 0.0;
        for (int i = 0; i < n; ++i) {
            const float s = ring_[i];
            sumSq += static_cast<double>(s) * static_cast<double>(s);
        }
        const float rms = static_cast<float>(std::sqrt(sumSq / std::max(1, n)));
        if (rms < minRms) {
            smoothedFreq_ = 0.0f;
            last_ = TunerReading{};
            return;
        }

        const int tauMin = std::max(2, static_cast<int>(sr_ / 1200.0));
        const int tauLimit = std::min(tauMax - 1, static_cast<int>(sr_ / 60.0));
        const int win = std::max(256, n - tauLimit);

        yin_[0] = 1.0f;
        double runningSum = 0.0;
        int bestTau = -1;

        for (int tau = 1; tau < tauLimit; ++tau) {
            double diff = 0.0;
            for (int i = 0; i < win; ++i) {
                const size_t idxA = (writePos_ + static_cast<size_t>(i)) % ring_.size();
                const size_t idxB = (idxA + static_cast<size_t>(tau)) % ring_.size();
                const double d = static_cast<double>(ring_[idxA]) - static_cast<double>(ring_[idxB]);
                diff += d * d;
            }
            runningSum += diff;
            yin_[tau] = (runningSum > 1e-12) ? static_cast<float>(diff * tau / runningSum) : 1.0f;

            if (tau > tauMin && yin_[tau] < threshold) {
                while (tau + 1 < tauLimit && yin_[tau + 1] <= yin_[tau]) {
                    ++tau;
                }
                bestTau = tau;
                break;
            }
        }

        if (bestTau <= 0) {
            float bestVal = 1.0f;
            for (int tau = tauMin; tau < tauLimit; ++tau) {
                if (yin_[tau] < bestVal) {
                    bestVal = yin_[tau];
                    bestTau = tau;
                }
            }
            if (bestTau <= 0 || bestVal > 0.45f) {
                smoothedFreq_ = 0.0f;
                last_.hasSignal = true;
                last_.locked = false;
                return;
            }
        }

        float betterTau = static_cast<float>(bestTau);
        if (bestTau > 1 && bestTau + 1 < tauLimit) {
            const float s0 = yin_[bestTau - 1];
            const float s1 = yin_[bestTau];
            const float s2 = yin_[bestTau + 1];
            const float denom = 2.0f * (s0 - 2.0f * s1 + s2);
            if (std::fabs(denom) > 1e-9f) {
                betterTau += (s0 - s2) / denom;
            }
        }

        const float freq = static_cast<float>(sr_) / std::max(1.0f, betterTau);
        smoothedFreq_ = (smoothedFreq_ <= 0.0f) ? freq : (0.75f * smoothedFreq_ + 0.25f * freq);

        const float midiFloat = 69.0f + 12.0f * std::log2(smoothedFreq_ / std::max(100.0f, referenceA4));
        const int midiNote = static_cast<int>(std::lround(midiFloat));
        const float cents = (midiFloat - static_cast<float>(midiNote)) * 100.0f;

        const int noteIdx = ((midiNote % 12) + 12) % 12;
        last_.hasSignal = true;
        last_.frequencyHz = smoothedFreq_;
        last_.midiNote = midiNote;
        last_.noteName = kNotes[static_cast<size_t>(noteIdx)];
        last_.octave = (midiNote / 12) - 1;
        last_.cents = std::clamp(cents, -50.0f, 50.0f);
        last_.locked = std::fabs(last_.cents) <= 4.0f;
    }
};