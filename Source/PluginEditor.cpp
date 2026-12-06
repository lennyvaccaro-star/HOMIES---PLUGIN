#include "PluginEditor.h"

namespace colours
{
    const juce::Colour paper  { 0xfff3f3f3 };
    const juce::Colour ink    { 0xff0a0a0a };
    const juce::Colour red    { 0xffc8102e };
    const juce::Colour orange { 0xffff7a2e };
}

static constexpr float kBaseW = 1000.0f, kBaseH = 800.0f;

//==============================================================================
HomiesLookAndFeel::HomiesLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, colours::ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, colours::ink);
    setColour (juce::ComboBox::backgroundColourId, juce::Colours::white.withAlpha (0.9f));
    setColour (juce::ComboBox::textColourId, colours::ink);
    setColour (juce::ComboBox::outlineColourId, colours::ink);
    setColour (juce::ComboBox::arrowColourId, colours::red);
    setColour (juce::PopupMenu::backgroundColourId, colours::ink);
    setColour (juce::PopupMenu::textColourId, juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::red);
    setColour (juce::TextButton::textColourOffId, colours::ink);
    setColour (juce::TextButton::textColourOnId, colours::ink);
}

void HomiesLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float startAngle, float endAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (5.0f);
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

    const float knobR = radius - track * 2.2f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2a2a), centre.x, centre.y - knobR,
                                             colours::ink, centre.x, centre.y + knobR, false));
    g.fillEllipse (juce::Rectangle<float> (knobR * 2, knobR * 2).withCentre (centre));

    juce::Path pointer;
    pointer.addRoundedRectangle (-track * 0.4f, -knobR + 3.0f, track * 0.8f, knobR * 0.45f, track * 0.4f);
    g.setColour (juce::Colour (0xfff3e7d7));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
}

void HomiesLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<int> (0, 0, w, h).toFloat().reduced (0.75f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 6.0f, 1.5f);

    juce::Path arrow;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.fillPath (arrow);
}

void HomiesLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.75f);
    g.setColour (down ? colours::red : (over ? juce::Colours::white : juce::Colours::white.withAlpha (0.9f)));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (colours::ink);
    g.drawRoundedRectangle (r, 6.0f, 1.5f);
}

//==============================================================================
HomiesEditor::HomiesEditor (HomiesProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    crew = juce::ImageCache::getFromMemory (BinaryData::homies_crew_png, BinaryData::homies_crew_pngSize);

    // ---- presets
    const auto& ps = homies::presets();
    juce::String lastArtist;
    for (int i = 0; i < (int) ps.size(); ++i)
    {
        const juce::String artist (ps[(size_t) i].artist);
        if (lastArtist.isNotEmpty() && artist != lastArtist) presetBox.addSeparator();
        if (artist != lastArtist) presetBox.addSectionHeading (artist);
        presetBox.addItem (artist + juce::String::fromUTF8 (" \xc2\xb7 ") + juce::String::fromUTF8 (ps[(size_t) i].slot), i + 1);
        lastArtist = artist;
    }
    presetBox.setJustificationType (juce::Justification::centred);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != proc.getCurrentPresetIndex()) proc.loadPreset (idx);
    };
    addAndMakeVisible (presetBox);
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (1); };
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);

    juce::Component::SafePointer<HomiesEditor> safe (this);
    proc.onPresetChanged = [safe]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->refreshPreset(); });
    };
    refreshPreset();

    // ---- tonalité
    keyBox.addItemList ({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    scaleBox.addItemList ({ "Major", "Minor" }, 1);
    for (auto* b : { &keyBox, &scaleBox }) { b->setJustificationType (juce::Justification::centred); addAndMakeVisible (*b); }
    keyAtt = std::make_unique<ComboAttachment> (proc.apvts, "key", keyBox);
    scaleAtt = std::make_unique<ComboAttachment> (proc.apvts, "scale", scaleBox);
    keyLabel.setText ("KEY", juce::dontSendNotification);
    keyLabel.setJustificationType (juce::Justification::centredRight);
    keyLabel.setColour (juce::Label::textColourId, colours::red);
    addAndMakeVisible (keyLabel);

    // ---- modules (l'ordre suit la mise en page)
    addKnob ("tune", "Tune");      addKnob ("speed", "Speed");     addKnob ("shift", "Pitch");
    addKnob ("formant", "Formant"); addKnob ("shiftmix", "Shift mix");
    addKnob ("lowcut", "Low cut"); addKnob ("mud", "Mud");         addKnob ("presence", "Presence");
    addKnob ("air", "Air");        addKnob ("highcut", "High cut");
    addKnob ("deess", "De-ess");   addKnob ("fet", "FET");          addKnob ("opto", "Opto");
    addKnob ("drive", "Drive");    addKnob ("lofi", "Lo-fi");
    addKnob ("delay", "Delay");    addKnob ("feedback", "Feedback"); addKnob ("slap", "Slap");
    addKnob ("duck", "Duck");
    addKnob ("doubler", "Double"); addKnob ("width", "Width");     addKnob ("reverb", "Reverb");
    addKnob ("size", "Size");      addKnob ("out", "Output");

    timeBox.addItemList ({ "1/16", "1/8", "1/8 dot", "1/4", "1/4 dot", "1/2" }, 1);
    timeBox.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (timeBox);
    timeAtt = std::make_unique<ComboAttachment> (proc.apvts, "dtime", timeBox);
    timeLabel.setText ("Time", juce::dontSendNotification);
    timeLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (timeLabel);

    panels = {
        { "PITCH",              24, 110, 470, 150 }, { "EQ",    506, 110, 470, 150 },
        { "DYNAMICS & COLOR",   24, 272, 470, 150 }, { "DELAY", 506, 272, 470, 150 },
        { "SPACE & OUTPUT",     24, 434, 470, 150 }
    };

    setResizable (true, true);
    setResizeLimits ((int) (kBaseW * 0.7f), (int) (kBaseH * 0.7f), (int) (kBaseW * 1.6f), (int) (kBaseH * 1.6f));
    getConstrainer()->setFixedAspectRatio (kBaseW / kBaseH);
    setSize ((int) kBaseW, (int) kBaseH);
}

HomiesEditor::~HomiesEditor()
{
    proc.onPresetChanged = nullptr;
    setLookAndFeel (nullptr);
}

HomiesEditor::Knob& HomiesEditor::addKnob (const char* paramId, const char* text)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 16);
    k->slider.setColour (juce::Slider::textBoxTextColourId, colours::ink.withAlpha (0.6f));
    k->slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k->slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (k->slider);
    k->attachment = std::make_unique<SliderAttachment> (proc.apvts, paramId, k->slider);
    k->label.setText (text, juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (k->label);
    knobs.push_back (std::move (k));
    return *knobs.back();
}

void HomiesEditor::refreshPreset()
{
    presetBox.setSelectedId (proc.getCurrentPresetIndex() + 1, juce::dontSendNotification);
}

void HomiesEditor::stepPreset (int delta)
{
    const int n = (int) homies::presets().size();
    proc.loadPreset ((proc.getCurrentPresetIndex() + delta + n) % n);
}

void HomiesEditor::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float sc = b.getWidth() / kBaseW;

    g.fillAll (colours::paper);

    // illustration en fond, pleine largeur, en bas (fixe)
    if (crew.isValid())
    {
        const float w = b.getWidth();
        const float h = w * (float) crew.getHeight() / (float) crew.getWidth();
        g.drawImage (crew, juce::Rectangle<float> (0.0f, b.getHeight() - h, w, h), juce::RectanglePlacement::stretchToFit);
    }

    // grain photocopie
    juce::Random rng (2003);
    for (int i = 0; i < 4000; ++i)
    {
        g.setColour (colours::ink.withAlpha (rng.nextFloat() * 0.06f));
        g.fillRect (rng.nextFloat() * b.getWidth(), rng.nextFloat() * b.getHeight(), 1.0f, 1.0f);
    }

    g.setColour (colours::ink);
    g.setFont (juce::FontOptions (54.0f * sc, juce::Font::bold));
    g.drawText ("HOMIES", juce::Rectangle<float> (28 * sc, 14 * sc, 300 * sc, 58 * sc), juce::Justification::centredLeft);
    g.setColour (colours::red);
    g.setFont (juce::FontOptions (14.0f * sc, juce::Font::bold));
    g.drawText (juce::String::fromUTF8 ("VOCAL CHAIN  \xc2\xb7  BY LE2NY"), juce::Rectangle<float> (31 * sc, 68 * sc, 300 * sc, 18 * sc),
                juce::Justification::centredLeft);

    for (const auto& pn : panels)
    {
        const auto r = juce::Rectangle<float> (pn.x * sc, pn.y * sc, pn.w * sc, pn.h * sc);
        g.setColour (juce::Colours::white.withAlpha (0.74f));
        g.fillRoundedRectangle (r, 10 * sc);
        g.setColour (colours::ink);
        g.drawRoundedRectangle (r, 10 * sc, 1.5f * sc);
        g.setColour (colours::red);
        g.setFont (juce::FontOptions (12.0f * sc, juce::Font::bold));
        g.drawText (pn.title, juce::Rectangle<float> ((pn.x + 14) * sc, (pn.y + 6) * sc, pn.w * sc, 16 * sc), juce::Justification::centredLeft);
    }
}

void HomiesEditor::resized()
{
    const float sc = (float) getWidth() / kBaseW;
    auto R = [sc] (float x, float y, float w, float h)
    {
        return juce::Rectangle<float> (x * sc, y * sc, w * sc, h * sc).toNearestInt();
    };

    prevButton.setBounds (R (360, 32, 38, 36));
    presetBox.setBounds (R (404, 32, 290, 36));
    nextButton.setBounds (R (700, 32, 38, 36));
    keyLabel.setBounds (R (744, 32, 50, 36));
    keyBox.setBounds (R (800, 32, 70, 36));
    scaleBox.setBounds (R (876, 32, 100, 36));

    for (auto* l : { &keyLabel })
        l->setFont (juce::FontOptions (14.0f * sc, juce::Font::bold));

    // 5 emplacements par panneau
    auto slot = [&] (int panel, int i) -> juce::Point<float>
    {
        const auto& pn = panels[(size_t) panel];
        return { pn.x + 24.0f + (float) i * 88.0f, pn.y + 24.0f };
    };
    auto place = [&] (int knobIndex, int panel, int i)
    {
        auto& k = *knobs[(size_t) knobIndex];
        const auto pt = slot (panel, i);
        k.slider.setBounds (R (pt.x, pt.y, 72, 92));
        k.label.setBounds (R (pt.x - 8, pt.y + 92, 88, 18));
        k.label.setFont (juce::FontOptions (12.5f * sc));
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::roundToInt (76 * sc), juce::roundToInt (16 * sc));
    };

    int k = 0;
    for (int i = 0; i < 5; ++i) place (k++, 0, i);   // pitch
    for (int i = 0; i < 5; ++i) place (k++, 1, i);   // eq
    for (int i = 0; i < 5; ++i) place (k++, 2, i);   // dyn & color
    for (int i = 0; i < 4; ++i) place (k++, 3, i);   // delay, feedback, slap, duck
    for (int i = 0; i < 5; ++i) place (k++, 4, i);   // space & output

    const auto t = slot (3, 4);
    timeBox.setBounds (R (t.x - 4, t.y + 30, 80, 30));
    timeLabel.setBounds (R (t.x - 8, t.y + 92, 88, 18));
    timeLabel.setFont (juce::FontOptions (12.5f * sc));
}
