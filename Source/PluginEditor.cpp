#include "PluginEditor.h"

CrimsonGlitchEditor::CrimsonGlitchEditor(CrimsonGlitchProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&look);

    addChoice(rate, "rate", "RATE (HOW OFTEN)");
    addChoice(slice, "slice", "SLICE SIZE");

    addKnob(chance, "chance", "CHANCE");
    addKnob(repeats, "repeats", "REPEATS");
    addKnob(cutouts, "cutouts", "CUT-OUTS");
    addKnob(reverse, "reverse", "REVERSE");
    addKnob(variation, "variation", "VARIATION");
    addKnob(crush, "crush", "CRUSH");
    addKnob(mix, "mix", "MIX");

    setSize(760, 340);
}

CrimsonGlitchEditor::~CrimsonGlitchEditor()
{
    setLookAndFeel(nullptr);
}

void CrimsonGlitchEditor::addKnob(Knob& k, const juce::String& id, const juce::String& name)
{
    k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
    k.slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f,
                                 juce::MathConstants<float>::pi * 2.8f, true);
    k.label.setText(name, juce::dontSendNotification);
    k.label.setJustificationType(juce::Justification::centred);
    k.label.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    addAndMakeVisible(k.slider);
    addAndMakeVisible(k.label);
    k.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.apvts, id, k.slider);
}

void CrimsonGlitchEditor::addChoice(Choice& c, const juce::String& id, const juce::String& name)
{
    if (auto* param = dynamic_cast<juce::AudioParameterChoice*>(processor.apvts.getParameter(id)))
        c.box.addItemList(param->choices, 1);

    c.label.setText(name, juce::dontSendNotification);
    c.label.setJustificationType(juce::Justification::centredLeft);
    c.label.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    addAndMakeVisible(c.box);
    addAndMakeVisible(c.label);
    c.attach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.apvts, id, c.box);
}

void CrimsonGlitchEditor::paint(juce::Graphics& g)
{
    juce::ColourGradient bg(juce::Colour(0xff2a0509), 0.0f, 0.0f,
                            juce::Colour(0xff060102), 0.0f, (float) getHeight(), false);
    g.setGradientFill(bg);
    g.fillAll();

    g.setColour(juce::Colour(0xffb3121f));
    g.fillRect(0, 0, getWidth(), 10);
    juce::Random rng(11);
    for (int x = 8; x < getWidth(); x += 22 + rng.nextInt(26))
    {
        const float dripLen = 10.0f + (float) rng.nextInt(26);
        g.fillRoundedRectangle((float) x, 4.0f, 7.0f, dripLen, 3.5f);
    }

    g.setColour(juce::Colour(0xffe01e2d));
    g.setFont(juce::FontOptions(32.0f, juce::Font::bold));
    g.drawText("CRIMSONGLITCH", 24, 36, 400, 40, juce::Justification::centredLeft);

    g.setColour(juce::Colours::white.withAlpha(0.45f));
    g.setFont(juce::FontOptions(12.0f));
    g.drawText("stutter / skip / cut-out", 26, 70, 300, 18, juce::Justification::centredLeft);
}

void CrimsonGlitchEditor::resized()
{
    auto area = getLocalBounds().reduced(24);
    area.removeFromTop(66);

    auto top = area.removeFromTop(48);
    const int colW = 170;
    auto place = [&](Choice& c)
    {
        auto cell = top.removeFromLeft(colW);
        c.label.setBounds(cell.removeFromTop(16));
        c.box.setBounds(cell.removeFromTop(26).withTrimmedRight(10));
    };
    place(rate);
    place(slice);

    area.removeFromTop(14);

    Knob* knobs[] = { &chance, &repeats, &cutouts, &reverse, &variation, &crush, &mix };
    const int w = area.getWidth() / 7;
    for (auto* k : knobs)
    {
        auto cell = area.removeFromLeft(w);
        k->label.setBounds(cell.removeFromTop(16));
        k->slider.setBounds(cell);
    }
}
