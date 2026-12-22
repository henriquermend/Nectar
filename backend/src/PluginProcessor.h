#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <juce_audio_processors/juce_audio_processors.h>
#include "DspEngine.h"

struct TunerSnapshot {
    bool hasSignal = false;
    bool locked = false;
    int midiNote = -1;
    int octave = 0;
    float hz = 0.0f;
    float cents = 0.0f;
    std::array<char, 4> note{'-', '-', '\0', '\0'};
};

class NectarAudioProcessor final : public juce::AudioProcessor {
public:
    NectarAudioProcessor();
    ~NectarAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

   #ifdef JucePlugin_Name
    const juce::String getName() const override { return JucePlugin_Name; }
#else
    const juce::String getName() const override { return "Nectar"; }
#endif

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts_; }
    TunerSnapshot getTunerSnapshot() const;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    struct ParamPtrs {
        std::atomic<float>* inputGainDb = nullptr;
        std::atomic<float>* outputGainDb = nullptr;
        std::atomic<float>* ampSelect = nullptr;

        std::atomic<float>* tunerOn = nullptr;
        std::atomic<float>* tunerMute = nullptr;
        std::atomic<float>* tunerRefA4 = nullptr;

        std::atomic<float>* amp1Gain = nullptr;
        std::atomic<float>* amp1Bass = nullptr;
        std::atomic<float>* amp1Mid = nullptr;
        std::atomic<float>* amp1Treble = nullptr;
        std::atomic<float>* amp1Master = nullptr;

        std::atomic<float>* amp2Gain = nullptr;
        std::atomic<float>* amp2Mode = nullptr;
        std::atomic<float>* amp2Bass = nullptr;
        std::atomic<float>* amp2Mid = nullptr;
        std::atomic<float>* amp2Treble = nullptr;
        std::atomic<float>* amp2Master = nullptr;

        std::atomic<float>* amp3Gain1 = nullptr;
        std::atomic<float>* amp3Gain2 = nullptr;
        std::atomic<float>* amp3Bass = nullptr;
        std::atomic<float>* amp3Mid = nullptr;
        std::atomic<float>* amp3Treble = nullptr;
        std::atomic<float>* amp3Master = nullptr;

        std::atomic<float>* odOn = nullptr;
        std::atomic<float>* odGain = nullptr;
        std::atomic<float>* odTone = nullptr;
        std::atomic<float>* odVol = nullptr;

        std::atomic<float>* fuzzOn = nullptr;
        std::atomic<float>* fuzzDrive = nullptr;
        std::atomic<float>* fuzzOut = nullptr;

        std::atomic<float>* chorusOn = nullptr;
        std::atomic<float>* chorusRate = nullptr;
        std::atomic<float>* chorusDepth = nullptr;
        std::atomic<float>* chorusWarp = nullptr;

        std::atomic<float>* delayOn = nullptr;
        std::atomic<float>* delayTime = nullptr;
        std::atomic<float>* delaySpace = nullptr;
        std::atomic<float>* delayRepeat = nullptr;

        std::atomic<float>* solsticeOn = nullptr;
        std::atomic<float>* solsticeBloom = nullptr;
        std::atomic<float>* solsticeReverse = nullptr;
        std::atomic<float>* solsticeDecay = nullptr;

        std::atomic<float>* eqHpf = nullptr;
        std::atomic<float>* eqLpf = nullptr;
        std::array<std::atomic<float>*, 9> eqBands{};
    };

    struct SmoothedParams {
        juce::SmoothedValue<float> inputGain{1.0f};
        juce::SmoothedValue<float> outputGain{1.0f};

        juce::SmoothedValue<float> ampGain{5.0f};
        juce::SmoothedValue<float> ampGain2{5.0f};
        juce::SmoothedValue<float> ampBass{5.0f};
        juce::SmoothedValue<float> ampMid{5.0f};
        juce::SmoothedValue<float> ampTreble{5.0f};
        juce::SmoothedValue<float> ampMaster{5.0f};

        juce::SmoothedValue<float> odDrive{2.5f};
        juce::SmoothedValue<float> odTone{0.25f};
        juce::SmoothedValue<float> odMix{0.5f};

        juce::SmoothedValue<float> fuzzGain{8.0f};
        juce::SmoothedValue<float> fuzzMix{0.5f};

        juce::SmoothedValue<float> chorusMix{0.3f};
        juce::SmoothedValue<float> delayMix{0.4f};
        juce::SmoothedValue<float> solsticeMix{0.4f};

        juce::SmoothedValue<float> eqHpf{0.0f};
        juce::SmoothedValue<float> eqLpf{0.0f};
        std::array<juce::SmoothedValue<float>, 9> eqBands{};
    };

    void cacheParameterPointers();
    void updateTargetsFromAPVTS(bool snapToTarget);
    void stepSmoothedParams();

    juce::AudioProcessorValueTreeState apvts_;
    ParamPtrs ptrs_;
    SmoothedParams smooth_;
    std::array<DspEngine, 2> engines_;
    Params params_;

    std::atomic<uint32_t> tunerSeq_{0};
    std::atomic<int> tunerHasSignal_{0};
    std::atomic<int> tunerLocked_{0};
    std::atomic<int> tunerMidiNote_{-1};
    std::atomic<int> tunerOctave_{0};
    std::atomic<float> tunerHz_{0.0f};
    std::atomic<float> tunerCents_{0.0f};
    std::atomic<uint32_t> tunerNotePacked_{0};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NectarAudioProcessor)
};