#include "PluginProcessor.h"
#include "PluginEditor.h"

const float HomiesProcessor::delayBeats[6] = { 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };

HomiesProcessor::HomiesProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "HOMIES", createLayout())
{
    loadPreset (0);
}

juce::AudioProcessorValueTreeState::ParameterLayout HomiesProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto fmt = [] (std::function<String (float)> f)
    {
        return AudioParameterFloatAttributes().withStringFromValueFunction ([f] (float v, int) { return f (v); });
    };
    const auto pct = fmt ([] (float v) { return String (roundToInt (v * 100.0f)) + " %"; });
    const auto st  = fmt ([] (float v) { return (v > 0.0f ? "+" : "") + String (v, 1) + " st"; });
    const auto db  = fmt ([] (float v) { return (v > 0.0f ? "+" : "") + String (v, 1) + " dB"; });
    const auto hz  = fmt ([] (float v) { return v >= 1000.0f ? String (v / 1000.0f, 1) + " k" : String (roundToInt (v)) + " Hz"; });
    const auto ms  = fmt ([] (float v) { return v < 1.0f ? String ("Robot") : String (roundToInt (v)) + " ms"; });

    auto add = [&] (const char* id, const char* name, NormalisableRange<float> r, float def, AudioParameterFloatAttributes a)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def, a));
    };
    auto skewed = [] (float lo, float hi, float centre)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    };

    // PITCH
    add ("tune", "Tune", { 0.0f, 1.0f }, 0.0f, pct);
    add ("speed", "Tune speed", skewed (0.0f, 400.0f, 60.0f), 40.0f, ms);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key",
                StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale", StringArray { "Major", "Minor" }, 0));
    add ("shift", "Pitch shift", { -12.0f, 12.0f, 0.1f }, 0.0f, st);
    add ("formant", "Formant", { -6.0f, 6.0f, 0.1f }, 0.0f, st);
    add ("shiftmix", "Shift mix", { 0.0f, 1.0f }, 1.0f, pct);
    // EQ
    add ("lowcut", "Low cut", skewed (20.0f, 600.0f, 120.0f), 80.0f, hz);
    add ("mud", "Mud", { -12.0f, 6.0f, 0.1f }, 0.0f, db);
    add ("presence", "Presence", { -6.0f, 9.0f, 0.1f }, 0.0f, db);
    add ("air", "Air", { -6.0f, 9.0f, 0.1f }, 0.0f, db);
    add ("highcut", "High cut", skewed (1500.0f, 20000.0f, 7000.0f), 20000.0f, hz);
    // DYNAMICS / COLOR
    add ("deess", "De-ess", { 0.0f, 1.0f }, 0.3f, pct);
    add ("fet", "FET comp", { 0.0f, 1.0f }, 0.2f, pct);
    add ("opto", "Opto comp", { 0.0f, 1.0f }, 0.3f, pct);
    add ("drive", "Drive", { 0.0f, 1.0f }, 0.0f, pct);
    add ("lofi", "Lo-fi", { 0.0f, 1.0f }, 0.0f, pct);
    // SPACE
    add ("doubler", "Double", { 0.0f, 1.0f }, 0.0f, pct);
    add ("width", "Width", { 0.0f, 1.0f }, 0.5f, pct);
    add ("slap", "Slap", { 0.0f, 1.0f }, 0.0f, pct);
    add ("delay", "Delay", { 0.0f, 1.0f }, 0.0f, pct);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "dtime", 1 }, "Delay time",
                StringArray { "1/16", "1/8", "1/8 dot", "1/4", "1/4 dot", "1/2" }, 3));
    add ("feedback", "Feedback", { 0.0f, 0.9f }, 0.3f, pct);
    add ("duck", "Duck", { 0.0f, 1.0f }, 0.0f, pct);
    add ("reverb", "Reverb", { 0.0f, 1.0f }, 0.15f, pct);
    add ("size", "Size", { 0.0f, 1.0f }, 0.5f, pct);
    add ("out", "Output", { -24.0f, 12.0f, 0.1f }, 0.0f, db);
    return layout;
}

juce::String HomiesProcessor::presetName (int index)
{
    const auto& ps = homies::presets();
    if (index < 0 || index >= (int) ps.size()) return {};
    return juce::String (ps[(size_t) index].artist) + " - " + juce::String::fromUTF8 (ps[(size_t) index].slot);
}

void HomiesProcessor::loadPreset (int index)
{
    const auto& ps = homies::presets();
    if (index < 0 || index >= (int) ps.size()) return;
    currentPreset = index;

    auto set = [this] (const char* id, float v)
    {
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    for (const auto& kv : homies::neutralValues()) set (kv.first, kv.second);
    for (const auto& kv : ps[(size_t) index].values) set (kv.first, kv.second);

    apvts.state.setProperty ("preset", index, nullptr);
    if (onPresetChanged) onPresetChanged();
}

bool HomiesProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo())
        return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void HomiesProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    chain.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (chain.getLatency());

    monoBuf.setSize (1, samplesPerBlock);
    outBuf.setSize (2, samplesPerBlock);
    sendBuf.setSize (2, samplesPerBlock);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    reverb.prepare (spec);
    reverb.reset();

    outGain.reset (sampleRate, 0.05);
    reverbMix.reset (sampleRate, 0.05);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p ("out")));
    reverbMix.setCurrentAndTargetValue (p ("reverb"));
}

// sécurité : transparent sous -1 dBFS, arrondit doucement au-dessus
static inline float softClip (float x)
{
    const float t = 0.89f, a = std::abs (x);
    if (a <= t) return x;
    const float y = t + (1.0f - t) * std::tanh ((a - t) / (1.0f - t));
    return x < 0.0f ? -y : y;
}

void HomiesProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();

    if (monoBuf.getNumSamples() < n)
    {
        monoBuf.setSize (1, n, false, false, true);
        outBuf.setSize (2, n, false, false, true);
        sendBuf.setSize (2, n, false, false, true);
    }

    homies::ChainParams cp;
    cp.tuneAmount = p ("tune");     cp.tuneSpeedMs = p ("speed");
    cp.key = (int) p ("key");       cp.minor = p ("scale") > 0.5f;
    cp.shiftSemis = p ("shift");    cp.formantSemis = p ("formant"); cp.shiftMix = p ("shiftmix");
    cp.lowCutHz = p ("lowcut");     cp.mudDb = p ("mud");            cp.presenceDb = p ("presence");
    cp.airDb = p ("air");           cp.highCutHz = p ("highcut");
    cp.deess = p ("deess");         cp.fet = p ("fet");              cp.opto = p ("opto");
    cp.drive = p ("drive");         cp.lofi = p ("lofi");
    cp.doubler = p ("doubler");     cp.width = p ("width");          cp.slap = p ("slap");
    cp.delayMix = p ("delay");      cp.delayFeedback = p ("feedback"); cp.duck = p ("duck");
    cp.delayBeats = delayBeats[juce::jlimit (0, 5, (int) p ("dtime"))];
    cp.bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                cp.bpm = *bpm;
    chain.setParams (cp);

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.3f + 0.68f * p ("size");
    rp.damping = 0.5f;
    rp.width = 1.0f;
    rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;
    reverb.setParameters (rp);
    outGain.setTargetValue (juce::Decibels::decibelsToGain (p ("out")));
    reverbMix.setTargetValue (p ("reverb"));

    auto* mono = monoBuf.getWritePointer (0);
    if (numIn <= 0) juce::FloatVectorOperations::clear (mono, n);
    else
    {
        juce::FloatVectorOperations::copy (mono, buffer.getReadPointer (0), n);
        if (numIn > 1)
        {
            juce::FloatVectorOperations::add (mono, buffer.getReadPointer (1), n);
            juce::FloatVectorOperations::multiply (mono, 0.5f, n);
        }
    }

    chain.process (mono, outBuf.getWritePointer (0), outBuf.getWritePointer (1),
                   sendBuf.getWritePointer (0), sendBuf.getWritePointer (1), n);

    {
        juce::dsp::AudioBlock<float> block (sendBuf.getArrayOfWritePointers(), 2, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        reverb.process (ctx);
    }

    auto* oL = buffer.getWritePointer (0);
    auto* oR = buffer.getWritePointer (1);
    const auto* cL = outBuf.getReadPointer (0);
    const auto* cR = outBuf.getReadPointer (1);
    const auto* rL = sendBuf.getReadPointer (0);
    const auto* rR = sendBuf.getReadPointer (1);
    for (int i = 0; i < n; ++i)
    {
        const float rm = reverbMix.getNextValue() * 0.7f;
        const float g = outGain.getNextValue();
        oL[i] = softClip ((cL[i] + rL[i] * rm) * g);
        oR[i] = softClip ((cR[i] + rR[i] * rm) * g);
    }
}

juce::AudioProcessorEditor* HomiesProcessor::createEditor()
{
    return new HomiesEditor (*this);
}

void HomiesProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    apvts.state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void HomiesProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPreset = (int) apvts.state.getProperty ("preset", 0);
            if (onPresetChanged) onPresetChanged();
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HomiesProcessor();
}
