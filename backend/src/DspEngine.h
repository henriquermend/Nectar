#pragma once
#include <algorithm>
#include <array>
#include <cmath>

#include "dsp/AmpHead.h"
#include "dsp/Chorus.h"
#include "dsp/Delay.h"
#include "dsp/Eq.h"
#include "dsp/Fuzz.h"
#include "dsp/Overdrive.h"
#include "dsp/Reverb.h"
#include "dsp/Tuner.h"

struct Params {
    float inputGain = 1.0f;
    float outputGain = 1.0f;
    float mix = 1.0f;
    bool bypass = false;

    bool tunerEnabled = false;
    bool tunerMute = false;
    float tunerReferenceA4 = 440.0f;

    bool overdriveEnabled = false;
    float drive = 2.5f;
    float tone = 0.25f;
    float overdriveMix = 1.0f;

    bool fuzzEnabled = false;
    float fuzzGain = 8.0f;
    float fuzzMix = 1.0f;

    bool ampEnabled = true;
    AmpModel ampModel = AmpModel::Clean;
    float ampGain = 5.0f;
    float ampGain2 = 5.0f;
    int ampMode = 0;
    float ampBass = 5.0f;
    float ampMid = 5.0f;
    float ampTreble = 5.0f;
    float ampMaster = 5.0f;

    bool chorusEnabled = false;
    float chorusRateHz = 0.8f;
    float chorusDepthMs = 4.0f;
    float chorusBaseMs = 14.0f;
    float chorusMix = 0.35f;

    bool delayEnabled = false;
    float delayMs = 320.0f;
    float delayFeedback = 0.35f;
    float delayMix = 0.30f;

    bool solsticeEnabled = false;
    float solsticeDecay = 0.65f;
    float solsticeDamping = 0.35f;
    float solsticeMix = 0.25f;

    float hpfHz = 0.0f;
    float lpfHz = 0.0f;
    std::array<float, 9> eqDb{};
};

class DspEngine {
public:
    void prepare(double sampleRate, float maxDelaySec = 2.0f, float maxChorusSec = 0.2f, int oversamplingFactor = 2) {
        sr_ = sampleRate > 0.0 ? sampleRate : 48000.0;

        tuner_.prepare(sr_, 2048);
        overdrive_.prepare(sr_, oversamplingFactor);
        fuzz_.prepare(sr_, oversamplingFactor);
        amp_.prepare(sr_, oversamplingFactor);
        osFactor_ = overdrive_.oversamplingFactor();
        chorus_.prepare(sr_, maxChorusSec);
        delay_.prepare(sr_, maxDelaySec);
        solstice_.prepare(sr_);
        eq_.prepare(sr_);

        switchFadeTotal_ = std::max(1, static_cast<int>(sr_ * 0.005));
        switchFadeRemaining_ = 0;
        prevAmpOut_ = 0.0f;
    }

    int oversamplingFactor() const { return osFactor_; }
    int latencySamples() const {
        return std::max({overdrive_.latencySamples(), fuzz_.latencySamples(), amp_.latencySamples()});
    }

    TunerReading tunerReading() const { return tuner_.reading(); }

    void setAmpModel(AmpModel model) {
        if (amp_.model() == model) return;
        amp_.setModel(model);
        switchFadeRemaining_ = switchFadeTotal_;
    }

    void setAmpModel(int index) { setAmpModel(ampModelFromIndex(index)); }
    AmpModel ampModel() const { return amp_.model(); }

    void reset() {
        tuner_.reset();
        overdrive_.reset();
        fuzz_.reset();
        amp_.reset();
        chorus_.reset();
        delay_.reset();
        solstice_.reset();
        eq_.reset();
        switchFadeRemaining_ = 0;
        prevAmpOut_ = 0.0f;
    }

    float processSample(float x, const Params& p) {
        if (p.bypass) return x;

        float s = x * p.inputGain;

        if (p.tunerEnabled) {
            tuner_.referenceA4 = p.tunerReferenceA4;
            tuner_.pushSample(s);
        }

        if (p.overdriveEnabled) {
            overdrive_.drive = p.drive;
            overdrive_.tone = p.tone;
            overdrive_.mix = p.overdriveMix;
            s = overdrive_.processSample(s);
        }

        if (p.fuzzEnabled) {
            fuzz_.gain = p.fuzzGain;
            fuzz_.mix = p.fuzzMix;
            s = fuzz_.processSample(s);
        }

        if (p.ampEnabled) {
            if (p.ampModel != amp_.model()) {
                setAmpModel(p.ampModel);
            }
            amp_.gain = p.ampGain;
            amp_.gain2 = p.ampGain2;
            amp_.mode = p.ampMode;
            amp_.bass = p.ampBass;
            amp_.mid = p.ampMid;
            amp_.treble = p.ampTreble;
            amp_.master = p.ampMaster;

            float ampOut = amp_.processSample(s);
            if (switchFadeRemaining_ > 0) {
                const float alpha = 1.0f - static_cast<float>(switchFadeRemaining_) / static_cast<float>(switchFadeTotal_);
                ampOut = prevAmpOut_ * (1.0f - alpha) + ampOut * alpha;
                --switchFadeRemaining_;
            }
            prevAmpOut_ = ampOut;
            s = ampOut;
        } else {
            prevAmpOut_ = s;
        }

        if (p.chorusEnabled) {
            chorus_.rateHz = p.chorusRateHz;
            chorus_.depthMs = p.chorusDepthMs;
            chorus_.baseMs = p.chorusBaseMs;
            chorus_.mix = p.chorusMix;
            s = chorus_.processSample(s);
        }

        if (p.delayEnabled) {
            delay_.delayMs = p.delayMs;
            delay_.feedback = p.delayFeedback;
            delay_.mix = p.delayMix;
            s = delay_.processSample(s);
        }

        if (p.solsticeEnabled) {
            solstice_.decay = p.solsticeDecay;
            solstice_.damping = p.solsticeDamping;
            solstice_.mix = p.solsticeMix;
            s = solstice_.processSample(s);
        }

        eq_.hpfHz = p.hpfHz;
        eq_.lpfHz = p.lpfHz;
        eq_.bandDb = p.eqDb;
        s = eq_.processSample(s) * p.outputGain;

        if (p.tunerEnabled && p.tunerMute) {
            return 0.0f;
        }

        const float m = std::clamp(p.mix, 0.0f, 1.0f);
        return x * (1.0f - m) + s * m;
    }

private:
    double sr_ = 48000.0;
    int osFactor_ = 2;

    Tuner tuner_;
    Overdrive overdrive_;
    Fuzz fuzz_;
    AmpHead amp_;
    Chorus chorus_;
    Delay delay_;
    Solstice solstice_;
    Eq eq_;

    int switchFadeTotal_ = 240;
    int switchFadeRemaining_ = 0;
    float prevAmpOut_ = 0.0f;
};