#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PolyBinaryData.h"

// Skins from the "INFINITY plug-in skins" design system (design/plugin-skins/README.md).
struct Skin
{
    juce::String name, description;
    juce::Colour bg, panel, ink, muted, accent, line;
    enum class Style { neon, crt } style;
    juce::Typeface::Ptr face, faceBold;
};

inline juce::Typeface::Ptr loadFace (const void* data, int size)
{
    return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
}

inline juce::Array<Skin> makeSkins()
{
    using C = juce::Colour;
    static auto orbitron = loadFace (PolyBinaryData::Orbitron_ttf, PolyBinaryData::Orbitron_ttfSize);
    static auto plex     = loadFace (PolyBinaryData::IBMPlexMonoRegular_ttf, PolyBinaryData::IBMPlexMonoRegular_ttfSize);
    static auto plexBold = loadFace (PolyBinaryData::IBMPlexMonoBold_ttf, PolyBinaryData::IBMPlexMonoBold_ttfSize);

    juce::Array<Skin> s;
    s.add ({ "Synthwave", "Neon glow - purple night",
             C (0xff120a24), C (0xff1c1036), C (0xfff5e9ff), C (0xffb49bdc), C (0xffff3df0), C (0xff3a2470),
             Skin::Style::neon, orbitron, orbitron });
    s.add ({ "Console Green", "Mixing-desk CRT - phosphor green",
             C (0xff0b120d), C (0xff101a13), C (0xffc8ffd4), C (0xff6fa77c), C (0xff38ff7a), C (0xff1d3324),
             Skin::Style::crt, plex, plexBold });
    return s;
}

// Draws the Machined aluminium knob (design/hardware/Knobs-04) and the
// Long-throw console fader (design/hardware/Faders-01), tinted by the skin.
class PolyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void setSkin (const Skin& s)
    {
        skin = s;
        setColour (juce::ComboBox::backgroundColourId, s.panel);
        setColour (juce::ComboBox::outlineColourId, s.line);
        setColour (juce::ComboBox::textColourId, s.ink);
        setColour (juce::ComboBox::arrowColourId, s.accent);
        setColour (juce::PopupMenu::backgroundColourId, s.panel);
        setColour (juce::PopupMenu::textColourId, s.ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, s.accent);
        setColour (juce::PopupMenu::highlightedTextColourId, s.bg);
        setColour (juce::TextButton::buttonColourId, s.bg);
        setColour (juce::TextButton::buttonOnColourId, s.accent);
        setColour (juce::TextButton::textColourOffId, s.muted);
        setColour (juce::TextButton::textColourOnId, s.bg);
        setColour (juce::Label::textColourId, s.ink);
    }

    const Skin& getSkin() const { return skin; }

    juce::Font font (float height, bool bold = false) const
    {
        auto face = bold ? skin.faceBold : skin.face;
        if (face == nullptr)
            return juce::Font (juce::FontOptions (height));
        auto f = juce::Font (juce::FontOptions (face).withHeight (height));
        return bold && skin.style == Skin::Style::neon ? f.boldened() : f;
    }

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font& f) override
    {
        if (skin.face != nullptr)
            return f.isBold() && skin.faceBold != nullptr ? skin.faceBold : skin.face;
        return LookAndFeel_V4::getTypefaceForFont (f);
    }

    // ---- Machined aluminium knob ----------------------------------------------------------
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override
    {
        using namespace juce;
        const float size = (float) jmin (w, h);
        const float s = size / 120.0f;                  // the reference SVG is 120 x 120
        const Point<float> c ((float) x + (float) w * 0.5f, (float) y + (float) h * 0.5f);
        const float angle = startAngle + pos * (endAngle - startAngle);

        auto polar = [&] (float r, float a) { return c.getPointOnCircumference (r * s, a); };

        // value arc in the skin's accent, outside the scale
        {
            Path track, value;
            track.addCentredArc (c.x, c.y, 56 * s, 56 * s, 0, startAngle, endAngle, true);
            value.addCentredArc (c.x, c.y, 56 * s, 56 * s, 0, startAngle, angle, true);
            g.setColour (skin.line);
            g.strokePath (track, PathStrokeType (3.0f * s, PathStrokeType::curved, PathStrokeType::rounded));
            if (pos > 0.001f)
            {
                if (skin.style == Skin::Style::neon)
                {
                    g.setColour (skin.accent.withAlpha (0.25f));
                    g.strokePath (value, PathStrokeType (8.0f * s, PathStrokeType::curved, PathStrokeType::rounded));
                }
                g.setColour (skin.accent);
                g.strokePath (value, PathStrokeType (3.0f * s, PathStrokeType::curved, PathStrokeType::rounded));
            }
        }

        // 11 scale ticks
        g.setColour (skin.muted);
        for (int i = 0; i <= 10; ++i)
        {
            const float a = startAngle + (endAngle - startAngle) * (float) i / 10.0f;
            g.drawLine ({ polar (46, a), polar (51, a) }, 2.0f * s);
        }

        // drop shadow under the skirt
        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillEllipse (Rectangle<float> (80 * s, 80 * s).withCentre (c.translated (0, 3 * s)));

        // knurled silver skirt
        const Rectangle<float> skirt = Rectangle<float> (76 * s, 76 * s).withCentre (c);
        const Point<float> hot (skirt.getX() + skirt.getWidth() * 0.40f, skirt.getY() + skirt.getHeight() * 0.35f);
        ColourGradient silver (Colour (0xfff1f3f6), hot, Colour (0xff8b9199), hot.translated (skirt.getWidth() * 0.62f, 0), true);
        g.setGradientFill (silver);
        g.fillEllipse (skirt);

        g.setColour (Colour (0xff7d838c));
        for (int i = 0; i < 72; ++i)
        {
            const float a = angle + MathConstants<float>::twoPi * (float) i / 72.0f;
            g.drawLine ({ polar (35, a), polar (38, a) }, 1.5f * s);
        }

        // brushed top
        const Rectangle<float> top = Rectangle<float> (60 * s, 60 * s).withCentre (c);
        ColourGradient brushed (Colour (0xffe6e9ee), top.getTopLeft(), Colour (0xffdfe3e8), top.getBottomRight(), false);
        brushed.addColour (0.5, Colour (0xffb5bac2));
        g.setGradientFill (brushed);
        g.fillEllipse (top);
        // fine circular brushing
        g.setColour (Colours::white.withAlpha (0.10f));
        for (float r = 4.0f; r < 30.0f; r += 2.5f)
            g.drawEllipse (Rectangle<float> (r * 2 * s, r * 2 * s).withCentre (c), 0.6f * s);
        g.setColour (Colours::black.withAlpha (0.25f));
        g.drawEllipse (top, 1.0f * s);

        // pointer
        g.setColour (Colour (0xff20242a));
        Path p;
        p.startNewSubPath (polar (14, angle));
        p.lineTo (polar (28, angle));
        g.strokePath (p, PathStrokeType (2.8f * s, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // ---- Long-throw console fader ---------------------------------------------------------
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos,
                           float, float, juce::Slider::SliderStyle style, juce::Slider& sl) override
    {
        using namespace juce;
        if (style != Slider::LinearVertical)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, sliderPos, 0, 0, style, sl);
            return;
        }

        const float sx = (float) sl.getWidth() / 120.0f;
        const float cx = (float) x + (float) w * 0.5f;
        // x, y, w, h is the cap's travel; the cap overhangs it by half its height at each end
        const float top = (float) y;
        const float bottom = (float) (y + h);

        // slot
        g.setColour (Colour (0xff07090b));
        g.fillRoundedRectangle (cx - 4 * sx, top - 8 * sx, 8 * sx, bottom - top + 16 * sx, 4 * sx);

        // accent level in the slot, below the cap
        g.setColour (skin.accent.withAlpha (skin.style == Skin::Style::neon ? 0.9f : 0.75f));
        g.fillRoundedRectangle (cx - 1.5f * sx, sliderPos, 3 * sx, bottom - sliderPos + 6 * sx, 1.5f * sx);

        // scale ticks both sides
        g.setColour (skin.muted);
        for (int i = 0; i <= 10; ++i)
        {
            const float ty = top + (bottom - top) * (float) i / 10.0f;
            const float len = (i % 5 == 0) ? 16.0f : 12.0f;
            g.drawLine (cx - 30 * sx, ty, cx - (30 - len) * sx, ty, 1.5f);
            g.drawLine (cx + (30 - len) * sx, ty, cx + 30 * sx, ty, 1.5f);
        }

        // cap: 48 x 34 in the reference
        const Rectangle<float> cap (cx - 24 * sx, sliderPos - 17 * sx, 48 * sx, 34 * sx);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (cap.translated (0, 3 * sx), 4 * sx);
        ColourGradient capGrad (Colour (0xff4a4f57), cap.getX(), cap.getY(), Colour (0xff121418), cap.getX(), cap.getBottom(), false);
        g.setGradientFill (capGrad);
        g.fillRoundedRectangle (cap, 4 * sx);
        g.setColour (Colours::black.withAlpha (0.35f));
        for (int i = 1; i <= 7; ++i)
        {
            const float gy = cap.getY() + 4 * sx * (float) i;
            g.drawLine (cap.getX() + 2 * sx, gy, cap.getRight() - 2 * sx, gy, 1.0f);
        }
        g.setColour (Colours::white);
        g.fillRect (cap.getX(), sliderPos - 1.5f * sx, cap.getWidth(), 3 * sx);
    }

    static float capHalf (int w) { return 17.0f * (float) w / 120.0f + 2.0f; }

    juce::Slider::SliderLayout getSliderLayout (juce::Slider& sl) override
    {
        auto layout = LookAndFeel_V4::getSliderLayout (sl);
        if (sl.getSliderStyle() == juce::Slider::LinearVertical)
        {
            // keep the cap inside the component: travel stops half a cap from each end
            const int m = (int) capHalf (sl.getWidth());
            layout.sliderBounds = sl.getLocalBounds().reduced (0, m);
            layout.textBoxBounds = {};
        }
        return layout;
    }

    int getSliderThumbRadius (juce::Slider&) override { return 0; }

    // ---- Combo box (skin menu) ------------------------------------------------------------
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (skin.bg);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (skin.line.brighter (0.3f));
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
        juce::Path arrow;
        const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
        arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
        g.setColour (skin.accent);
        g.fillPath (arrow);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (13.0f); }
    juce::Font getPopupMenuFont() override               { return font (14.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return font (12.5f, true); }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (10, 1, box.getWidth() - 30, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    // ---- Wave buttons -----------------------------------------------------------------------
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = b.getToggleState();
        if (on && skin.style == Skin::Style::neon)
        {
            g.setColour (skin.accent.withAlpha (0.25f));
            g.fillRoundedRectangle (r.expanded (1.0f), 7.0f);
        }
        g.setColour (on ? skin.accent : (over || down ? skin.line.brighter (0.2f) : skin.bg));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (on ? skin.accent : skin.line.brighter (0.3f));
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
    }

private:
    Skin skin;
};
