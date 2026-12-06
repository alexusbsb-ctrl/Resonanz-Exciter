#include "PluginProcessor.h"
#include "PluginEditor.h"
ResonanzProcessor::ResonanzProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "ResonanzState", layout()),
      oversampling(2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true) {
    midParam = parameters.getRawParameterValue("mid");
    highParam = parameters.getRawParameterValue("high");
    trimParam = parameters.getRawParameterValue("trim");
    powerParam = parameters.getRawParameterValue("power");
    clipParam = parameters.getRawParameterValue("clip");
}
juce::AudioProcessorValueTreeState::ParameterLayout ResonanzProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mid", 1}, "Mid Air", 0.0f, 100.0f, 20.0f));
    p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"high", 1}, "High Air", 0.0f, 100.0f, 30.0f));
    p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"trim", 1}, "Output Trim", -18.0f, 6.0f, -4.0f));
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"power", 1}, "Power", true));
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"clip", 1}, "Soft Clipper", true));
    return p;
}
bool ResonanzProcessor::isBusesLayoutSupported(const BusesLayout& b) const {
    const auto out = b.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) && out == b.getMainInputChannelSet();
}
void ResonanzProcessor::prepareToPlay(double sr, int block) {
    maxBlock = juce::jmax(1, block);
    oversampling.initProcessing(static_cast<std::size_t>(maxBlock));
    oversampling.reset();
    const double osRate = sr * static_cast<double>(oversampling.getOversamplingFactor());
    for (auto& model : models) model.prepare(osRate);
    midSmooth.reset(osRate, 0.025);
    highSmooth.reset(osRate, 0.025);
    trimSmooth.reset(osRate, 0.025);
    midSmooth.setCurrentAndTargetValue(midParam->load() * 0.01f);
    highSmooth.setCurrentAndTargetValue(highParam->load() * 0.01f);
    trimSmooth.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(trimParam->load()));
    setLatencySamples(static_cast<int>(std::round(oversampling.getLatencyInSamples())));
}
void ResonanzProcessor::releaseResources() {
    oversampling.reset();
    for (auto& model : models) model.reset();
    outputPeak.store(0.0f);
}
void ResonanzProcessor::finalizeOutput(juce::AudioBuffer<float>& buffer, bool soft) noexcept {
    float peak = 0.0f;
    bool clipped = false;
    for (int c = 0; c < buffer.getNumChannels(); ++c) {
        auto* data = buffer.getWritePointer(c);
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            const float raw = data[i];
            clipped = clipped || !std::isfinite(raw) || std::abs(raw) > resonanz::ceiling;
            data[i] = resonanz::protectOutput(raw, soft);
            peak = juce::jmax(peak, std::abs(data[i]));
        }
    }
    outputPeak.store(peak, std::memory_order_relaxed);
    limiting.store(clipped, std::memory_order_relaxed);
}
void ResonanzProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    processAudio(buffer, false);
}
void ResonanzProcessor::processAudio(juce::AudioBuffer<float>& buffer, bool hostBypassed) {
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin(2, juce::jmin(getTotalNumInputChannels(), buffer.getNumChannels()));
    for (int c = channels; c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, buffer.getNumSamples());
    for (int c = 0; c < channels; ++c) {
        auto* samples = buffer.getWritePointer(c);
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            if (!std::isfinite(samples[i])) models[static_cast<std::size_t>(c)].reset();
            samples[i] = std::clamp(resonanz::finiteSample(samples[i]), -8.0f, 8.0f);
        }
    }
    const bool active = !hostBypassed && powerParam->load() >= 0.5f;
    midSmooth.setTargetValue(active ? midParam->load() * 0.01f : 0.0f);
    highSmooth.setTargetValue(active ? highParam->load() * 0.01f : 0.0f);
    trimSmooth.setTargetValue(active ? juce::Decibels::decibelsToGain(trimParam->load()) : 1.0f);
    // Split unusual host blocks: never allocate or resize on the audio thread.
    if (channels > 0 && maxBlock > 0) {
        juce::dsp::AudioBlock<float> all(buffer);
        auto audio = all.getSubsetChannelBlock(0, static_cast<std::size_t>(channels));
        for (std::size_t offset = 0; offset < audio.getNumSamples();) {
            const auto count = std::min(static_cast<std::size_t>(maxBlock), audio.getNumSamples() - offset);
            auto block = audio.getSubBlock(offset, count);
            auto up = oversampling.processSamplesUp(block);
            for (std::size_t i = 0; i < up.getNumSamples(); ++i) {
                const float m = midSmooth.getNextValue(), h = highSmooth.getNextValue(), gain = trimSmooth.getNextValue();
                for (std::size_t c = 0; c < static_cast<std::size_t>(channels); ++c)
                    up.getChannelPointer(c)[i] = models[c].tick(up.getChannelPointer(c)[i], m, h) * gain;
            }
            oversampling.processSamplesDown(block);
            offset += count;
        }
    }
    // FINAL stage, after downsampling: mandatory NaN/Inf/denormal cleanup and
    // sample-peak ceiling even with Power off or the optional soft clip disabled.
    finalizeOutput(buffer, !hostBypassed && clipParam->load() >= 0.5f);
}
void ResonanzProcessor::processBlockBypassed(juce::AudioBuffer<float>& b, juce::MidiBuffer&) {
    // Same oversampling path and latency, ramping excitation/trim to dry.
    // The final hard ceiling and sample sanitizer remain mandatory.
    processAudio(b, true);
}
juce::AudioProcessorEditor* ResonanzProcessor::createEditor() { return new ResonanzEditor(*this); }
void ResonanzProcessor::getStateInformation(juce::MemoryBlock& dest) {
    if (auto xml = parameters.copyState().createXml()) copyXmlToBinary(*xml, dest);
}
void ResonanzProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzProcessor(); }
