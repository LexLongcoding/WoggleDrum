// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "Views.h"

// WOGGLE BUG VIEW: the modulation section.
//   left   - the Woggle Bug: clock RATE (or SYNC to the DAW / drum clock at a DIVision), SMOOTH, WOGGLE and BURST,
//            and its five control outputs (STEPPED, SMOOTH, WOGGLE, BURST, CLOCK) as live traces. Its audio-rate
//            outputs are left out on purpose: here it only modulates.
//   right  - LFO 1 and LFO 2: shape, rate or sync + division, phase.
//   bottom - every CV routing in the kit (which pad control listens to which source, and how much).
class WoggleView : public SynthView
{
public:
    explicit WoggleView (UiContext&);

    void paint (juce::Graphics&) override;
    void resized() override;

    void collectLearnTargets (std::vector<LearnTarget>&) override;
    void refreshNotes() override {}
    void flashPad (int) override {}
    void tick() override;

private:
    struct LfoPanel
    {
        std::unique_ptr<ParamChoice> shape, sync, div;
        std::unique_ptr<Knob> rate, phase;
        std::unique_ptr<ModScope> scope;
        juce::Rectangle<int> area;
    };

    Knob& addKnob (const char* id, juce::Colour c, const juce::String& label = {});
    void updateRoutings();

    UiContext& ctx;
    std::vector<std::unique_ptr<Knob>> knobs;
    Knob* rateKnob = nullptr;
    ParamChoice wbSync, wbDiv;
    std::vector<std::unique_ptr<ModScope>> outputs;
    LfoPanel lfos[2];
    juce::Rectangle<int> wbArea, routeArea, circleArea;
    juce::StringArray routings;
    float clockLed = 0.0f;
    int tickCount = 0;
};
