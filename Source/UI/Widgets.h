// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"
#include <functional>
#include <memory>
#include <vector>

// Shared by every widget: the processor plus callbacks into the editor.
struct UiContext
{
    explicit UiContext (SynthProcessor& p) : proc (p) {}

    SynthProcessor& proc;
    bool learnMode = false;
    std::function<void (const juce::String&, juce::Colour)> setLcd;
    std::function<void (int pad)> padClicked;        // audition, or arm pad learn in learn mode
    std::function<void (int param)> armKnobLearn;    // from a knob's right-click menu
    std::function<void (int pad)> engineChanged;     // a pad was given another engine (views rebuild)
};

// Something MIDI learn can be pointed at: a pad (note) or a parameter (CC).
struct LearnTarget
{
    juce::Component* comp = nullptr;
    int pad = -1;
    int param = -1;
};

juce::String groupTitleFor (const juce::String& paramId);
juce::String padNoteText (const NoteMap&, int pad, bool withName);
juce::String noteName (int note);   // "C1 (36)" style, middle C = C3
juce::String padTitle (int pad);    // "LOW FLOOR TOM"

// The engine menu for a pad: the three modules as sections. Assigns, auditions, then calls back.
void showEngineMenu (UiContext&, int pad, juce::Component* target, std::function<void()> afterChange = {});
// Adds "Engine" submenus to a pad's right-click menu (item ids engineBase + index).
constexpr int engineMenuBase = 5000;
void addEngineItems (juce::PopupMenu&, int currentEngine);
void applyEngineChoice (UiContext&, int pad, int engine);

// TRIG: a pad's own gate source (Woggle Bug CLOCK / BURST, LFO 1 / 2). Items for a pad's right-click menu
// (ids triggerMenuBase + Mod::Trigger), the colour of a source, and assigning one (with an LCD message).
constexpr int triggerMenuBase = 6000;
void addTriggerItems (juce::PopupMenu&, int currentTrigger);
void applyTriggerChoice (UiContext&, int pad, int trigger);
juce::Colour triggerColour (int trigger);

// The voice-preset menu for a pad: save the pad's voice, your voices, the factory voices by drum type.
void showVoiceMenu (UiContext&, int pad, juce::Component* target, std::function<void()> afterChange = {});

//==============================================================================
// A parameter knob with its label underneath. Right-click: MIDI CC learn, CV source and depth.
// With a CV row (pad view), the knob also shows its CV: a chip with the source (click to choose) and a small
// depth knob, and a dot on the knob's ring where the modulation has taken the value.
class Knob : public juce::Component
{
public:
    Knob (UiContext&, int paramIndex, juce::Colour accent, juce::String labelOverride = {},
          juce::String subLabel = {}, bool cvRow = false);
    ~Knob() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;   // via listener on the slider; the CV chip
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    int getParamIndex() const { return paramIndex; }
    void tick();          // modulation dot / CV chip follow the audio (cheap; repaints only on change)
    void setLarge (bool l) { large = l; resized(); }

private:
    void reportValue();
    void showCvMenu();
    juce::Rectangle<int> chipArea() const;
    int cvSource() const;

    UiContext& ctx;
    const int paramIndex;
    const juce::Colour accent;
    juce::String label, sub, title;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    // CV
    const bool hasCvRow;
    int cvSourceIx = -1, cvDepthIx = -1, pad = -1, slot = -1;
    juce::Slider depth;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> depthAttachment;
    float modShown = -1.0f;
    int sourceShown = -1;
    bool chipHover = false, large = false;
};

// Same look, no parameter.
class PlaceholderKnob : public juce::Component
{
public:
    PlaceholderKnob (juce::String labelText, float angleDegrees, bool large = false);
    void paint (juce::Graphics&) override;

private:
    juce::String label;
    float angle;
    bool isLarge;
};

//==============================================================================
// Base for anything that triggers a pad: click to audition (or arm learn), right-click for its engine and MIDI
// notes, flashes when the pad is hit.
class PadControl : public juce::Component
{
public:
    PadControl (UiContext&, int pad, bool implemented);

    void mouseDown (const juce::MouseEvent&) override;
    void setNoteText (const juce::String&);
    void flash()       { flashLevel = 1.0f; repaint(); }
    void decayFlash();
    int  getPad() const { return pad; }

protected:
    UiContext& ctx;
    const int pad;
    const bool implemented;
    juce::String noteText;
    float flashLevel = 0.0f;
    int shownTrigger = 0;
    void drawTriggerTag (juce::Graphics&, juce::Rectangle<int> area, juce::Justification) const;
};

// The trigger button at the bottom of a rack-view voice strip.
class StripPad : public PadControl
{
public:
    StripPad (UiContext&, int pad, bool implemented, bool percStyle);
    void paint (juce::Graphics&) override;

private:
    const bool perc;
};

// A large square tile in the 4x4 pad view: name, engine, note, velocity, level meter.
class PadTile : public PadControl
{
public:
    PadTile (UiContext&, int pad, bool implemented, juce::Colour rowColour);
    void paint (juce::Graphics&) override;
    void setSelected (bool s) { if (s != selected) { selected = s; repaint(); } }
    void updateMeter();   // level meter along the tile's bottom edge (and the engine name, if it changed)

private:
    bool selected = false;
    float meter = 0.0f;
    int shownEngine = -1;
};

//==============================================================================
// One voice column of the rack view: pad name, engine (click to change), the engine's main knobs, trigger pad.
class VoiceStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    VoiceStrip (UiContext&, int pad);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    StripPad& getPad() { return *padButton; }
    void collectLearnTargets (std::vector<LearnTarget>&);
    void tick();                    // rebuilds the knobs when the pad's engine changes

    static constexpr int titleHeight = 40, padHeight = 34;

private:
    void build();
    juce::Rectangle<int> engineArea() const;
    juce::Rectangle<int> titleArea() const;
    UiContext& ctx;
    const int padIndex;
    int engine = -1;
    bool hover = false, titleHover = false;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::unique_ptr<StripPad> padButton;
};

// A latching button bound to a Toggle parameter (TUBE / COMP / PROTECT ...).
class ParamToggle : public juce::TextButton
{
public:
    ParamToggle (UiContext&, const char* paramId, const juce::String& label, juce::Colour accent);
    int getParamIndex() const { return paramIndex; }
private:
    int paramIndex;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

// A drop-down bound to a choice parameter (sync mode, division, LFO shape ...).
class ParamChoice : public juce::ComboBox
{
public:
    ParamChoice (UiContext&, const char* paramId);
    int getParamIndex() const { return paramIndex; }
private:
    int paramIndex;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

class LevelMeter : public juce::Component
{
public:
    void setLevel (float linearPeak);
    void paint (juce::Graphics&) override;

private:
    float level = 0.0f;
};

// A live trace of one modulation source (Woggle Bug output or LFO).
class ModScope : public juce::Component
{
public:
    ModScope (UiContext&, int source, bool showName = true);
    void paint (juce::Graphics&) override;
    void tick() { repaint(); }
private:
    UiContext& ctx;
    const int source;
    const bool showName;
};

// draws a glass panel with a coloured top edge and a title (used by the views)
void drawPanel (juce::Graphics&, juce::Rectangle<float> area, juce::Colour accent, const juce::String& title = {});
