// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/Theme.h"
#include "UI/Views.h"
#include "UI/SeqView.h"
#include "UI/WoggleView.h"

// LCD in the header: shows the current patch ("PATCH 03 // RUST BELT *"),
// temporarily replaced by messages (knob values, MIDI learn). Click for the patch menu.
class LcdDisplay : public juce::Component
{
public:
    void setPatchText (const juce::String& t);
    // holdMs < 0: keep until the next message or clearMessage()
    void showMessage (const juce::String& t, juce::Colour c, int holdMs = 2500);
    void clearMessage();
    void tick();                                   // expires messages
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }

    std::function<void()> onClick;

private:
    juce::String patchText, message;
    juce::Colour messageColour { Theme::lavender };
    juce::uint32 messageUntil = 0;
    bool persistent = false;
    bool showingMessage() const;
};

//==============================================================================
class SynthEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit SynthEditor (SynthProcessor&);
    ~SynthEditor() override;

    void resized() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    bool keyPressed (const juce::KeyPress&) override;

    // for tests / screenshots
    void showView (int view);
    void setLearnMode (bool on);
    void selectPad (int pad) { padView.selectPad (pad); }
    void tickView() { currentView()->tick(); }   // tests: the timer only ticks views while the window is on screen
    double paintedMs = 0.0;     // total time spent painting (tests)
    int paintedFrames = 0;

private:
    // Everything is laid out on a fixed 1440x900 design canvas, scaled to the window.
    class Canvas : public juce::Component
    {
    public:
        void paint (juce::Graphics&) override;
    private:
        juce::Image background;
        float backgroundScale = 0.0f;
    };

    void timerCallback() override;
    void padClicked (int pad);
    void armKnobLearn (int param);
    void setLcd (const juce::String& t, juce::Colour c = Theme::lavender)
    {
        lcd.showMessage (t, c, ctx.learnMode && c == Theme::learn ? -1 : 2500);
    }
    void showPatchMenu();
    void saveAsDialog();
    void saveTo (const juce::String& name);
    void confirmDelete();
    void updatePatchText();
    SynthView* currentView();

    SynthProcessor& synth;   // (AudioProcessorEditor already has a 'processor' member)
    Theme::FontKeeper fonts;
    Theme::KnobArtKeeper knobArt;   // knob images: freed with the editor, never at library unload
    Theme::LookAndFeel lnf;
    UiContext ctx;

    Canvas canvas;
    juce::TextButton rackViewButton { "RACK VIEW" }, padViewButton { "PAD VIEW" }, seqViewButton { "SEQ VIEW" },
                     woggleViewButton { "WOGGLE BUG" };
    juce::ComboBox layoutBox;
    juce::TextButton learnButton { "MIDI LEARN" };
    LcdDisplay lcd;
    std::unique_ptr<Knob> outputKnob;   // the one global control: output level
    LevelMeter meterL, meterR;
    juce::ArrowButton prevPatch { "prev", 0.5f, Theme::lavender }, nextPatch { "next", 0.0f, Theme::lavender };

    RackView machineView;
    PadView padView;
    SeqView seqView;
    WoggleView woggleView;
    LearnOverlay overlay;
    juce::TooltipWindow tooltips { this, 700 };   // full parameter names on hover

    std::array<int, PadMap::numPads> seenHits {};
    int seenLearnCount = 0, seenCcLearnCount = 0, tickCount = 0;
    juce::MemoryBlock lastAutosave;   // Standalone autosave
    juce::String shownPatch;          // patch whose voices the views name
    void adaptFrameRate();
    double frameStart = 0.0, frameMs = 0.0;   // the last frames' paint time (ms, smoothed)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthEditor)
};
