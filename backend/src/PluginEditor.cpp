#include "PluginEditor.h"

NectarAudioProcessorEditor::NectarAudioProcessorEditor(NectarAudioProcessor& processor)
    : AudioProcessorEditor(&processor), processorRef_(processor) {
    juce::ignoreUnused(processorRef_);
    setSize(900, 560);
}

void NectarAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff19191b));

    g.setColour(juce::Colour(0xffe8e8ed));
    g.setFont(juce::FontOptions(24.0f, juce::Font::bold));
    g.drawFittedText("NECTAR", getLocalBounds().reduced(24), juce::Justification::centredTop, 1);

    g.setColour(juce::Colour(0xff8e8e98));
    g.setFont(juce::FontOptions(13.0f));
    g.drawFittedText("Standalone / VST3 Skeleton", getLocalBounds(), juce::Justification::centred, 1);
}

void NectarAudioProcessorEditor::resized() {
}
