#include "PluginEditor.h"

#if NECTAR_HAS_WEB_ASSETS
#include "BinaryData.h"
#endif

namespace {
juce::String escapeJsString(const char* s) {
    if (s == nullptr) return {};
    return juce::String::fromUTF8(s).replace("\\", "\\\\").replace("'", "\\'");
}
} // namespace

NectarAudioProcessorEditor::NectarAudioProcessorEditor(NectarAudioProcessor& processor)
    : AudioProcessorEditor(&processor), processorRef_(processor) {
    auto& apvts = processorRef_.getAPVTS();

    for (auto* baseParam : processorRef_.getParameters()) {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(baseParam)) {
            auto slot = std::make_unique<ParamSyncSlot>();
            slot->id = ranged->getParameterID();
            slot->param = ranged;
            slotById_[slot->id] = slot.get();
            apvts.addParameterListener(slot->id, this);
            slots_.push_back(std::move(slot));
        }
    }

    auto opts = juce::WebBrowserComponent::Options{}
        .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options(
            juce::WebBrowserComponent::Options::WinWebView2{}
                .withUserDataFolder(
                    juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("NectarWebView2")))
        .withNativeIntegrationEnabled()
        .withEventListener("nectar-param", [this](const juce::var& payload) {
            handleParamFromUI(payload);
        })
        .withEventListener("nectar-window", [this](const juce::var& payload) {
            auto* obj = payload.getDynamicObject();
            if (obj == nullptr) return;
            const juce::String action = obj->getProperty("action").toString();

            juce::Component::SafePointer<NectarAudioProcessorEditor> safeThis(this);
            juce::MessageManager::callAsync([safeThis, action]() {
                if (safeThis == nullptr) return;
                auto* win = dynamic_cast<juce::ResizableWindow*>(safeThis->getTopLevelComponent());
                if (win == nullptr) return;

                if (action == "minimize") {
                    win->setMinimised(true);
                } else if (action == "toggle-fullscreen" || action == "maximize") {
                    win->setFullScreen(!win->isFullScreen());
                    safeThis->resized();
                    safeThis->repaint();
                }
            });
        })
        .withResourceProvider([this](const juce::String& url) {
            return getWebResource(url);
        });

    webView_ = std::make_unique<NectarWebView>(opts, [this]() {
        markAllParametersDirty();
    });
    addAndMakeVisible(*webView_);

    setSize(1100, 700);
    setResizable(true, true);

    const juce::String devUrl = juce::SystemStats::getEnvironmentVariable("NECTAR_DEV_URL", {});
    if (devUrl.isNotEmpty()) {
        webView_->goToURL(devUrl);
    } else {
        webView_->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());
    }

    startTimerHz(30);
}

NectarAudioProcessorEditor::~NectarAudioProcessorEditor() {
    stopTimer();
    auto& apvts = processorRef_.getAPVTS();
    for (const auto& slot : slots_) {
        apvts.removeParameterListener(slot->id, this);
    }
}

void NectarAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff111113));
}

void NectarAudioProcessorEditor::resized() {
    if (webView_ != nullptr) {
        webView_->setBounds(getLocalBounds());
    }
}

void NectarAudioProcessorEditor::parameterChanged(const juce::String& parameterID, float /*newValue*/) {
    auto it = slotById_.find(parameterID);
    if (it == slotById_.end()) return;

    ParamSyncSlot* slot = it->second;
    if (slot->fromUi.exchange(false, std::memory_order_relaxed)) {
        return;
    }
    slot->dirty.store(true, std::memory_order_release);
}

void NectarAudioProcessorEditor::timerCallback() {
    if (webView_ == nullptr) return;

    for (const auto& slot : slots_) {
        if (slot->dirty.exchange(false, std::memory_order_acq_rel)) {
            const float val = slot->param->convertFrom0to1(slot->param->getValue());
            pushParamToUI(slot->id, val);
        }
    }

    auto& apvts = processorRef_.getAPVTS();
    auto* tunerOnParam = apvts.getRawParameterValue("tuner.on");
    const bool tunerActive = tunerOnParam != nullptr && tunerOnParam->load(std::memory_order_relaxed) > 0.5f;

    if (!tunerActive) {
        if (wasTunerActive_) {
            wasTunerActive_ = false;
            webView_->evaluateJavascript(
                "window.nectar?.setTunerFromHost?.({hasSignal:false,locked:false,hz:0,cents:0,midiNote:-1,note:'--',octave:0});");
        }
        return;
    }

    wasTunerActive_ = true;
    const TunerSnapshot snap = processorRef_.getTunerSnapshot();
    const juce::String noteEscaped = escapeJsString(snap.note.data());

    const juce::String js =
        "window.nectar?.setTunerFromHost?.({"
        "hasSignal:" + juce::String(snap.hasSignal ? "true" : "false") + ","
        "locked:" + juce::String(snap.locked ? "true" : "false") + ","
        "hz:" + juce::String(snap.hz, 2) + ","
        "cents:" + juce::String(snap.cents, 2) + ","
        "midiNote:" + juce::String(snap.midiNote) + ","
        "note:'" + noteEscaped + "',"
        "octave:" + juce::String(snap.octave) +
        "});";

    webView_->evaluateJavascript(js);
}

void NectarAudioProcessorEditor::handleParamFromUI(const juce::var& payload) {
    auto* obj = payload.getDynamicObject();
    if (obj == nullptr) return;

    const juce::String id = obj->getProperty("id").toString();
    const float value = static_cast<float>(static_cast<double>(obj->getProperty("value")));

    auto it = slotById_.find(id);
    if (it == slotById_.end()) return;

    ParamSyncSlot* slot = it->second;
    slot->fromUi.store(true, std::memory_order_relaxed);
    slot->param->setValueNotifyingHost(slot->param->convertTo0to1(value));
    slot->fromUi.store(false, std::memory_order_relaxed);
}

void NectarAudioProcessorEditor::markAllParametersDirty() {
    for (const auto& slot : slots_) {
        slot->dirty.store(true, std::memory_order_release);
    }
}

void NectarAudioProcessorEditor::pushParamToUI(const juce::String& id, float value) {
    if (webView_ == nullptr) return;

    const juce::String escapedId = id.replace("\\", "\\\\").replace("'", "\\'");
    const juce::String js = "window.nectar?.setParamFromHost('" + escapedId + "', " + juce::String(value, 6) + ");";
    webView_->evaluateJavascript(js);
}

std::optional<juce::WebBrowserComponent::Resource> NectarAudioProcessorEditor::getWebResource(const juce::String& url) const {
    juce::String rel = url;
    if (const int q = rel.indexOfChar('?'); q >= 0) {
        rel = rel.substring(0, q);
    }
    while (rel.startsWithChar('/')) {
        rel = rel.substring(1);
    }
    if (rel.isEmpty()) {
        rel = "index.html";
    }

#if NECTAR_HAS_WEB_ASSETS
    const juce::String targetName = rel.replaceCharacter('/', '_').replaceCharacter('-', '_').replaceCharacter('.', '_');
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i) {
        if (juce::String(BinaryData::originalFilenames[i]) == rel ||
            juce::String(BinaryData::namedResourceList[i]) == targetName) {
            int dataSize = 0;
            if (const char* raw = BinaryData::getNamedResource(BinaryData::namedResourceList[i], dataSize)) {
                std::vector<std::byte> bytes(static_cast<size_t>(dataSize));
                std::memcpy(bytes.data(), raw, static_cast<size_t>(dataSize));
                return juce::WebBrowserComponent::Resource{std::move(bytes), getMimeType(rel)};
            }
        }
    }
#endif

    const juce::File distDir(NECTAR_FRONTEND_DIST_DIR);
    const juce::File file = distDir.getChildFile(rel);
    if (file.existsAsFile()) {
        juce::MemoryBlock mb;
        if (file.loadFileAsData(mb)) {
            const auto* ptr = static_cast<const std::byte*>(mb.getData());
            std::vector<std::byte> bytes(ptr, ptr + mb.getSize());
            return juce::WebBrowserComponent::Resource{std::move(bytes), getMimeType(rel)};
        }
    }

    return std::nullopt;
}

juce::String NectarAudioProcessorEditor::getMimeType(const juce::String& path) {
    if (path.endsWithIgnoreCase(".html")) return "text/html; charset=utf-8";
    if (path.endsWithIgnoreCase(".js") || path.endsWithIgnoreCase(".mjs")) return "application/javascript; charset=utf-8";
    if (path.endsWithIgnoreCase(".css")) return "text/css; charset=utf-8";
    if (path.endsWithIgnoreCase(".png")) return "image/png";
    if (path.endsWithIgnoreCase(".jpg") || path.endsWithIgnoreCase(".jpeg")) return "image/jpeg";
    if (path.endsWithIgnoreCase(".svg")) return "image/svg+xml";
    if (path.endsWithIgnoreCase(".json")) return "application/json; charset=utf-8";
    if (path.endsWithIgnoreCase(".woff2")) return "font/woff2";
    return "application/octet-stream";
}