#include "PluginEditor.h"

namespace
{
    constexpr int editorW = 780, editorH = 520;
    const char* waveNames[3] = { "SAW", "SQUARE", "TRIANGLE" };
}

InfinityPolyEditor::InfinityPolyEditor (InfinityPolyProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      skins (makeSkins()),
      morphAtt  (p.apvts, ParamIDs::morph,   morph),
      cutoffAtt (p.apvts, ParamIDs::cutoffB, cutoff),
      volumeAtt (p.apvts, ParamIDs::volume,  volume),
      keyboard (p.keyboardState)
{
    lnf.setSkin (skins[0]);
    setLookAndFeel (&lnf);

    for (auto* s : { &morph, &cutoff })
    {
        s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s->setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s->setMouseDragSensitivity (220);
        s->setVelocityModeParameters (1.0, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        s->onValueChange = [this] { updateValueTexts(); };
        s->setWantsKeyboardFocus (false);
        addAndMakeVisible (*s);
    }
    morph.setDoubleClickReturnValue (true, 0.0);
    cutoff.setDoubleClickReturnValue (true, 4500.0);

    volume.setSliderStyle (juce::Slider::LinearVertical);
    volume.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    volume.setDoubleClickReturnValue (true, 0.3);
    volume.onValueChange = [this] { updateValueTexts(); };
    volume.setWantsKeyboardFocus (false);
    addAndMakeVisible (volume);

    for (int i = 0; i < 3; ++i)
    {
        auto& b = waveButtons[i];
        b.setButtonText (waveNames[i]);
        b.setClickingTogglesState (false);
        b.setWantsKeyboardFocus (false);
        b.onClick = [this, i] { if (waveAtt) waveAtt->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    waveAtt = std::make_unique<juce::ParameterAttachment> (
        *p.apvts.getParameter (ParamIDs::wave),
        [this] (float v) { setWaveButtons (juce::roundToInt (v)); });
    waveAtt->sendInitialUpdate();

    for (int i = 0; i < skins.size(); ++i)
        skinBox.addItem (skins[i].name, i + 1);
    skinBox.setWantsKeyboardFocus (false);
    skinBox.onChange = [this]
    {
        const auto name = skinBox.getText();
        proc.setSkinName (name);
        applySkin (name);
    };
    addAndMakeVisible (skinBox);

    addAndMakeVisible (keyboard);

    setWantsKeyboardFocus (true);
    setSize (editorW, editorH);
    applySkin (proc.getSkinName());

    // take keyboard focus once the window is on screen, so A-L play straight away
    juce::Component::SafePointer<InfinityPolyEditor> safe (this);
    juce::Timer::callAfterDelay (300, [safe] { if (safe != nullptr && safe->isShowing()) safe->grabKeyboardFocus(); });
}

void InfinityPolyEditor::mouseDown (const juce::MouseEvent&)
{
    grabKeyboardFocus();
}

InfinityPolyEditor::~InfinityPolyEditor()
{
    for (int i = 0; i < PolyKeyboard::numKeys; ++i)
        if (held[i]) proc.keyboardState.noteOff (1, PolyKeyboard::notes[i], 0.0f);
    setLookAndFeel (nullptr);
}

void InfinityPolyEditor::applySkin (const juce::String& name)
{
    int idx = 0;
    for (int i = 0; i < skins.size(); ++i)
        if (skins[i].name == name) idx = i;

    lnf.setSkin (skins[idx]);
    skinBox.setSelectedId (idx + 1, juce::dontSendNotification);
    keyboard.setLookAndFeelSkin (&lnf);
    sendLookAndFeelChange();
    repaint();
}

void InfinityPolyEditor::setWaveButtons (int index)
{
    for (int i = 0; i < 3; ++i)
        waveButtons[i].setToggleState (i == index, juce::dontSendNotification);
}

void InfinityPolyEditor::updateValueTexts()
{
    repaint (morphArea);
    repaint (cutoffArea);
    repaint (volumeArea);
}

void InfinityPolyEditor::resized()
{
    auto r = getLocalBounds();
    header = r.removeFromTop (56);
    footer = r.removeFromBottom (30);

    skinBox.setBounds (header.getRight() - 196, header.getCentreY() - 15, 176, 30);

    r.reduce (20, 0);
    panel = r.removeFromTop (252).withTrimmedTop (14);

    auto row = panel.reduced (16, 10);
    morphArea  = row.removeFromLeft (210);
    row.removeFromLeft (10);
    cutoffArea = row.removeFromLeft (180);
    row.removeFromLeft (10);
    volumeArea = row.removeFromRight (120);
    waveArea   = row;

    // knobs sit under a label line and above a value line
    morph.setBounds (morphArea.withTrimmedTop (26).withTrimmedBottom (40).withSizeKeepingCentre (156, 156));
    cutoff.setBounds (cutoffArea.withTrimmedTop (42).withTrimmedBottom (40).withSizeKeepingCentre (128, 128));

    auto wb = waveArea.withTrimmedTop (44).withSizeKeepingCentre (150, 3 * 38 + 2 * 10);
    for (auto& b : waveButtons)
    {
        b.setBounds (wb.removeFromTop (38));
        wb.removeFromTop (10);
    }

    volume.setBounds (volumeArea.withTrimmedTop (28).withTrimmedBottom (30).withSizeKeepingCentre (72, volumeArea.getHeight() - 58));

    r.removeFromTop (16);
    keysArea = r.removeFromTop (128).withSizeKeepingCentre (9 * 60 + 8 * 4, 128);
    keyboard.setBounds (keysArea);
}

void InfinityPolyEditor::paint (juce::Graphics& g)
{
    const auto& sk = lnf.getSkin();
    g.fillAll (sk.bg);

    if (sk.style == Skin::Style::neon)
    {
        // soft magenta glow rising behind the panel, and a horizon grid under the keys
        juce::ColourGradient glow (sk.accent.withAlpha (0.16f), (float) getWidth() * 0.5f, (float) panel.getBottom(),
                                   sk.accent.withAlpha (0.0f), (float) getWidth() * 0.5f, (float) panel.getY() - 60.0f, true);
        g.setGradientFill (glow);
        g.fillRect (getLocalBounds());

        g.setColour (sk.line.withAlpha (0.55f));
        const float horizon = (float) keysArea.getY() - 6.0f, floor = (float) footer.getY();
        for (int i = 0; i < 6; ++i)
        {
            const float t = (float) i / 5.0f;
            const float yy = horizon + (floor - horizon) * t * t;
            g.drawHorizontalLine ((int) yy, 0.0f, (float) getWidth());
        }
        const float cx = (float) getWidth() * 0.5f;
        for (int i = -12; i <= 12; ++i)
            g.drawLine (cx + (float) i * 30.0f, horizon, cx + (float) i * 140.0f, floor, 1.0f);
    }

    // header bar
    g.setColour (sk.panel);
    g.fillRect (header);
    g.setColour (sk.line);
    g.drawHorizontalLine (header.getBottom() - 1, 0.0f, (float) getWidth());

    auto titleArea = header.withTrimmedLeft (22);
    const juce::String title = "INFINITY POLY";
    auto titleFont = lnf.font (22.0f, true).withExtraKerningFactor (0.08f);
    if (sk.style == Skin::Style::neon)
    {
        g.setColour (sk.accent.withAlpha (0.45f));
        g.setFont (titleFont);
        for (auto d : { juce::Point<int> (-1, 0), { 1, 0 }, { 0, -1 }, { 0, 1 } })
            g.drawText (title, titleArea.translated (d.x, d.y), juce::Justification::centredLeft);
    }
    g.setColour (sk.style == Skin::Style::neon ? sk.ink : sk.accent);
    g.setFont (titleFont);
    g.drawText (title, titleArea, juce::Justification::centredLeft);
    const int titleW = juce::GlyphArrangement::getStringWidthInt (titleFont, title);
    g.setColour (sk.muted);
    g.setFont (lnf.font (12.5f));
    g.drawText ("Morphing poly synth  |  VOG Audio", titleArea.withTrimmedLeft (titleW + 16).withTrimmedBottom (2),
                juce::Justification::centredLeft);
    g.drawText ("SKIN", skinBox.getBounds().translated (-50, 0).withWidth (44), juce::Justification::centredRight);

    // control panel
    g.setColour (sk.panel);
    g.fillRoundedRectangle (panel.toFloat(), 10.0f);
    g.setColour (sk.style == Skin::Style::neon ? sk.accent.withAlpha (0.35f) : sk.line.brighter (0.2f));
    g.drawRoundedRectangle (panel.toFloat().reduced (0.5f), 10.0f, 1.0f);

    auto label = [&] (juce::Rectangle<int> area, const juce::String& text, const juce::String& sub)
    {
        auto top = area.removeFromTop (24);
        g.setColour (sk.muted);
        g.setFont (lnf.font (12.0f, true).withExtraKerningFactor (0.1f));
        g.drawText (text, top, juce::Justification::centred);
        if (sub.isNotEmpty())
        {
            g.setFont (lnf.font (11.0f));
            g.drawText (sub, area.removeFromTop (14), juce::Justification::centred);
        }
    };

    auto value = [&] (juce::Rectangle<int> area, const juce::String& text, float size, juce::Colour c)
    {
        auto bottom = area.removeFromBottom (40);
        g.setFont (lnf.font (size, true));
        if (sk.style == Skin::Style::neon || sk.style == Skin::Style::crt)
        {
            g.setColour (c.withAlpha (0.25f));
            g.drawText (text, bottom.translated (0, 1).expanded (1, 0), juce::Justification::centred);
        }
        g.setColour (c);
        g.drawText (text, bottom, juce::Justification::centred);
    };

    label (morphArea, "MORPH", {});
    {
        // A and B at the two ends of the Morph arc
        const auto c = morph.getBounds().toFloat().getCentre();
        const float rr = (float) morph.getWidth() * 0.5f * 60.0f / 60.0f;
        const auto pa = c.getPointOnCircumference (rr, juce::MathConstants<float>::pi * 1.25f);
        const auto pb = c.getPointOnCircumference (rr, juce::MathConstants<float>::pi * 2.75f);
        g.setFont (lnf.font (14.0f, true));
        g.setColour (morph.getValue() < 0.5 ? sk.accent : sk.muted);
        g.drawText ("A", juce::Rectangle<float> (24, 20).withCentre (pa.translated (-10, 12)), juce::Justification::centred);
        g.setColour (morph.getValue() >= 0.5 ? sk.accent : sk.muted);
        g.drawText ("B", juce::Rectangle<float> (24, 20).withCentre (pb.translated (10, 12)), juce::Justification::centred);
    }
    value (morphArea, juce::String (morph.getValue(), 2), 26.0f, sk.accent);

    label (cutoffArea, "CUTOFF B", "filter at morph B");
    const double hz = cutoff.getValue();
    value (cutoffArea, hz >= 1000.0 ? juce::String (hz / 1000.0, 2) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz", 17.0f, sk.ink);

    label (waveArea, "OSC1 WAVE", "osc2: square, +0.5% detune");

    label (volumeArea, "VOLUME", {});
    value (volumeArea, juce::String (juce::roundToInt (volume.getValue() * 100.0)) + "%", 16.0f, sk.ink);

    // keyboard hint
    g.setColour (sk.muted);
    g.setFont (lnf.font (12.0f));
    g.drawText ("Play with a MIDI keyboard, click the keys, or press A S D F G H J K L",
                keysArea.withY (keysArea.getBottom() + 6).withHeight (18).expanded (120, 0), juce::Justification::centred);

    // footer
    g.setColour (sk.line);
    g.drawHorizontalLine (footer.getY(), 0.0f, (float) getWidth());
    g.setColour (sk.muted);
    g.setFont (lnf.font (11.5f));
    g.drawText ("Skin: " + sk.name, footer.reduced (20, 0), juce::Justification::centredLeft);
    g.drawText (sk.description, footer.reduced (20, 0), juce::Justification::centredRight);
}

void InfinityPolyEditor::paintOverChildren (juce::Graphics& g)
{
    if (lnf.getSkin().style == Skin::Style::crt)
    {
        // faint CRT scanlines
        g.setColour (juce::Colours::black.withAlpha (0.12f));
        for (int y = 0; y < getHeight(); y += 3)
            g.drawHorizontalLine (y, 0.0f, (float) getWidth());
    }
}

// ---- Computer keyboard: A S D F G H J K L ----------------------------------------------------
bool InfinityPolyEditor::keyPressed (const juce::KeyPress& key)
{
    const auto c = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
    for (int i = 0; i < PolyKeyboard::numKeys; ++i)
        if (c == (juce::juce_wchar) PolyKeyboard::computerKeys[i])
        {
            if (! held[i])   // ignore auto-repeat
            {
                held[i] = true;
                proc.keyboardState.noteOn (1, PolyKeyboard::notes[i], 0.8f);
            }
            return true;
        }
    return false;
}

bool InfinityPolyEditor::keyStateChanged (bool)
{
    bool used = false;
    for (int i = 0; i < PolyKeyboard::numKeys; ++i)
    {
        const bool down = juce::KeyPress::isKeyCurrentlyDown ((int) PolyKeyboard::computerKeys[i])
                       || juce::KeyPress::isKeyCurrentlyDown ((int) PolyKeyboard::computerKeys[i] - 32);
        if (held[i] && ! down)
        {
            held[i] = false;
            proc.keyboardState.noteOff (1, PolyKeyboard::notes[i], 0.0f);
            used = true;
        }
    }
    return used;
}
