// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "Widgets.h"

// Common interface for the switchable editor views.
class SynthView : public juce::Component
{
public:
    virtual void collectLearnTargets (std::vector<LearnTarget>&) = 0;
    virtual void refreshNotes() = 0;      // pad note labels from the NoteMap
    virtual void flashPad (int pad) = 0;
    virtual void tick() {}                 // ~30 Hz: decay flashes, meters, tube glow
};

//==============================================================================
// RACK VIEW (the DECU6000 rack layout): all sixteen voices as strips, pads 1-8 on top and 9-16 below, each with
// its engine (click to change) and the engine's main knobs. Every knob takes CV from its right-click menu.
class RackView : public SynthView
{
public:
    explicit RackView (UiContext&);

    void paint (juce::Graphics&) override;
    void resized() override;

    void collectLearnTargets (std::vector<LearnTarget>&) override;
    void refreshNotes() override;
    void flashPad (int pad) override;
    void tick() override;

private:
    UiContext& ctx;
    std::vector<std::unique_ptr<VoiceStrip>> strips;
    int secondRowY = 0;
};

//==============================================================================
// PAD VIEW: the 4x4 grid like Groove Agent's pads. Click a pad to hear it and edit it: its engine and ALL of
// that module's controls appear on the right, each with its CV input (source chip + depth). Right-click a pad
// (or use the engine box) to give it another engine. Under the grid, the modulation sources live.
class PadView : public SynthView
{
public:
    explicit PadView (UiContext&);

    void paint (juce::Graphics&) override;
    void resized() override;

    void collectLearnTargets (std::vector<LearnTarget>&) override;
    void refreshNotes() override;
    void flashPad (int pad) override;
    void tick() override;

    void selectPad (int pad);
    int  getSelectedPad() const { return selected; }
    void rebuild();                  // the selected pad's engine changed

private:
    void layoutVoiceKnobs();

    UiContext& ctx;
    std::vector<std::unique_ptr<PadTile>> tiles;
    std::vector<std::unique_ptr<Knob>> voiceKnobs;
    std::vector<std::unique_ptr<ModScope>> scopes;
    juce::ComboBox engineBox;
    juce::TextButton voiceButton { "VOICE PRESETS" };
    std::unique_ptr<ParamChoice> trigBox;   // TRIG: the selected pad's own gate source
    void colourTrigBox();
    juce::Rectangle<int> trigLabelArea() const;
    int shownTrigger = -1;
    juce::String shownVoice;
    juce::Rectangle<int> voiceArea, modArea;
    int selected = 0, shownEngine = -1;
};

//==============================================================================
// Shown over the active view in MIDI LEARN mode. Outlines every pad and knob
// with its current note / CC; click one to arm it, right-click to clear it.
class LearnOverlay : public juce::Component
{
public:
    LearnOverlay (UiContext&, std::function<SynthView*()> currentView);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    std::function<void (const LearnTarget&)> onArmed;    // for LCD messages
    std::function<void()> onCancelled;

private:
    std::vector<std::pair<LearnTarget, juce::Rectangle<int>>> targetsWithBounds();

    UiContext& ctx;
    std::function<SynthView*()> view;
};
