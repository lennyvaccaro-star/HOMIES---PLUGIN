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

    void setupKnob (Knob&, const juce::String& paramId, const juce::String& text, bool big = false);

    HomiesProcessor& proc;
    HomiesLookAndFeel lnf;

    juce::Label sectionTitle[3];
    Knob sectionLevel[3], sectionFormant[3];
    juce::ComboBox sectionOct[3];
    juce::Label octLabel[3];
    juce::ComboBox sectionHarm[3];
    juce::Label harmLabel[3];
    std::unique_ptr<ComboAttachment> sectionHarmAtt[3];
    juce::ComboBox keyBox, scaleBox;
    juce::Label keyLabel;
    std::unique_ptr<ComboAttachment> keyAtt, scaleAtt;
    juce::Image crew;
    std::unique_ptr<ComboAttachment> sectionOctAtt[3];

    Knob voices, width, loose, detune, air, room, reverbAmt, lead, choirLvl, out;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HomiesEditor)
};
