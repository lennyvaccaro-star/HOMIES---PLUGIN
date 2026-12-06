#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "VocalChain.h"
#include "Presets.h"

class HomiesProcessor : public juce::AudioProcessor
{
public:
    HomiesProcessor();
    ~HomiesProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "HOMIES"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return (int) homies::presets().size(); }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override { loadPreset (index); }
    const juce::String getProgramName (int index) override { return presetName (index); }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::String presetName (int index);
    void loadPreset (int index);
    int getCurrentPresetIndex() const { return currentPreset; }

    juce::AudioProcessorValueTreeState apvts;
    std::function<void()> onPresetChanged;

    static const float delayBeats[6];

private:
    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    homies::VocalChain chain;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> monoBuf, outBuf, sendBuf;
    juce::SmoothedValue<float> outGain, reverbMix;
    int currentPreset = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HomiesProcessor)
};
