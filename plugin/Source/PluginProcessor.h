#pragma once
#include <JuceHeader.h>
#include "ExciterDSP.h"
class ResonanzProcessor final : public juce::AudioProcessor {
public:
    ResonanzProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz Exciter"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float> outputPeak { 0.0f };
    std::atomic<bool> limiting { false };
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void processAudio(juce::AudioBuffer<float>&, bool hostBypassed);
    void finalizeOutput(juce::AudioBuffer<float>&, bool) noexcept;
    std::array<resonanz::ExciterDSP, 2> models;
    juce::dsp::Oversampling<float> oversampling;
    juce::SmoothedValue<float> midSmooth, highSmooth, trimSmooth;
    std::atomic<float>* midParam = nullptr;
    std::atomic<float>* highParam = nullptr;
    std::atomic<float>* trimParam = nullptr;
    std::atomic<float>* powerParam = nullptr;
    std::atomic<float>* clipParam = nullptr;
    int maxBlock = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzProcessor)
};
