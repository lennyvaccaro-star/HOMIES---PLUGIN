#include "PluginEditor.h"

namespace colours
{
    const juce::Colour paper    { 0xfff3f3f3 };
    const juce::Colour ink      { 0xff0a0a0a };
    const juce::Colour red      { 0xffc8102e };
    const juce::Colour orange   { 0xffff7a2e };
    const juce::Colour cream    { 0xfff3e7d7 };
    const juce::Colour dim      { 0xff8a8a8a };
}

static constexpr float kBaseW = 900.0f, kBaseH = 700.0f;

//==============================================================================
HomiesLookAndFeel::HomiesLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, colours::ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, colours::ink);
    setColour (juce::ComboBox::backgroundColourId, juce::Colours::white.withAlpha (0.85f));
    setColour (juce::ComboBox::textColourId, colours::ink);
    setColour (juce::ComboBox::outlineColourId, colours::ink);
    setColour (juce::ComboBox::arrowColourId, colours::red);
    setColour (juce::PopupMenu::backgroundColourId, colours::ink);
    setColour (juce::PopupMenu::textColourId, colours::cream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::red);
}

void HomiesLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float startAngle, float endAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float track = juce::jmax (2.5f, radius * 0.12f);

    juce::Path bg;
    bg.addCentredArc (centre.x, centre.y, radius - track, radius - track, 0.0f, startAngle, endAngle, true);
    g.setColour (colours::ink.withAlpha (0.15f));
    g.strokePath (bg, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (centre.x, centre.y, radius - track, radius - track, 0.0f, startAngle, angle, true);
    g.setGradientFill (juce::ColourGradient (colours::red, centre.x - radius, centre.y + radius,
                                             colours::orange, centre.x + radius, centre.y - radius, false));
    g.strokePath (val, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // bouton
    const float knobR = (radius - track * 2.2f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2a2a), centre.x, centre.y - knobR,
                                             colours::ink, centre.x, centre.y + knobR, false));
    g.fillEllipse (juce::Rectangle<float> (knobR * 2, knobR * 2).withCentre (centre));

    juce::Path pointer;
    pointer.addRoundedRectangle (-track * 0.4f, -knobR + 3.0f, track * 0.8f, knobR * 0.45f, track * 0.4f);
    g.setColour (colours::cream);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
}

void HomiesLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<int> (0, 0, w, h).toFloat().reduced (0.5f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    juce::Path arrow;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.fillPath (arrow);
}

//==============================================================================
HomiesEditor::HomiesEditor (HomiesProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    crew = juce::ImageCache::getFromMemory (BinaryData::homies_crew_png, BinaryData::homies_crew_pngSize);

    const juce::String names[3] = { "KIDS", "WOMEN", "MEN" };
    for (int s = 0; s < 3; ++s)
    {
        const juce::String id (HomiesProcessor::sectionIds[s]);

        sectionTitle[s].setText (names[s], juce::dontSendNotification);
        sectionTitle[s].setJustificationType (juce::Justification::centred);
        sectionTitle[s].setColour (juce::Label::textColourId, colours::red);
        addAndMakeVisible (sectionTitle[s]);

        setupKnob (sectionLevel[s], id + "_level", "Level", true);
        setupKnob (sectionFormant[s], id + "_formant", "Tone");

        sectionOct[s].addItemList ({ "-1 oct", "0", "+1 oct" }, 1);
        sectionOct[s].setJustificationType (juce::Justification::centred);
        addAndMakeVisible (sectionOct[s]);
        sectionOctAtt[s] = std::make_unique<ComboAttachment> (proc.apvts, id + "_oct", sectionOct[s]);

        octLabel[s].setText ("Octave", juce::dontSendNotification);
        octLabel[s].setJustificationType (juce::Justification::centred);
        addAndMakeVisible (octLabel[s]);

        sectionHarm[s].addItemList (HomiesProcessor::harmonyNames(), 1);
        sectionHarm[s].setJustificationType (juce::Justification::centred);
        addAndMakeVisible (sectionHarm[s]);
        sectionHarmAtt[s] = std::make_unique<ComboAttachment> (proc.apvts, id + "_harm", sectionHarm[s]);

        harmLabel[s].setText ("Harmony", juce::dontSendNotification);
        harmLabel[s].setJustificationType (juce::Justification::centred);
        addAndMakeVisible (harmLabel[s]);
    }

    keyBox.addItemList ({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    keyBox.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (keyBox);
    keyAtt = std::make_unique<ComboAttachment> (proc.apvts, "key", keyBox);
    scaleBox.addItemList ({ "Major", "Minor" }, 1);
    scaleBox.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (scaleBox);
    scaleAtt = std::make_unique<ComboAttachment> (proc.apvts, "scale", scaleBox);
    keyLabel.setText ("KEY", juce::dontSendNotification);
    keyLabel.setJustificationType (juce::Justification::centredRight);
    keyLabel.setColour (juce::Label::textColourId, colours::red);
    addAndMakeVisible (keyLabel);

    setupKnob (voices,    "voices", "Voices");
    setupKnob (width,     "width",  "Width");
    setupKnob (loose,     "loose",  "Loose");
    setupKnob (detune,    "detune", "Detune");
    setupKnob (air,       "air",    "Air");
    setupKnob (room,      "room",   "Room");
    setupKnob (reverbAmt, "reverb", "Reverb");
    setupKnob (lead,      "lead",   "Lead");
    setupKnob (choirLvl,  "choir",  "Choir");
    setupKnob (out,       "out",    "Output");

    setResizable (true, true);
    setResizeLimits ((int) (kBaseW * 0.8f), (int) (kBaseH * 0.8f), (int) (kBaseW * 1.8f), (int) (kBaseH * 1.8f));
    getConstrainer()->setFixedAspectRatio (kBaseW / kBaseH);
    setSize ((int) kBaseW, (int) kBaseH);
}

HomiesEditor::~HomiesEditor()
{
    setLookAndFeel (nullptr);
}

void HomiesEditor::setupKnob (Knob& k, const juce::String& paramId, const juce::String& text, bool big)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    k.slider.setColour (juce::Slider::textBoxTextColourId, colours::ink.withAlpha (0.6f));
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (k.slider);
    k.attachment = std::make_unique<SliderAttachment> (proc.apvts, paramId, k.slider);

    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.getProperties().set ("big", big);
    addAndMakeVisible (k.label);
}

void HomiesEditor::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float sc = b.getWidth() / kBaseW;

    g.fillAll (colours::paper);

    // illustration en fond, sur toute la largeur, en bas
    if (crew.isValid())
    {
        const float w = b.getWidth();
        const float h = w * (float) crew.getHeight() / (float) crew.getWidth();
        g.setOpacity (1.0f);
        g.drawImage (crew, juce::Rectangle<float> (0.0f, b.getHeight() - h, w, h),
                     juce::RectanglePlacement::stretchToFit);
    }

    // grain photocopie
    juce::Random rng (2003);
    for (int i = 0; i < 3500; ++i)
    {
        g.setColour (colours::ink.withAlpha (rng.nextFloat() * 0.06f));
        g.fillRect (rng.nextFloat() * b.getWidth(), rng.nextFloat() * b.getHeight(), 1.0f, 1.0f);
    }

    // titre
    g.setColour (colours::ink);
    g.setFont (juce::FontOptions (54.0f * sc, juce::Font::bold));
    g.drawText ("HOMIES", juce::Rectangle<float> (28 * sc, 14 * sc, 400 * sc, 58 * sc), juce::Justification::centredLeft);
    g.setColour (colours::red);
    g.setFont (juce::FontOptions (14.0f * sc, juce::Font::bold));
    g.drawText (juce::String::fromUTF8 ("GANG VOCALS  \xc2\xb7  BY LE2NY"), juce::Rectangle<float> (31 * sc, 68 * sc, 400 * sc, 18 * sc),
                juce::Justification::centredLeft);

    // panneaux (papier translucide, l'illustration passe dessous)
    const float top = 100.0f, panelH = 270.0f;
    auto panel = [&] (juce::Rectangle<float> r)
    {
        g.setColour (juce::Colours::white.withAlpha (0.72f));
        g.fillRoundedRectangle (r, 10 * sc);
        g.setColour (colours::ink);
        g.drawRoundedRectangle (r, 10 * sc, 1.5f * sc);
    };
    for (int s = 0; s < 3; ++s)
        panel (juce::Rectangle<float> ((24.0f + (float) s * 172.0f) * sc, top * sc, 160 * sc, panelH * sc));
    panel (juce::Rectangle<float> (540 * sc, top * sc, 336 * sc, panelH * sc));

    g.setColour (colours::red);
    g.setFont (juce::FontOptions (12.0f * sc, juce::Font::bold));
    g.drawText ("THE CHOIR", juce::Rectangle<float> (540 * sc, (top + 6) * sc, 336 * sc, 16 * sc), juce::Justification::centred);
    g.drawText ("THE SPACE", juce::Rectangle<float> (540 * sc, (top + 146) * sc, 336 * sc, 16 * sc), juce::Justification::centred);
}

void HomiesEditor::resized()
{
    const float sc = (float) getWidth() / kBaseW;
    auto R = [sc] (float x, float y, float w, float h)
    {
        return juce::Rectangle<float> (x * sc, y * sc, w * sc, h * sc).toNearestInt();
    };

    auto styleLabel = [sc] (juce::Label& l, float size, bool bold)
    {
        l.setFont (juce::FontOptions (size * sc, bold ? juce::Font::bold : juce::Font::plain));
    };

    const float top = 100.0f;
    for (int s = 0; s < 3; ++s)
    {
        const float x = 24.0f + (float) s * 172.0f;
        sectionTitle[s].setBounds (R (x, top + 8, 160, 22));
        styleLabel (sectionTitle[s], 17.0f, true);

        sectionLevel[s].slider.setBounds (R (x + 30, top + 32, 100, 108));
        sectionLevel[s].label.setBounds (R (x, top + 138, 160, 16));
        styleLabel (sectionLevel[s].label, 13.0f, true);

        sectionFormant[s].slider.setBounds (R (x + 8, top + 170, 64, 70));
        sectionFormant[s].label.setBounds (R (x + 8, top + 240, 64, 16));
        styleLabel (sectionFormant[s].label, 12.0f, false);

        octLabel[s].setBounds (R (x + 80, top + 160, 72, 16));
        styleLabel (octLabel[s], 12.0f, false);
        sectionOct[s].setBounds (R (x + 80, top + 177, 72, 24));

        harmLabel[s].setBounds (R (x + 76, top + 210, 80, 16));
        styleLabel (harmLabel[s], 12.0f, false);
        sectionHarm[s].setBounds (R (x + 76, top + 227, 80, 24));
    }

    keyLabel.setBounds (R (620, 40, 60, 28));
    styleLabel (keyLabel, 14.0f, true);
    keyBox.setBounds (R (688, 40, 76, 30));
    scaleBox.setBounds (R (772, 40, 104, 30));

    auto place = [&] (Knob& k, float x, float y)
    {
        k.slider.setBounds (R (x, y, 58, 74));
        k.label.setBounds (R (x - 8, y + 74, 74, 16));
        styleLabel (k.label, 12.0f, false);
    };

    const float gx = 552.0f, step = 64.0f;
    const float row1 = top + 34, row2 = top + 174;
    place (voices,    gx + 0 * step, row1);
    place (width,     gx + 1 * step, row1);
    place (loose,     gx + 2 * step, row1);
    place (detune,    gx + 3 * step, row1);
    place (air,       gx + 4 * step, row1);
    place (room,      gx + 0 * step, row2);
    place (reverbAmt, gx + 1 * step, row2);
    place (lead,      gx + 2 * step, row2);
    place (choirLvl,  gx + 3 * step, row2);
    place (out,       gx + 4 * step, row2);
}
