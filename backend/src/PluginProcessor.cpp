#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

NectarAudioProcessor::NectarAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)) {
}

void NectarAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/) {
    for (auto& eng : engines_) {
        eng.prepare(sampleRate);
    }
    setLatencySamples(engines_[0].latencySamples());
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

    const int totalInputChannels = getTotalNumInputChannels();
    const int totalOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = totalInputChannels; ch < totalOutputChannels; ++ch) {
        buffer.clear(ch, 0, numSamples);
    }

    const int activeChannels = std::min(totalInputChannels, static_cast<int>(engines_.size()));
    for (int ch = 0; ch < activeChannels; ++ch) {
        float* channelData = buffer.getWritePointer(ch);
        auto& eng = engines_[static_cast<size_t>(ch)];
        for (int i = 0; i < numSamples; ++i) {
            channelData[i] = eng.processSample(channelData[i], params_);
        }
    }
}

juce::AudioProcessorEditor* NectarAudioProcessor::createEditor() {
    return new NectarAudioProcessorEditor(*this);
}

void NectarAudioProcessor::getStateInformation(juce::MemoryBlock& /*destData*/) {
}

void NectarAudioProcessor::setStateInformation(const void* /*data*/, int /*sizeInBytes*/) {
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new NectarAudioProcessor();
}
