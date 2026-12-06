#pragma once
#include "PluginProcessor.h"
class ResonanzLook final : public juce::LookAndFeel_V4 {
public:
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};
class ResonanzEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit ResonanzEditor(ResonanzProcessor&);
    ~ResonanzEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    ResonanzProcessor& processor;
    ResonanzLook look;
    juce::Slider mid, high, trim;
    juce::ToggleButton power { "POWER" }, clip { "SOFT CLIP" };
    juce::TextButton link { "LINK" };
    juce::ComboBox presets;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> midAttachment, highAttachment, trimAttachment;
    std::unique_ptr<ButtonAttachment> powerAttachment, clipAttachment;
    float peak = 0.0f;
    bool linked = false, syncing = false;
    void applyPreset(float, float, float);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzEditor)
};
