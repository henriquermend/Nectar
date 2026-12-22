#pragma once
#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class NectarAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                         private juce::AudioProcessorValueTreeState::Listener,
                                         private juce::Timer {
public:
    explicit NectarAudioProcessorEditor(NectarAudioProcessor& processor);
    ~NectarAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct ParamSyncSlot {
        juce::String id;
        juce::RangedAudioParameter* param = nullptr;
        std::atomic<bool> dirty{false};
        std::atomic<bool> fromUi{false};
    };

    class NectarWebView final : public juce::WebBrowserComponent {
    public:
        NectarWebView(const Options& opts, std::function<void()> onLoad)
            : juce::WebBrowserComponent(opts), onLoad_(std::move(onLoad)) {}

        void pageFinishedLoading(const juce::String& /*url*/) override {
            if (onLoad_) onLoad_();
        }

    private:
        std::function<void()> onLoad_;
    };

    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void timerCallback() override;

    void handleParamFromUI(const juce::var& payload);
    void markAllParametersDirty();
    void pushParamToUI(const juce::String& id, float value);

    std::optional<juce::WebBrowserComponent::Resource> getWebResource(const juce::String& url) const;
    static juce::String getMimeType(const juce::String& path);

    NectarAudioProcessor& processorRef_;
    std::vector<std::unique_ptr<ParamSyncSlot>> slots_;
    std::unordered_map<juce::String, ParamSyncSlot*> slotById_;
    std::unique_ptr<NectarWebView> webView_;
    bool wasTunerActive_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NectarAudioProcessorEditor)
};