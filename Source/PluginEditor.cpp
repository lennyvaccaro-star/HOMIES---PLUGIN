#include "PluginEditor.h"

namespace colours
{
    const juce::Colour black    { 0xff0a0a0f };
    const juce::Colour night    { 0xff0f1a38 };
    const juce::Colour red      { 0xffc8102e };
    const juce::Colour orange   { 0xffff8a3d };
    const juce::Colour cream    { 0xfff3e7d7 };
    const juce::Colour dim      { 0xff8a8fa3 };
}

static juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

//==============================================================================
HomiesLookAndFeel::HomiesLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, colours::cream);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, colours::cream);
    setColour (juce::ComboBox::backgroundColourId, colours::black.withAlpha (0.6f));
    setColour (juce::ComboBox::textColourId, colours::cream);
    setColour (juce::ComboBox::outlineColourId, colours::red.withAlpha (0.6f));
    setColour (juce::ComboBox::arrowColourId, colours::orange);
    setColour (juce::PopupMenu::backgroundColourId, colours::black);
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

    // halo chaud
    g.setColour (colours::orange.withAlpha (0.06f + 0.10f * pos));
    g.fillEllipse (juce::Rectangle<float> (radius * 2.3f, radius * 2.3f).withCentre (centre));

    juce::Path bg;
    bg.addCentredArc (centre.x, centre.y, radius - track, radius - track, 0.0f, startAngle, endAngle, true);
    g.setColour (colours::dim.withAlpha (0.25f));
    g.strokePath (bg, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (centre.x, centre.y, radius - track, radius - track, 0.0f, startAngle, angle, true);
    g.setGradientFill (juce::ColourGradient (colours::red, centre.x - radius, centre.y + radius,
                                             colours::orange, centre.x + radius, centre.y - radius, false));
    g.strokePath (val, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // bouton
    const float knobR = (radius - track * 2.2f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff23263a), centre.x, centre.y - knobR,
                                             colours::black, centre.x, centre.y + knobR, false));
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

    const juce::String names[3] = { "ENFANTS", "FEMMES", "HOMMES" };
    for (int s = 0; s < 3; ++s)
    {
        const juce::String id (HomiesProcessor::sectionIds[s]);

        sectionTitle[s].setText (names[s], juce::dontSendNotification);
        sectionTitle[s].setJustificationType (juce::Justification::centred);
        sectionTitle[s].setFont (juce::FontOptions (17.0f, juce::Font::bold));
        sectionTitle[s].setColour (juce::Label::textColourId, colours::orange);
        addAndMakeVisible (sectionTitle[s]);

        setupKnob (sectionLevel[s], id + "_level", "Niveau", true);
        setupKnob (sectionFormant[s], id + "_formant", "Timbre");

        sectionOct[s].addItemList ({ "-1 oct", "0", "+1 oct" }, 1);
        sectionOct[s].setJustificationType (juce::Justification::centred);
        addAndMakeVisible (sectionOct[s]);
        sectionOctAtt[s] = std::make_unique<ComboAttachment> (proc.apvts, id + "_oct", sectionOct[s]);
    }

    setupKnob (voices,    "voices", "Voix");
    setupKnob (width,     "width",  "Largeur");
    setupKnob (loose,     "loose",  u8 ("L\xc3\xa2" "cher"));
    setupKnob (detune,    "detune", u8 ("D\xc3\xa9" "saccord"));
    setupKnob (air,       "air",    "Air");
    setupKnob (room,      "room",   "Salle");
    setupKnob (reverbAmt, "reverb", u8 ("R\xc3\xa9" "verbe"));
    setupKnob (lead,      "lead",   "Lead");
    setupKnob (choirLvl,  "choir",  u8 ("Ch\xc5\x93" "ur"));
    setupKnob (out,       "out",    "Sortie");

    setResizable (true, true);
    setResizeLimits (760, 440, 1520, 880);
    getConstrainer()->setFixedAspectRatio (860.0 / 500.0);
    setSize (860, 500);
}

HomiesEditor::~HomiesEditor()
{
    setLookAndFeel (nullptr);
}

void HomiesEditor::setupKnob (Knob& k, const juce::String& paramId, const juce::String& text, bool big)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    k.slider.setColour (juce::Slider::textBoxTextColourId, colours::cream.withAlpha (0.75f));
    addAndMakeVisible (k.slider);
    k.attachment = std::make_unique<SliderAttachment> (proc.apvts, paramId, k.slider);

    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::FontOptions (big ? 14.0f : 13.0f));
    k.label.setColour (juce::Label::textColourId, colours::cream.withAlpha (0.9f));
    addAndMakeVisible (k.label);
}

void HomiesEditor::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (colours::black, 0.0f, 0.0f, colours::night, b.getWidth(), b.getHeight(), false));
    g.fillAll();

    // lueur rouge en bas à gauche, orange en haut à droite
    g.setGradientFill (juce::ColourGradient (colours::red.withAlpha (0.22f), 0.0f, b.getHeight(),
                                             colours::red.withAlpha (0.0f), b.getWidth() * 0.45f, b.getHeight() * 0.4f, true));
    g.fillAll();
    g.setGradientFill (juce::ColourGradient (colours::orange.withAlpha (0.10f), b.getWidth(), 0.0f,
                                             colours::orange.withAlpha (0.0f), b.getWidth() * 0.6f, b.getHeight() * 0.5f, true));
    g.fillAll();

    // grain façon pellicule (déterministe)
    juce::Random rng (2003);
    for (int i = 0; i < 2600; ++i)
    {
        g.setColour (juce::Colours::white.withAlpha (rng.nextFloat() * 0.035f));
        g.fillRect (rng.nextFloat() * b.getWidth(), rng.nextFloat() * b.getHeight(), 1.0f, 1.0f);
    }

    const float sc = b.getWidth() / 860.0f;

    // titre
    g.setColour (colours::cream);
    g.setFont (juce::FontOptions (40.0f * sc, juce::Font::bold));
    g.drawText ("HOMIES", juce::Rectangle<float> (28 * sc, 14 * sc, 300 * sc, 46 * sc), juce::Justification::centredLeft);
    g.setColour (colours::orange);
    g.setFont (juce::FontOptions (13.0f * sc));
    g.drawText (u8 ("gang vocal  \xc2\xb7  by LE2NY"), juce::Rectangle<float> (30 * sc, 56 * sc, 300 * sc, 18 * sc),
                juce::Justification::centredLeft);

    // cadres des sections
    const float secW = 150 * sc, top = 92 * sc, secH = 386 * sc;
    for (int s = 0; s < 3; ++s)
    {
        auto r = juce::Rectangle<float> ((24 + s * 160) * sc, top, secW, secH);
        g.setColour (colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r, 12 * sc);
        g.setColour (colours::red.withAlpha (0.35f));
        g.drawRoundedRectangle (r, 12 * sc, 1.0f);
    }

    // cadre global
    auto gr = juce::Rectangle<float> (510 * sc, top, 326 * sc, secH);
    g.setColour (colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (gr, 12 * sc);
    g.setColour (colours::orange.withAlpha (0.25f));
    g.drawRoundedRectangle (gr, 12 * sc, 1.0f);

    g.setColour (colours::dim);
    g.setFont (juce::FontOptions (11.0f * sc, juce::Font::bold));
    g.drawText (u8 ("LE CH\xc5\x92" "UR"), juce::Rectangle<float> (510 * sc, top + 8 * sc, 326 * sc, 16 * sc), juce::Justification::centred);
    g.drawText ("L'ESPACE", juce::Rectangle<float> (510 * sc, top + 196 * sc, 326 * sc, 16 * sc), juce::Justification::centred);
}

void HomiesEditor::resized()
{
    const float sc = (float) getWidth() / 860.0f;
    auto R = [sc] (float x, float y, float w, float h)
    {
        return juce::Rectangle<float> (x * sc, y * sc, w * sc, h * sc).toNearestInt();
    };

    const float top = 92.0f;
    for (int s = 0; s < 3; ++s)
    {
        const float x = 24.0f + (float) s * 160.0f;
        sectionTitle[s].setBounds (R (x, top + 10, 150, 24));
        sectionTitle[s].setFont (juce::FontOptions (17.0f * sc, juce::Font::bold));

        sectionLevel[s].slider.setBounds (R (x + 15, top + 40, 120, 136));
        sectionLevel[s].label.setBounds (R (x, top + 176, 150, 18));

        sectionFormant[s].slider.setBounds (R (x + 35, top + 204, 80, 92));
        sectionFormant[s].label.setBounds (R (x, top + 296, 150, 18));

        sectionOct[s].setBounds (R (x + 25, top + 330, 100, 28));
    }

    auto place = [&] (Knob& k, float x, float y)
    {
        k.slider.setBounds (R (x, y, 64, 78));
        k.label.setBounds (R (x - 8, y + 78, 80, 16));
    };

    const float gx = 518.0f, step = 62.0f;
    const float row1 = top + 30, row2 = top + 218;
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
