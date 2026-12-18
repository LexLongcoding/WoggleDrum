// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Theme.h"
#include "BinaryData.h"
#include <map>
#include <tuple>

namespace
{
    juce::Typeface::Ptr loadTypeface (const char* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, static_cast<size_t> (size));
    }
}

Theme::Typefaces::Typefaces()
    : bold  (loadTypeface (BinaryData::DecuDisplayBold_ttf,  BinaryData::DecuDisplayBold_ttfSize)),
      black (loadTypeface (BinaryData::DecuDisplayBlack_ttf, BinaryData::DecuDisplayBlack_ttfSize)),
      mono  (loadTypeface (BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize))
{
}

namespace
{
    // Shared and reference-counted: lives while any editor (FontKeeper) or call holds it,
    // so nothing is left to destruct after JUCE shuts down when the plugin unloads.
    juce::SharedResourcePointer<Theme::Typefaces> typefaces() { return {}; }
}

namespace Theme
{
    juce::Font display (float height, bool black)
    {
        return juce::Font (juce::FontOptions().withTypeface (black ? typefaces()->black : typefaces()->bold)
                                              .withHeight (height).withKerningFactor (0.06f));
    }

    juce::Font mono (float height)
    {
        return juce::Font (juce::FontOptions().withTypeface (typefaces()->mono)
                                              .withHeight (height).withKerningFactor (0.06f));
    }

    juce::Colour familyColour (int family)
    {
        switch (family)
        {
            case 0:  return braids;
            case 1:  return plaits;
            case 2:  return peaks;
            default: return violet;
        }
    }

    juce::Colour sourceColour (int s)
    {
        switch (s)
        {
            case 1: return juce::Colour (0xff9ad0c2);   // stepped: sea glass
            case 2: return juce::Colour (0xff7fc4d8);   // smooth: lagoon
            case 3: return juce::Colour (0xffb5e08a);   // woggle: fresh green
            case 4: return juce::Colour (0xffee7a68);   // burst: coral
            case 5: return juce::Colour (0xffd0c3e8);   // clock: lilac
            case 6: return juce::Colour (0xfff2c25c);   // lfo 1: gold
            case 7: return juce::Colour (0xffe592a2);   // lfo 2: rose
            default: return dim;
        }
    }

    void paintSunrise (juce::Graphics& g, juce::Rectangle<float> r)
    {
        // sky: night indigo -> plum -> dusky rose -> ember at the horizon
        juce::ColourGradient sky (juce::Colour (0xff0f1230), r.getX(), r.getY(), juce::Colour (0xff6a3a48), r.getX(), r.getBottom(), false);
        sky.addColour (0.42, juce::Colour (0xff221f45));
        sky.addColour (0.70, juce::Colour (0xff3d2a4e));
        sky.addColour (0.90, juce::Colour (0xff5b3449));
        g.setGradientFill (sky);
        g.fillRect (r);

        // the sun, just below the bottom edge: a wide soft glow and a warmer core
        const float cx = r.getCentreX(), cy = r.getBottom() + r.getHeight() * 0.10f;
        for (auto [rad, col, a] : { std::tuple<float, juce::uint32, float> { r.getWidth() * 0.62f, 0xffe7834e, 0.30f },
                                    { r.getWidth() * 0.34f, 0xffffb46a, 0.32f },
                                    { r.getWidth() * 0.15f, 0xffffd59a, 0.30f } })
        {
            juce::ColourGradient glow (juce::Colour (col).withAlpha (a), cx, cy, juce::Colour (col).withAlpha (0.0f), cx + rad, cy, true);
            g.setGradientFill (glow);
            g.fillEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
        }

        // faint rays fanning up from the sun
        juce::Random rnd (11);
        for (int i = 0; i < 26; ++i)
        {
            const float ang = juce::MathConstants<float>::pi * (1.06f + 0.88f * (static_cast<float> (i) + 0.5f) / 26.0f);
            const float w = 0.010f + 0.018f * rnd.nextFloat();
            const float len = r.getHeight() * (1.1f + 0.5f * rnd.nextFloat());
            juce::Path ray;
            ray.startNewSubPath (cx, cy);
            ray.lineTo (cx + std::cos (ang - w) * len, cy + std::sin (ang - w) * len);
            ray.lineTo (cx + std::cos (ang + w) * len, cy + std::sin (ang + w) * len);
            ray.closeSubPath();
            juce::ColourGradient rg (juce::Colour (0xffffc98a).withAlpha (0.035f + 0.03f * rnd.nextFloat()), cx, cy,
                                     juce::Colour (0xffffc98a).withAlpha (0.0f), cx + std::cos (ang) * len, cy + std::sin (ang) * len, false);
            g.setGradientFill (rg);
            g.fillPath (ray);
        }

        // a few soft clouds catching the light low in the sky
        for (int i = 0; i < 7; ++i)
        {
            const float x = r.getX() + rnd.nextFloat() * r.getWidth();
            const float y = r.getY() + r.getHeight() * (0.55f + 0.35f * rnd.nextFloat());
            const float w = r.getWidth() * (0.12f + 0.15f * rnd.nextFloat());
            juce::ColourGradient cg (juce::Colour (0xfff0a0a0).withAlpha (0.05f), x, y, juce::Colour (0xfff0a0a0).withAlpha (0.0f), x + w * 0.5f, y, true);
            g.setGradientFill (cg);
            g.fillEllipse (x - w * 0.5f, y - w * 0.09f, w, w * 0.18f);
        }

        // a few stars still out at the top
        for (int i = 0; i < 70; ++i)
        {
            const float x = r.getX() + rnd.nextFloat() * r.getWidth();
            const float y = r.getY() + std::pow (rnd.nextFloat(), 1.8f) * r.getHeight() * 0.45f;
            const float a = (0.05f + 0.25f * rnd.nextFloat()) * (1.0f - (y - r.getY()) / (r.getHeight() * 0.45f));
            g.setColour (juce::Colour (0xfffff4e6).withAlpha (a));
            const float sz = 0.8f + 1.2f * rnd.nextFloat();
            g.fillEllipse (x, y, sz, sz);
        }
    }

    // A dark plum knob with a warm cap, a thin track and a value arc in the knob's colour, and a cream pointer.
    void drawKnob (juce::Graphics& g, juce::Rectangle<float> area, float angle, juce::Colour accent, bool enabled, int, float value)
    {
        const float d = juce::jmin (area.getWidth(), area.getHeight()) - 4.0f;
        const auto c = area.getCentre();
        const float R = d * 0.5f;
        const float alpha = enabled ? 1.0f : 0.4f;
        auto circle = [&c] (float r) { return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c); };
        constexpr float start = juce::MathConstants<float>::pi * 1.2f, end = juce::MathConstants<float>::pi * 2.8f;

        // track + value arc around the knob
        const float rt = R * 0.94f, tw = juce::jmax (2.0f, R * 0.09f);
        juce::Path track;
        track.addCentredArc (c.x, c.y, rt, rt, 0.0f, start, end, true);
        g.setColour (juce::Colour (0xff0c0c1e).withAlpha (0.8f * alpha));
        g.strokePath (track, juce::PathStrokeType (tw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (value >= 0.0f || value < -1.5f)
        {
            const float from = value < -1.5f ? juce::MathConstants<float>::twoPi : start;   // bipolar: from the top
            juce::Path arc;
            arc.addCentredArc (c.x, c.y, rt, rt, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
            if (enabled)
            {
                g.setColour (accent.withAlpha (0.22f));
                g.strokePath (arc, juce::PathStrokeType (tw + 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            g.setColour (accent.withAlpha (alpha));
            g.strokePath (arc, juce::PathStrokeType (tw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // body
        const float rb = R * 0.76f;
        g.setColour (juce::Colours::black.withAlpha (0.55f * alpha));
        g.fillEllipse (circle (rb + 1.0f).translated (0.0f, 2.5f));
        juce::ColourGradient body (juce::Colour (0xff4a3b5e), c.x - rb * 0.5f, c.y - rb * 0.8f, juce::Colour (0xff17142a), c.x + rb * 0.4f, c.y + rb, false);
        body.multiplyOpacity (alpha);
        g.setGradientFill (body);
        g.fillEllipse (circle (rb));
        // fine knurl
        const int ticks = rb > 26.0f ? 48 : 32;
        for (int i = 0; i < ticks; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * static_cast<float> (i) / static_cast<float> (ticks);
            const float sx = std::sin (a), sy = -std::cos (a);
            g.setColour (juce::Colours::white.withAlpha ((0.03f + 0.06f * (0.5f - 0.5f * sy)) * alpha));
            g.drawLine (c.x + sx * rb * 0.86f, c.y + sy * rb * 0.86f, c.x + sx * rb * 0.99f, c.y + sy * rb * 0.99f, 1.0f);
        }
        // warm cap, lit from the sunrise below
        const float rc = rb * 0.78f;
        juce::ColourGradient cap (juce::Colour (0xff302845), c.x, c.y - rc, juce::Colour (0xff4b2f3f), c.x, c.y + rc, false);
        cap.addColour (0.75, accent.darker (1.6f).withSaturation (0.5f));
        cap.multiplyOpacity (alpha);
        g.setGradientFill (cap);
        g.fillEllipse (circle (rc));
        juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.16f * alpha), c.x, c.y - rc,
                                    juce::Colours::white.withAlpha (0.0f), c.x, c.y, false);
        g.setGradientFill (gloss);
        g.fillEllipse (juce::Rectangle<float> (rc * 1.5f, rc * 1.1f).withCentre ({ c.x, c.y - rc * 0.38f }));
        g.setColour (juce::Colours::black.withAlpha (0.5f * alpha));
        g.drawEllipse (circle (rc), 1.0f);

        // pointer
        const float sx = std::sin (angle), sy = -std::cos (angle);
        const float pw = rb > 26.0f ? 3.6f : 2.6f;
        const float r0 = rc * 0.25f, r1 = rb * 0.96f;
        if (enabled)
        {
            g.setColour (accent.withAlpha (0.35f));
            g.drawLine (c.x + sx * r0, c.y + sy * r0, c.x + sx * r1, c.y + sy * r1, pw + 3.0f);
        }
        g.setColour (text.withAlpha (alpha));
        g.drawLine (c.x + sx * r0, c.y + sy * r0, c.x + sx * r1, c.y + sy * r1, pw);
    }

    //==============================================================================
    LookAndFeel::LookAndFeel()
    {
        setColour (juce::ComboBox::backgroundColourId, lcdBg);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::outlineColourId, slateLine);
        setColour (juce::ComboBox::arrowColourId, violet);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1b1c36));
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, violet.withAlpha (0.30f));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::PopupMenu::headerTextColourId, lavender);
        setColour (juce::TextButton::buttonColourId, panel);
        setColour (juce::ComboBox::backgroundColourId, lcdBg);
        setColour (juce::TextButton::buttonOnColourId, violet);
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1a1430));
        setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff1b1c36));
        setColour (juce::TooltipWindow::textColourId, text);
        setColour (juce::TooltipWindow::outlineColourId, violet);
        setColour (juce::Label::textColourId, text);
    }

    void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float startAngle, float endAngle, juce::Slider& s)
    {
        const float angle = startAngle + pos * (endAngle - startAngle);
        drawKnob (g, juce::Rectangle<int> (x, y, w, h).toFloat(), angle,
                  s.findColour (juce::Slider::rotarySliderFillColourId), s.isEnabled(),
                  static_cast<int> (s.getProperties().getWithDefault ("inlaySeed", 0)),
                  static_cast<bool> (s.getProperties().getWithDefault ("bipolar", false)) ? -2.0f : pos);
    }

    void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        const auto accent = b.findColour (juce::TextButton::buttonOnColourId);

        if (on)
        {
            g.setColour (accent.withAlpha (0.25f));   // glow
            g.fillRoundedRectangle (r.expanded (2.0f), 4.0f);
        }
        g.setGradientFill (juce::ColourGradient (on ? accent.brighter (0.1f) : (over ? panel.brighter (0.12f) : panel), 0.0f, r.getY(),
                                                 on ? accent.darker (0.5f) : panelLo, 0.0f, r.getBottom(), false));
        if (down) g.setColour (accent.withAlpha (0.7f));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (on ? accent.brighter (0.3f) : (over ? accent.withAlpha (0.7f) : slateLine));
        g.drawRoundedRectangle (r, 3.0f, 1.0f);
    }

    juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int) { return display (11.0f); }

    void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
    {
        auto r = juce::Rectangle<int> (w, h).toFloat().reduced (0.5f);
        g.setColour (findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (r, 3.0f, 1.0f);

        juce::Path arrow;
        const float ax = static_cast<float> (w) - 16.0f, ay = static_cast<float> (h) * 0.5f;
        arrow.addTriangle (ax - 5.0f, ay - 2.5f, ax + 5.0f, ay - 2.5f, ax, ay + 3.5f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.fillPath (arrow);
    }

    juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox&) { return mono (13.0f); }
    juce::Font LookAndFeel::getPopupMenuFont()                { return mono (14.0f); }

    void LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
    {
        label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }
}
