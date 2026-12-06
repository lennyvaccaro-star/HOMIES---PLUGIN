#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "BinaryData.h"

class HomiesLookAndFeel : public juce::LookAndFeel_V4
{
public:
    HomiesLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
};

class HomiesEditor : public juce::AudioProcessorEditor
{
public:
    explicit HomiesEditor (HomiesProcessor&);
    ~HomiesEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<SliderAttachment> attachment;
    };

    struct Panel
    {
        const char* title;
        float x, y, w, h;
    };

    Knob& addKnob (const char* paramId, const char* text);
    void refreshPreset();
    void stepPreset (int delta);

    HomiesProcessor& proc;
    HomiesLookAndFeel lnf;
    juce::Image crew;

    std::vector<std::unique_ptr<Knob>> knobs;
    juce::ComboBox presetBox, keyBox, scaleBox, timeBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };
    juce::Label keyLabel, timeLabel;
    std::unique_ptr<ComboAttachment> keyAtt, scaleAtt, timeAtt;

    std::vector<Panel> panels;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HomiesEditor)
};
