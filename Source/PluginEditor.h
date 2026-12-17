#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Skin.h"

// Nine white keys C4-D5, like the web demo. Click, or press A S D F G H J K L.
class PolyKeyboard : public juce::Component, private juce::Timer
{
public:
    explicit PolyKeyboard (juce::MidiKeyboardState& s) : state (s)
    {
        startTimerHz (30);
    }

    static constexpr int numKeys = 9;
    static constexpr int notes[numKeys] = { 60, 62, 64, 65, 67, 69, 71, 72, 74 };
    static constexpr const char* names[numKeys] = { "C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5", "D5" };
    static constexpr char computerKeys[numKeys] = { 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l' };

    void setLookAndFeelSkin (PolyLookAndFeel* l) { lnf = l; repaint(); }

    void paint (juce::Graphics& g) override
    {
        if (lnf == nullptr) return;
        const auto& sk = lnf->getSkin();
        for (int i = 0; i < numKeys; ++i)
        {
            auto r = keyBounds (i);
            const bool down = lit[i];
            if (down && sk.style == Skin::Style::neon)
            {
                g.setColour (sk.accent.withAlpha (0.3f));
                g.fillRoundedRectangle (r.expanded (3.0f), 8.0f);
            }
            juce::ColourGradient grad (down ? sk.accent : sk.panel.brighter (0.25f), r.getX(), r.getY(),
                                       down ? sk.accent.darker (0.25f) : sk.panel.brighter (0.08f), r.getX(), r.getBottom(), false);
            g.setGradientFill (grad);
            juce::Path p;
            p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 6.0f, 6.0f, false, false, true, true);
            g.fillPath (p);
            g.setColour (down ? sk.accent : sk.line.brighter (0.4f));
            g.strokePath (p, juce::PathStrokeType (1.0f));

            g.setColour (down ? sk.bg : sk.muted);
            g.setFont (lnf->font (12.0f, down));
            g.drawText (names[i], r.removeFromBottom (24.0f), juce::Justification::centred);
            g.setColour ((down ? sk.bg : sk.muted).withAlpha (0.6f));
            g.setFont (lnf->font (11.0f));
            g.drawText (juce::String::charToString (juce::CharPointer_ASCII::CharType (computerKeys[i] - 32)),
                        r.removeFromBottom (18.0f), juce::Justification::centred);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override { press (keyAt (e.position)); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const int k = contains (e.position.toInt()) ? keyAt (e.position) : -1;
        if (k != mouseKey) press (k);
    }
    void mouseUp (const juce::MouseEvent&) override   { press (-1); }
    void mouseExit (const juce::MouseEvent&) override { if (! isMouseButtonDown()) press (-1); }

private:
    juce::Rectangle<float> keyBounds (int i) const
    {
        const float gap = 4.0f;
        const float kw = (getWidth() - gap * (numKeys - 1)) / (float) numKeys;
        return { i * (kw + gap), 0.0f, kw, (float) getHeight() };
    }

    int keyAt (juce::Point<float> p) const
    {
        for (int i = 0; i < numKeys; ++i)
            if (keyBounds (i).contains (p)) return i;
        return -1;
    }

    void press (int k)
    {
        if (mouseKey >= 0) state.noteOff (1, notes[mouseKey], 0.0f);
        mouseKey = k;
        if (k >= 0) state.noteOn (1, notes[k], 0.8f);
    }

    void timerCallback() override
    {
        bool changed = false;
        for (int i = 0; i < numKeys; ++i)
        {
            const bool on = state.isNoteOnForChannels (0xffff, notes[i]);
            if (on != lit[i]) { lit[i] = on; changed = true; }
        }
        if (changed) repaint();
    }

    juce::MidiKeyboardState& state;
    PolyLookAndFeel* lnf = nullptr;
    bool lit[numKeys] {};
    int mouseKey = -1;
};

class InfinityPolyEditor : public juce::AudioProcessorEditor
{
public:
    explicit InfinityPolyEditor (InfinityPolyProcessor&);
    ~InfinityPolyEditor() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

    bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent&) override;
    bool keyStateChanged (bool isKeyDown) override;

private:
    void applySkin (const juce::String& name);
    void updateValueTexts();
    void setWaveButtons (int index);

    InfinityPolyProcessor& proc;
    juce::Array<Skin> skins;
    PolyLookAndFeel lnf;

    juce::Slider morph, cutoff, volume;
    juce::AudioProcessorValueTreeState::SliderAttachment morphAtt, cutoffAtt, volumeAtt;

    juce::TextButton waveButtons[3];
    std::unique_ptr<juce::ParameterAttachment> waveAtt;

    juce::ComboBox skinBox;
    PolyKeyboard keyboard;

    bool held[PolyKeyboard::numKeys] {};

    juce::Rectangle<int> header, footer, panel, morphArea, cutoffArea, waveArea, volumeArea, keysArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InfinityPolyEditor)
};
