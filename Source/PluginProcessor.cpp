#include "PluginProcessor.h"
#include "PluginEditor.h"

const char* const HomiesProcessor::sectionIds[3] = { "kids", "women", "men" };
const int HomiesProcessor::harmonySteps[7] = { 0, 2, 4, 5, -2, -3, -5 };

juce::StringArray HomiesProcessor::harmonyNames()
{
    return { "Unison", "3rd up", "5th up", "6th up", "3rd down", "4th down", "6th down" };
}

HomiesProcessor::HomiesProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "HOMIES", createLayout())
{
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
    const auto semis = fmt ([] (float v) { return (v > 0.0f ? "+" : "") + String (v, 1) + " st"; });
    const auto cents = fmt ([] (float v) { return String (roundToInt (v)) + " ct"; });
    const auto db = fmt ([] (float v) { return (v > 0.0f ? "+" : "") + String (v, 1) + " dB"; });

    const char* names[3] = { "Kids", "Women", "Men" };
    const float defaultLevels[3] = { 0.0f, 0.8f, 0.8f };
    const int defaultHarm[3] = { 2, 1, 0 };   // Kids : 5th up, Women : 3rd up, Men : unison

    for (int s = 0; s < 3; ++s)
    {
        const String id (sectionIds[s]);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "_level", 1 }, String (names[s]) + " - Level",
                                                           NormalisableRange<float> (0.0f, 1.0f), defaultLevels[s], pct));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id + "_oct", 1 }, String (names[s]) + " - Octave",
                                                            StringArray { "-1 oct", "0", "+1 oct" }, 1));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id + "_formant", 1 }, String (names[s]) + " - Tone",
                                                           NormalisableRange<float> (-4.0f, 4.0f, 0.01f), 0.0f, semis));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id + "_harm", 1 }, String (names[s]) + " - Harmony",
                                                            harmonyNames(), defaultHarm[s]));
    }

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key",
                                                        StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale",
                                                        StringArray { "Major", "Minor" }, 0));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "voices", 1 }, "Voices per section", 1, 12, 8));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "width", 1 }, "Width",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.8f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "loose", 1 }, "Loose",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.4f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "detune", 1 }, "Detune",
                                                       NormalisableRange<float> (0.0f, 40.0f, 0.1f), 12.0f, cents));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "air", 1 }, "Air",
                                                       NormalisableRange<float> (0.0f, 12.0f, 0.1f), 3.0f, db));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "room", 1 }, "Room",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.75f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "reverb", 1 }, "Reverb",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.4f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "lead", 1 }, "Lead",
                                                       NormalisableRange<float> (0.0f, 1.5f), 1.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "choir", 1 }, "Choir",
                                                       NormalisableRange<float> (0.0f, 2.0f), 1.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Output",
                                                       NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, db));
    return layout;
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
    engine.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (engine.getLatency());

    monoBuf.setSize (1, samplesPerBlock);
    choirBuf.setSize (2, samplesPerBlock);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    reverb.prepare (spec);
    reverb.reset();
    dryDelay.prepare (spec);
    dryDelay.reset();
    dryDelay.setDelay ((float) engine.getLatency());

    for (auto* s : { &leadGain, &choirGain, &outGain })
        s->reset (sampleRate, 0.05);
    leadGain.setCurrentAndTargetValue (apvts.getRawParameterValue ("lead")->load());
    choirGain.setCurrentAndTargetValue (apvts.getRawParameterValue ("choir")->load());
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("out")->load()));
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
        choirBuf.setSize (2, n, false, false, true);
    }

    // ---- paramètres
    choir::SectionParams sp[3];
    for (int s = 0; s < 3; ++s)
    {
        const juce::String id (sectionIds[s]);
        sp[s].level = apvts.getRawParameterValue (id + "_level")->load();
        sp[s].octave = (int) apvts.getRawParameterValue (id + "_oct")->load() - 1;
        sp[s].formantOffset = apvts.getRawParameterValue (id + "_formant")->load();
        sp[s].harmonySteps = harmonySteps[(int) apvts.getRawParameterValue (id + "_harm")->load()];
    }
    choir::GlobalParams gp;
    gp.voicesPerSection = (int) apvts.getRawParameterValue ("voices")->load();
    gp.width = apvts.getRawParameterValue ("width")->load();
    gp.loose = apvts.getRawParameterValue ("loose")->load();
    gp.detuneCents = apvts.getRawParameterValue ("detune")->load();
    gp.airDb = apvts.getRawParameterValue ("air")->load();
    gp.key = (int) apvts.getRawParameterValue ("key")->load();
    gp.minor = apvts.getRawParameterValue ("scale")->load() > 0.5f;
    engine.setParams (sp, gp);

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.5f + 0.48f * apvts.getRawParameterValue ("room")->load();
    rp.damping = 0.45f;
    rp.width = 1.0f;
    rp.wetLevel = 0.6f * apvts.getRawParameterValue ("reverb")->load();
    rp.dryLevel = 1.0f;
    reverb.setParameters (rp);

    leadGain.setTargetValue (apvts.getRawParameterValue ("lead")->load());
    choirGain.setTargetValue (apvts.getRawParameterValue ("choir")->load());
    outGain.setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("out")->load()));

    // ---- entrée mono
    auto* mono = monoBuf.getWritePointer (0);
    if (numIn <= 0)
        juce::FloatVectorOperations::clear (mono, n);
    else
    {
        juce::FloatVectorOperations::copy (mono, buffer.getReadPointer (0), n);
        if (numIn > 1)
        {
            juce::FloatVectorOperations::add (mono, buffer.getReadPointer (1), n);
            juce::FloatVectorOperations::multiply (mono, 0.5f, n);
        }
    }

    // ---- chœur
    auto* cl = choirBuf.getWritePointer (0);
    auto* cr = choirBuf.getWritePointer (1);
    engine.process (mono, cl, cr, n);

    {
        juce::dsp::AudioBlock<float> block (choirBuf.getArrayOfWritePointers(), 2, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        reverb.process (ctx);
    }

    // ---- mélange : lead (retardé de la latence) + chœur
    const bool stereoIn = numIn > 1;
    auto* outL = buffer.getWritePointer (0);
    auto* outR = buffer.getWritePointer (1);
    for (int i = 0; i < n; ++i)
    {
        const float inL = numIn > 0 ? outL[i] : 0.0f;
        const float inR = stereoIn ? outR[i] : inL;
        dryDelay.pushSample (0, inL);
        dryDelay.pushSample (1, inR);
        const float dL = dryDelay.popSample (0);
        const float dR = dryDelay.popSample (1);

        const float lg = leadGain.getNextValue();
        const float cg = choirGain.getNextValue();
        const float og = outGain.getNextValue();
        outL[i] = softClip ((dL * lg + cl[i] * cg) * og);
        outR[i] = softClip ((dR * lg + cr[i] * cg) * og);
    }
}

juce::AudioProcessorEditor* HomiesProcessor::createEditor()
{
    return new HomiesEditor (*this);
}

void HomiesProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void HomiesProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HomiesProcessor();
}
