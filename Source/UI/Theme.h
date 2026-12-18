// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>

// Look of the editor: a sunrise. Deep twilight indigo at the top of the window warms through plum and dusky rose
// to an ember glow low in the middle, where the sun is coming up. Panels are dark, slightly see-through glass;
// gold marks what is on / selected, coral the accents, peach the highlights. Each module has its own colour:
// Braids coral, Plaits gold, Peaks morning-sky blue. Kept soft - nothing glaring.
namespace Theme
{
    const juce::Colour bg       { 0xff12142c };   // night indigo
    const juce::Colour panel    { 0xe8262849 };   // glass panel (top)
    const juce::Colour panelLo  { 0xee17182f };   // glass panel (bottom)
    const juce::Colour slateLine{ 0xff40416a };
    const juce::Colour text     { 0xfff4eadb };   // warm cream
    const juce::Colour dim      { 0xff9d95ad };
    const juce::Colour violet   { 0xfff0a957 };   // (name kept from the original theme) gold: on / selected
    const juce::Colour magenta  { 0xfff26a8d };   // rose: accents, record, warnings
    const juce::Colour lavender { 0xffffd3a8 };   // peach: highlights, LCD
    const juce::Colour orchid   { 0xffe592a2 };   // rose
    const juce::Colour amber    { 0xffffb050 };   // tube heater glow
    const juce::Colour lcdBg    { 0xff0e0f24 };
    const juce::Colour learn    { 0xff8fd8ff };   // MIDI learn highlight (sky)

    // the three modules
    const juce::Colour braids   { 0xffef8a62 };
    const juce::Colour plaits   { 0xfff2c25c };
    const juce::Colour peaks    { 0xff8fb8e8 };
    const juce::Colour woggle   { 0xff9ad0c2 };   // the Woggle Bug and its CV (sea-glass green)

    juce::Colour familyColour (int family);
    juce::Colour sourceColour (int modSource);

    // Fixed design canvas; the editor scales it to the window size.
    constexpr int designWidth  = 1440;
    constexpr int designHeight = 900;

    struct Typefaces
    {
        Typefaces();   // loads the embedded fonts (Theme.cpp)
        juce::Typeface::Ptr bold, black, mono;
    };
    // Hold one of these (the editor does) to keep the embedded fonts loaded.
    using FontKeeper = juce::SharedResourcePointer<Typefaces>;

    // The abalone shell and each knob's cached close-up. Shared and reference-counted, held by the editor
    // (KnobArtKeeper), so it is freed with the last editor - while JUCE is still running.
    struct KnobArt
    {
        juce::Image shell;
        std::map<std::pair<int, int>, juce::Image> inlays;
    };
    using KnobArtKeeper = juce::SharedResourcePointer<KnobArt>;

    juce::Font display (float height, bool black = false);   // titles (Orbitron-derived)
    juce::Font mono (float height);                           // labels, LCD (Share Tech Mono)

    // Knob body. Used by the LookAndFeel and by placeholder knobs. `value` 0-1 draws the value arc.
    void drawKnob (juce::Graphics&, juce::Rectangle<float> area, float angleRadians,
                   juce::Colour accent, bool enabled, int inlaySeed = 0, float value = -1.0f);

    // the sunrise backdrop for the whole design canvas
    void paintSunrise (juce::Graphics&, juce::Rectangle<float> area);

    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                               float startAngle, float endAngle, juce::Slider&) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
        juce::Font getTextButtonFont (juce::TextButton&, int) override;
        void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override;
        juce::Font getPopupMenuFont() override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    };
}
