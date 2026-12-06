#include "PluginEditor.h"
namespace {
const auto ink = juce::Colour::fromRGB(14, 24, 28);
const auto ice = juce::Colour::fromRGB(201, 224, 231);
const auto muted = juce::Colour::fromRGB(118, 151, 163);
const auto cyan = juce::Colour::fromRGB(101, 225, 245);
const auto mint = juce::Colour::fromRGB(138, 245, 207);
}
void ResonanzLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& slider) {
    auto r = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h)).reduced(16);
    auto diameter = juce::jmin(r.getWidth(), r.getHeight());
    r = r.withSizeKeepingCentre(diameter, diameter);
    const auto accent = slider.getName() == "high" ? mint : cyan;
    juce::DropShadow(ink.withAlpha(0.3f), 15, {5, 7}).drawForRectangle(g, r.toNearestInt());
    g.setGradientFill(juce::ColourGradient(juce::Colour::fromRGB(238, 249, 252), r.getX(), r.getY(), ice, r.getRight(), r.getBottom(), false));
    g.fillEllipse(r);
    g.setColour(juce::Colours::white.withAlpha(0.8f)); g.drawEllipse(r.reduced(1), 2);
    juce::Path arc;
    arc.addCentredArc(r.getCentreX(), r.getCentreY(), diameter * 0.5f - 4, diameter * 0.5f - 4, 0, start, start + pos * (end - start), true);
    g.setColour(accent); g.strokePath(arc, juce::PathStrokeType(3));
    const float angle = start + pos * (end - start);
    const auto centre = r.getCentre();
    const auto point = centre.getPointOnCircumference(diameter * 0.4f, angle);
    const auto outer = centre.getPointOnCircumference(diameter * 0.48f, angle);
    g.setColour(muted); g.drawLine({point, outer}, 2);
    g.setFont(juce::Font(juce::FontOptions(diameter * 0.23f)));
    g.drawText(juce::String(slider.getValue(), 0), r.toNearestInt().translated(0, -5), juce::Justification::centred);
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.drawText(slider.getName() == "high" ? "HIGH AIR" : "MID AIR", r.toNearestInt().translated(0, 25), juce::Justification::centred);
}
ResonanzEditor::ResonanzEditor(ResonanzProcessor& p) : AudioProcessorEditor(p), processor(p) {
    setLookAndFeel(&look);
    for (auto* s : { &mid, &high }) {
        s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s->setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        s->setDoubleClickReturnValue(true, s == &mid ? 20.0 : 30.0);
        addAndMakeVisible(*s);
    }
    mid.setName("mid"); high.setName("high");
    trim.setSliderStyle(juce::Slider::LinearHorizontal);
    trim.setTextBoxStyle(juce::Slider::TextBoxRight, false, 55, 24);
    trim.setTextValueSuffix(" dB");
    trim.setColour(juce::Slider::textBoxTextColourId, ink);
    trim.setColour(juce::Slider::trackColourId, muted);
    for (auto* c : std::array<juce::Component*, 5> { &trim, &power, &clip, &link, &presets }) addAndMakeVisible(*c);
    power.setColour(juce::ToggleButton::textColourId, ink); clip.setColour(juce::ToggleButton::textColourId, ink);
    link.setClickingTogglesState(true);
    link.onClick = [this] { linked = link.getToggleState(); };
    midAttachment = std::make_unique<SliderAttachment>(p.parameters, "mid", mid);
    highAttachment = std::make_unique<SliderAttachment>(p.parameters, "high", high);
    trimAttachment = std::make_unique<SliderAttachment>(p.parameters, "trim", trim);
    powerAttachment = std::make_unique<ButtonAttachment>(p.parameters, "power", power);
    clipAttachment = std::make_unique<ButtonAttachment>(p.parameters, "clip", clip);
    mid.onValueChange = [this] { if (linked && !syncing) { syncing = true; high.setValue(mid.getValue()); syncing = false; } };
    high.onValueChange = [this] { if (linked && !syncing) { syncing = true; mid.setValue(high.getValue()); syncing = false; } };
    presets.addItem("Default", 1); presets.addItem("Vocal Presence", 2); presets.addItem("Silk Master", 3); presets.addItem("Drum Spark", 4);
    presets.setSelectedId(1, juce::dontSendNotification);
    presets.onChange = [this] {
        switch (presets.getSelectedId()) {
            case 2: applyPreset(42, 24, -4); break;
            case 3: applyPreset(14, 22, -2); break;
            case 4: applyPreset(30, 48, -5); break;
            default: applyPreset(20, 30, -4); break;
        }
    };
    setSize(760, 540);
    startTimerHz(30);
}
ResonanzEditor::~ResonanzEditor() { stopTimer(); setLookAndFeel(nullptr); }
void ResonanzEditor::applyPreset(float m, float h, float t) {
    syncing = true;
    mid.setValue(m); high.setValue(h); trim.setValue(t);
    syncing = false;
}
void ResonanzEditor::timerCallback() { peak = juce::jmax(processor.outputPeak.load(), peak * 0.91f); repaint(0, 40, getWidth(), 210); }
void ResonanzEditor::resized() {
    presets.setBounds(20, 9, 190, 28);
    mid.setBounds(106, 262, 220, 200); high.setBounds(434, 262, 220, 200);
    link.setBounds(351, 345, 58, 28);
    power.setBounds(28, 483, 100, 28); clip.setBounds(290, 483, 140, 28);
    trim.setBounds(510, 483, 215, 28);
}
void ResonanzEditor::paint(juce::Graphics& g) {
    g.fillAll(ice);
    g.setColour(ink); g.fillRect(0, 45, getWidth(), 207);
    g.setColour(muted); g.setFont(juce::Font(juce::FontOptions(12.0f)));
    g.drawText("RESONANZ / AUDIO", 500, 10, 240, 25, juce::Justification::centredRight);
    g.setColour(ice); g.setFont(juce::Font(juce::FontOptions(25.0f)));
    g.drawText("R E S O N A N Z   E X C I T E R", 0, 69, getWidth(), 35, juce::Justification::centred);
    const float db = juce::Decibels::gainToDecibels(peak, -60.0f);
    const float proportion = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
    for (int i = 0; i <= 60; ++i) {
        const float angle = -1.15f + static_cast<float>(i) / 60.0f * 2.3f;
        juce::Point<float> centre(380, 313);
        auto a = centre.getPointOnCircumference(151, angle);
        auto b = centre.getPointOnCircumference(i % 10 == 0 ? 162.0f : 157.0f, angle);
        g.setColour(static_cast<float>(i) / 60.0f <= proportion ? (i > 54 ? juce::Colour::fromRGB(240, 125, 171) : cyan) : muted.withAlpha(0.3f));
        g.drawLine({a, b}, 2);
    }
    g.setColour(muted); g.setFont(juce::Font(juce::FontOptions(13.0f)));
    g.drawText(juce::String(db, 1) + " dBFS", 310, 201, 140, 25, juce::Justification::centred);
    g.setFont(juce::Font(juce::FontOptions(10.0f)));
    g.drawText("PHYSICAL MODELING   /   4x OVERSAMPLING", 0, 230, getWidth(), 15, juce::Justification::centred);
    g.setColour(muted); g.drawHorizontalLine(468, 25, 735);
    g.drawText("0", 103, 432, 30, 18, juce::Justification::centred);
    g.drawText("100", 299, 432, 30, 18, juce::Justification::centred);
    g.drawText("0", 430, 432, 30, 18, juce::Justification::centred);
    g.drawText("100", 627, 432, 30, 18, juce::Justification::centred);
    g.setColour(processor.limiting.load() ? juce::Colour::fromRGB(227, 93, 144) : muted);
    g.drawText("SAFE OUT  -0.3 dBFS", 510, 460, 215, 18, juce::Justification::centredRight);
}
