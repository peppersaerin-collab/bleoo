#pragma once
#include "PluginProcessor.h"

// Dark red knob style
class CrimsonLook : public juce::LookAndFeel_V4
{
public:
    CrimsonLook()
    {
        const auto red = juce::Colour(0xffe01e2d);
        const auto panel = juce::Colour(0xff1b0609);

        setColour(juce::Slider::rotarySliderFillColourId, red);
        setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff3a0d13));
        setColour(juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha(0.85f));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.8f));
        setColour(juce::ComboBox::backgroundColourId, panel);
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff7a1019));
        setColour(juce::ComboBox::textColourId, juce::Colours::white);
        setColour(juce::ComboBox::arrowColourId, red);
        setColour(juce::PopupMenu::backgroundColourId, panel);
        setColour(juce::PopupMenu::textColourId, juce::Colours::white);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff7a1019));
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                          float startAngle, float endAngle, juce::Slider& s) override
    {
        auto bounds = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(6.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
        const auto centre = bounds.getCentre();
        const float angle = startAngle + pos * (endAngle - startAngle);

        g.setColour(juce::Colour(0xff120406));
        g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        juce::Path track;
        track.addCentredArc(centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f, startAngle, endAngle, true);
        g.setColour(s.findColour(juce::Slider::rotarySliderOutlineColourId));
        g.strokePath(track, juce::PathStrokeType(4.0f));

        juce::Path value;
        value.addCentredArc(centre.x, centre.y, radius - 3.0f, radius - 3.0f, 0.0f, startAngle, angle, true);
        g.setColour(s.findColour(juce::Slider::rotarySliderFillColourId));
        g.strokePath(value, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path pointer;
        pointer.addRectangle(-1.5f, -radius + 9.0f, 3.0f, radius * 0.35f);
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    }
};

class CrimsonGlitchEditor : public juce::AudioProcessorEditor
{
public:
    explicit CrimsonGlitchEditor(CrimsonGlitchProcessor&);
    ~CrimsonGlitchEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };
    struct Choice
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attach;
    };

    void addKnob(Knob& k, const juce::String& id, const juce::String& name);
    void addChoice(Choice& c, const juce::String& id, const juce::String& name);

    CrimsonGlitchProcessor& processor;
    CrimsonLook look;

    Knob chance, repeats, cutouts, reverse, variation, crush, mix;
    Choice rate, slice;
};
