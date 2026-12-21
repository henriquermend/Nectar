#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class NectarAudioProcessorEditor final : public juce::AudioProcessorEditor {
public:
    explicit NectarAudioProcessorEditor(NectarAudioProcessor& processor);
    ~NectarAudioProcessorEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    NectarAudioProcessor& processorRef_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NectarAudioProcessorEditor)
};
