#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace {

constexpr double kSmoothSeconds = 0.02;

std::unique_ptr<juce::AudioParameterFloat> makeFloatParam(
    const juce::String& id, const juce::String& name,
    float minVal, float maxVal, float defaultVal, float step = 0.0f) {
    return std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{id, 1},
        name,
        juce::NormalisableRange<float>(minVal, maxVal, step),
        defaultVal);
}

std::unique_ptr<juce::AudioParameterFloat> makeKnob10(
    const juce::String& id, const juce::String& name, float defaultVal = 5.0f) {
    return makeFloatParam(id, name, 0.0f, 10.0f, defaultVal, 0.01f);
}

std::unique_ptr<juce::AudioParameterBool> makeSwitch(
    const juce::String& id, const juce::String& name, bool defaultVal = false) {
    return std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id, 1}, name, defaultVal);
}

float dbToLinear(float db) {
    return std::pow(10.0f, db * 0.05f);
}

inline float sanitizeSample(float s) {
    return std::isfinite(s) ? s : 0.0f;
}

inline void setSmoothTarget(juce::SmoothedValue<float>& sv, float target, bool snap) {
    if (snap) {
        sv.setCurrentAndTargetValue(target);
    } else {
        sv.setTargetValue(target);
    }
}

uint32_t packNoteName(const char* name) {
    uint32_t packed = 0;
    if (!name) return packed;
    for (int i = 0; i < 3 && name[i] != '\0'; ++i) {
        packed |= static_cast<uint8_t>(name[i]) << (i * 8);
    }
    return packed;
}

} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout NectarAudioProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Globais
    params.push_back(makeFloatParam("input.gain", "Input", -24.0f, 24.0f, 0.0f, 0.1f));
    params.push_back(makeFloatParam("gate.threshold", "Gate", -96.0f, 0.0f, -60.0f, 0.1f));
    params.push_back(makeSwitch("gate.on", "Gate On", true));
    params.push_back(makeFloatParam("transpose", "Transpose", -12.0f, 12.0f, 0.0f, 1.0f));
    params.push_back(makeSwitch("doubler.on", "Doubler On", false));
    params.push_back(makeFloatParam("doubler.time", "Doubler", 0.0f, 20.0f, 6.0f, 0.01f));
    params.push_back(makeFloatParam("output.gain", "Output", -24.0f, 12.0f, 0.0f, 0.1f));
    params.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"amp.select", 1}, "Amp", 0, 2, 0));

    // Afinador cromático
    params.push_back(makeSwitch("tuner.on", "Tuner", false));
    params.push_back(makeSwitch("tuner.mute", "Tuner Mute", false));
    params.push_back(makeFloatParam("tuner.ref", "Tuner Ref A4", 415.0f, 466.0f, 440.0f, 0.1f));

    // Amps
    params.push_back(makeKnob10("amp1.gain", "Amp 1 Gain"));
    params.push_back(makeKnob10("amp1.bass", "Amp 1 Bass"));
    params.push_back(makeKnob10("amp1.mid", "Amp 1 Mid"));
    params.push_back(makeKnob10("amp1.treble", "Amp 1 Treble"));
    params.push_back(makeKnob10("amp1.reverb", "Amp 1 Reverb"));
    params.push_back(makeKnob10("amp1.master", "Amp 1 Master"));

    params.push_back(makeKnob10("amp2.gain", "Amp 2 Gain"));
    params.push_back(makeSwitch("amp2.mode", "Amp 2 CH/Mode", false));
    params.push_back(makeKnob10("amp2.bass", "Amp 2 Bass"));
    params.push_back(makeKnob10("amp2.mid", "Amp 2 Mid"));
    params.push_back(makeKnob10("amp2.treble", "Amp 2 Treble"));
    params.push_back(makeKnob10("amp2.master", "Amp 2 Master"));

    params.push_back(makeKnob10("amp3.gain1", "Amp 3 Gain 1"));
    params.push_back(makeKnob10("amp3.gain2", "Amp 3 Gain 2"));
    params.push_back(makeKnob10("amp3.bass", "Amp 3 Bass"));
    params.push_back(makeKnob10("amp3.mid", "Amp 3 Mid"));
    params.push_back(makeKnob10("amp3.treble", "Amp 3 Treble"));
    params.push_back(makeKnob10("amp3.reverb", "Amp 3 Reverb"));
    params.push_back(makeKnob10("amp3.master", "Amp 3 Master"));

    // Pedais pre-amp
    params.push_back(makeSwitch("pedal.coconut.on", "Coconut", false));
    params.push_back(makeKnob10("pedal.coconut.comp", "Coconut Comp"));
    params.push_back(makeKnob10("pedal.coconut.blend", "Coconut Blend", 10.0f));
    params.push_back(makeKnob10("pedal.coconut.level", "Coconut Level"));

    params.push_back(makeSwitch("pedal.yuzu.on", "Yuzu", false));
    params.push_back(makeKnob10("pedal.yuzu.gain", "Yuzu Gain"));
    params.push_back(makeKnob10("pedal.yuzu.tone", "Yuzu Tone"));
    params.push_back(makeKnob10("pedal.yuzu.vol", "Yuzu Vol"));

    params.push_back(makeSwitch("pedal.dragonfruit.on", "Dragon Fruit", false));
    params.push_back(makeKnob10("pedal.dragonfruit.drive", "Dragon Fruit Drive"));
    params.push_back(makeKnob10("pedal.dragonfruit.clarity", "Dragon Fruit Clarity"));
    params.push_back(makeKnob10("pedal.dragonfruit.out", "Dragon Fruit Out"));

    // Pedais pos-amp
    params.push_back(makeSwitch("pedal.cassette.on", "Cassette", false));
    params.push_back(makeKnob10("pedal.cassette.rate", "Cassette Rate"));
    params.push_back(makeKnob10("pedal.cassette.depth", "Cassette Depth"));
    params.push_back(makeKnob10("pedal.cassette.warp", "Cassette Warp", 3.0f));

    params.push_back(makeSwitch("pedal.solstice.on", "Solstice", false));
    params.push_back(makeKnob10("pedal.solstice.bloom", "Solstice Bloom"));
    params.push_back(makeKnob10("pedal.solstice.reverse", "Solstice Reverse"));
    params.push_back(makeKnob10("pedal.solstice.decay", "Solstice Decay"));

    params.push_back(makeSwitch("pedal.2am.on", "2AM", false));
    params.push_back(makeKnob10("pedal.2am.time", "2AM Time"));
    params.push_back(makeKnob10("pedal.2am.space", "2AM Space"));
    params.push_back(makeKnob10("pedal.2am.repeat", "2AM Repeat"));

    // Cab / Mic
    params.push_back(makeFloatParam("cab.mic1.x", "Mic 1 X", 0.0f, 1.0f, 0.45f, 0.01f));
    params.push_back(makeFloatParam("cab.mic1.y", "Mic 1 Y", 0.0f, 1.0f, 0.42f, 0.01f));
    params.push_back(makeFloatParam("cab.mic2.x", "Mic 2 X", 0.0f, 1.0f, 0.62f, 0.01f));
    params.push_back(makeFloatParam("cab.mic2.y", "Mic 2 Y", 0.0f, 1.0f, 0.60f, 0.01f));

    // EQ grafico 9 bandas + HPF/LPF
    const char* eqFreqs[9] = {"63", "125", "250", "500", "1k", "2k", "4k", "8k", "16k"};
    for (int i = 0; i < 9; ++i) {
        params.push_back(makeFloatParam(
            "eq.band" + juce::String(i),
            "EQ " + juce::String(eqFreqs[i]),
            -12.0f, 12.0f, 0.0f, 0.1f));
    }
    params.push_back(makeFloatParam("eq.hpf", "HPF", 20.0f, 500.0f, 20.0f, 1.0f));
    params.push_back(makeFloatParam("eq.lpf", "LPF", 2000.0f, 20000.0f, 20000.0f, 1.0f));

    return {params.begin(), params.end()};
}

NectarAudioProcessor::NectarAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "NECTAR_PARAMS", createParameterLayout()) {
    cacheParameterPointers();
    tunerNotePacked_.store(packNoteName("--"), std::memory_order_relaxed);
}

TunerSnapshot NectarAudioProcessor::getTunerSnapshot() const {
    TunerSnapshot snap{};
    for (int attempt = 0; attempt < 4; ++attempt) {
        const uint32_t seq1 = tunerSeq_.load(std::memory_order_acquire);
        if (seq1 & 1u) continue;

        snap.hasSignal = tunerHasSignal_.load(std::memory_order_relaxed) != 0;
        snap.locked = tunerLocked_.load(std::memory_order_relaxed) != 0;
        snap.midiNote = tunerMidiNote_.load(std::memory_order_relaxed);
        snap.octave = tunerOctave_.load(std::memory_order_relaxed);
        snap.hz = tunerHz_.load(std::memory_order_relaxed);
        snap.cents = tunerCents_.load(std::memory_order_relaxed);
        const uint32_t packed = tunerNotePacked_.load(std::memory_order_relaxed);

        const uint32_t seq2 = tunerSeq_.load(std::memory_order_acquire);
        if (seq1 == seq2 && !(seq2 & 1u)) {
            snap.note[0] = static_cast<char>((packed >> 0) & 0xffu);
            snap.note[1] = static_cast<char>((packed >> 8) & 0xffu);
            snap.note[2] = static_cast<char>((packed >> 16) & 0xffu);
            snap.note[3] = '\0';
            if (snap.note[0] == '\0') {
                snap.note[0] = '-';
                snap.note[1] = '-';
            }
            return snap;
        }
    }
    return snap;
}

void NectarAudioProcessor::cacheParameterPointers() {
    auto raw = [this](const char* id) { return apvts_.getRawParameterValue(id); };

    ptrs_.inputGainDb = raw("input.gain");
    ptrs_.outputGainDb = raw("output.gain");
    ptrs_.ampSelect = raw("amp.select");
    ptrs_.tunerOn = raw("tuner.on");
    ptrs_.tunerMute = raw("tuner.mute");
    ptrs_.tunerRefA4 = raw("tuner.ref");

    ptrs_.amp1Gain = raw("amp1.gain");
    ptrs_.amp1Bass = raw("amp1.bass");
    ptrs_.amp1Mid = raw("amp1.mid");
    ptrs_.amp1Treble = raw("amp1.treble");
    ptrs_.amp1Master = raw("amp1.master");

    ptrs_.amp2Gain = raw("amp2.gain");
    ptrs_.amp2Mode = raw("amp2.mode");
    ptrs_.amp2Bass = raw("amp2.bass");
    ptrs_.amp2Mid = raw("amp2.mid");
    ptrs_.amp2Treble = raw("amp2.treble");
    ptrs_.amp2Master = raw("amp2.master");

    ptrs_.amp3Gain1 = raw("amp3.gain1");
    ptrs_.amp3Gain2 = raw("amp3.gain2");
    ptrs_.amp3Bass = raw("amp3.bass");
    ptrs_.amp3Mid = raw("amp3.mid");
    ptrs_.amp3Treble = raw("amp3.treble");
    ptrs_.amp3Master = raw("amp3.master");

    ptrs_.odOn = raw("pedal.yuzu.on");
    ptrs_.odGain = raw("pedal.yuzu.gain");
    ptrs_.odTone = raw("pedal.yuzu.tone");
    ptrs_.odVol = raw("pedal.yuzu.vol");

    ptrs_.fuzzOn = raw("pedal.dragonfruit.on");
    ptrs_.fuzzDrive = raw("pedal.dragonfruit.drive");
    ptrs_.fuzzOut = raw("pedal.dragonfruit.out");

    ptrs_.chorusOn = raw("pedal.cassette.on");
    ptrs_.chorusRate = raw("pedal.cassette.rate");
    ptrs_.chorusDepth = raw("pedal.cassette.depth");
    ptrs_.chorusWarp = raw("pedal.cassette.warp");

    ptrs_.delayOn = raw("pedal.2am.on");
    ptrs_.delayTime = raw("pedal.2am.time");
    ptrs_.delaySpace = raw("pedal.2am.space");
    ptrs_.delayRepeat = raw("pedal.2am.repeat");

    ptrs_.solsticeOn = raw("pedal.solstice.on");
    ptrs_.solsticeBloom = raw("pedal.solstice.bloom");
    ptrs_.solsticeReverse = raw("pedal.solstice.reverse");
    ptrs_.solsticeDecay = raw("pedal.solstice.decay");

    ptrs_.eqHpf = raw("eq.hpf");
    ptrs_.eqLpf = raw("eq.lpf");
    for (size_t i = 0; i < ptrs_.eqBands.size(); ++i) {
        ptrs_.eqBands[i] = apvts_.getRawParameterValue("eq.band" + juce::String(static_cast<int>(i)));
    }
}

void NectarAudioProcessor::updateTargetsFromAPVTS(bool snapToTarget) {
    auto load = [](const std::atomic<float>* p, float fallback) {
        return p ? p->load(std::memory_order_relaxed) : fallback;
    };

    setSmoothTarget(smooth_.inputGain, dbToLinear(load(ptrs_.inputGainDb, 0.0f)), snapToTarget);
    setSmoothTarget(smooth_.outputGain, dbToLinear(load(ptrs_.outputGainDb, 0.0f)), snapToTarget);

    params_.tunerEnabled = load(ptrs_.tunerOn, 0.0f) > 0.5f;
    params_.tunerMute = load(ptrs_.tunerMute, 0.0f) > 0.5f;
    params_.tunerReferenceA4 = load(ptrs_.tunerRefA4, 440.0f);

    const int ampIdx = static_cast<int>(std::lround(load(ptrs_.ampSelect, 0.0f)));
    params_.ampModel = ampModelFromIndex(ampIdx);
    if (params_.ampModel == AmpModel::Clean) {
        setSmoothTarget(smooth_.ampGain, load(ptrs_.amp1Gain, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampGain2, 5.0f, snapToTarget);
        setSmoothTarget(smooth_.ampBass, load(ptrs_.amp1Bass, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampMid, load(ptrs_.amp1Mid, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampTreble, load(ptrs_.amp1Treble, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampMaster, load(ptrs_.amp1Master, 5.0f), snapToTarget);
    } else if (params_.ampModel == AmpModel::Crunch) {
        setSmoothTarget(smooth_.ampGain, load(ptrs_.amp2Gain, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampGain2, 5.0f, snapToTarget);
        params_.ampMode = load(ptrs_.amp2Mode, 0.0f) > 0.5f ? 1 : 0;
        setSmoothTarget(smooth_.ampBass, load(ptrs_.amp2Bass, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampMid, load(ptrs_.amp2Mid, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampTreble, load(ptrs_.amp2Treble, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampMaster, load(ptrs_.amp2Master, 5.0f), snapToTarget);
    } else {
        setSmoothTarget(smooth_.ampGain, load(ptrs_.amp3Gain1, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampGain2, load(ptrs_.amp3Gain2, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampBass, load(ptrs_.amp3Bass, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampMid, load(ptrs_.amp3Mid, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampTreble, load(ptrs_.amp3Treble, 5.0f), snapToTarget);
        setSmoothTarget(smooth_.ampMaster, load(ptrs_.amp3Master, 5.0f), snapToTarget);
    }

    // Overdrive (Yuzu)
    params_.overdriveEnabled = load(ptrs_.odOn, 0.0f) > 0.5f;
    setSmoothTarget(smooth_.odDrive, 1.0f + load(ptrs_.odGain, 5.0f) * 0.6f, snapToTarget);
    setSmoothTarget(smooth_.odTone, load(ptrs_.odTone, 5.0f) * 0.1f, snapToTarget);
    setSmoothTarget(smooth_.odMix, load(ptrs_.odVol, 5.0f) * 0.1f, snapToTarget);

    // Fuzz (Dragon Fruit)
    params_.fuzzEnabled = load(ptrs_.fuzzOn, 0.0f) > 0.5f;
    setSmoothTarget(smooth_.fuzzGain, 1.0f + load(ptrs_.fuzzDrive, 5.0f) * 1.4f, snapToTarget);
    setSmoothTarget(smooth_.fuzzMix, load(ptrs_.fuzzOut, 5.0f) * 0.1f, snapToTarget);

    // Chorus (Cassette)
    params_.chorusEnabled = load(ptrs_.chorusOn, 0.0f) > 0.5f;
    params_.chorusRateHz = 0.1f + load(ptrs_.chorusRate, 5.0f) * 0.3f;
    params_.chorusDepthMs = load(ptrs_.chorusDepth, 5.0f) * 0.8f;
    setSmoothTarget(smooth_.chorusMix, load(ptrs_.chorusWarp, 3.0f) * 0.1f, snapToTarget);

    // Delay (2AM)
    params_.delayEnabled = load(ptrs_.delayOn, 0.0f) > 0.5f;
    params_.delayMs = 40.0f + load(ptrs_.delayTime, 5.0f) * 80.0f;
    params_.delayFeedback = load(ptrs_.delayRepeat, 5.0f) * 0.085f;
    setSmoothTarget(smooth_.delayMix, load(ptrs_.delaySpace, 5.0f) * 0.08f, snapToTarget);

    // Reverb (Solstice)
    params_.solsticeEnabled = load(ptrs_.solsticeOn, 0.0f) > 0.5f;
    params_.solsticeDamping = load(ptrs_.solsticeReverse, 5.0f) * 0.08f;
    params_.solsticeDecay = 0.2f + load(ptrs_.solsticeDecay, 5.0f) * 0.072f;
    setSmoothTarget(smooth_.solsticeMix, load(ptrs_.solsticeBloom, 5.0f) * 0.08f, snapToTarget);

    // EQ
    const float hpf = load(ptrs_.eqHpf, 20.0f);
    const float lpf = load(ptrs_.eqLpf, 20000.0f);
    setSmoothTarget(smooth_.eqHpf, (hpf <= 20.5f) ? 0.0f : hpf, snapToTarget);
    setSmoothTarget(smooth_.eqLpf, (lpf >= 19950.0f) ? 0.0f : lpf, snapToTarget);
    for (size_t i = 0; i < smooth_.eqBands.size(); ++i) {
        setSmoothTarget(smooth_.eqBands[i], load(ptrs_.eqBands[i], 0.0f), snapToTarget);
    }
}

void NectarAudioProcessor::stepSmoothedParams() {
    params_.inputGain = smooth_.inputGain.getNextValue();
    params_.outputGain = smooth_.outputGain.getNextValue();

    params_.ampGain = smooth_.ampGain.getNextValue();
    params_.ampGain2 = smooth_.ampGain2.getNextValue();
    params_.ampBass = smooth_.ampBass.getNextValue();
    params_.ampMid = smooth_.ampMid.getNextValue();
    params_.ampTreble = smooth_.ampTreble.getNextValue();
    params_.ampMaster = smooth_.ampMaster.getNextValue();

    params_.drive = smooth_.odDrive.getNextValue();
    params_.tone = smooth_.odTone.getNextValue();
    params_.overdriveMix = smooth_.odMix.getNextValue();

    params_.fuzzGain = smooth_.fuzzGain.getNextValue();
    params_.fuzzMix = smooth_.fuzzMix.getNextValue();

    params_.chorusMix = smooth_.chorusMix.getNextValue();
    params_.delayMix = smooth_.delayMix.getNextValue();
    params_.solsticeMix = smooth_.solsticeMix.getNextValue();

    params_.hpfHz = smooth_.eqHpf.getNextValue();
    params_.lpfHz = smooth_.eqLpf.getNextValue();
    for (size_t i = 0; i < params_.eqDb.size(); ++i) {
        params_.eqDb[i] = smooth_.eqBands[i].getNextValue();
    }
}

void NectarAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/) {
    const double sr = sampleRate > 0.0 ? sampleRate : 48000.0;
    for (auto& eng : engines_) {
        eng.prepare(sr);
    }
    setLatencySamples(engines_[0].latencySamples());

    smooth_.inputGain.reset(sr, kSmoothSeconds);
    smooth_.outputGain.reset(sr, kSmoothSeconds);
    smooth_.ampGain.reset(sr, kSmoothSeconds);
    smooth_.ampGain2.reset(sr, kSmoothSeconds);
    smooth_.ampBass.reset(sr, kSmoothSeconds);
    smooth_.ampMid.reset(sr, kSmoothSeconds);
    smooth_.ampTreble.reset(sr, kSmoothSeconds);
    smooth_.ampMaster.reset(sr, kSmoothSeconds);
    smooth_.odDrive.reset(sr, kSmoothSeconds);
    smooth_.odTone.reset(sr, kSmoothSeconds);
    smooth_.odMix.reset(sr, kSmoothSeconds);
    smooth_.fuzzGain.reset(sr, kSmoothSeconds);
    smooth_.fuzzMix.reset(sr, kSmoothSeconds);
    smooth_.chorusMix.reset(sr, kSmoothSeconds);
    smooth_.delayMix.reset(sr, kSmoothSeconds);
    smooth_.solsticeMix.reset(sr, kSmoothSeconds);
    smooth_.eqHpf.reset(sr, kSmoothSeconds);
    smooth_.eqLpf.reset(sr, kSmoothSeconds);
    for (auto& b : smooth_.eqBands) {
        b.reset(sr, kSmoothSeconds);
    }

    updateTargetsFromAPVTS(true);
    stepSmoothedParams();
}

void NectarAudioProcessor::releaseResources() {
    for (auto& eng : engines_) {
        eng.reset();
    }
}

bool NectarAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto& in = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) {
        return false;
    }
    return in == out;
}

void NectarAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& /*midiMessages*/) {
    juce::ScopedNoDenormals noDenormals;

    updateTargetsFromAPVTS(false);

    const int totalInputChannels = getTotalNumInputChannels();
    const int totalOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = totalInputChannels; ch < totalOutputChannels; ++ch) {
        buffer.clear(ch, 0, numSamples);
    }

    const int activeChannels = std::min(totalInputChannels, static_cast<int>(engines_.size()));
    for (int i = 0; i < numSamples; ++i) {
        stepSmoothedParams();
        for (int ch = 0; ch < activeChannels; ++ch) {
            float* channelData = buffer.getWritePointer(ch);
            const float inSample = sanitizeSample(channelData[i]);
            const float outSample = engines_[static_cast<size_t>(ch)].processSample(inSample, params_);
            channelData[i] = sanitizeSample(outSample);
        }
    }

    if (activeChannels > 0) {
        const TunerReading tr = engines_[0].tunerReading();
        const uint32_t seq = tunerSeq_.load(std::memory_order_relaxed);
        tunerSeq_.store(seq + 1u, std::memory_order_release);

        tunerHasSignal_.store(tr.hasSignal ? 1 : 0, std::memory_order_relaxed);
        tunerLocked_.store(tr.locked ? 1 : 0, std::memory_order_relaxed);
        tunerMidiNote_.store(tr.midiNote, std::memory_order_relaxed);
        tunerOctave_.store(tr.octave, std::memory_order_relaxed);
        tunerHz_.store(tr.frequencyHz, std::memory_order_relaxed);
        tunerCents_.store(tr.cents, std::memory_order_relaxed);
        tunerNotePacked_.store(packNoteName(tr.noteName), std::memory_order_relaxed);

        tunerSeq_.store(seq + 2u, std::memory_order_release);
    }
}

juce::AudioProcessorEditor* NectarAudioProcessor::createEditor() {
    return new NectarAudioProcessorEditor(*this);
}

void NectarAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts_.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml != nullptr) {
        copyXmlToBinary(*xml, destData);
    }
}

void NectarAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts_.state.getType())) {
        apvts_.replaceState(juce::ValueTree::fromXml(*xmlState));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new NectarAudioProcessor();
}