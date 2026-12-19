// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Widgets.h"
#include "../PatchManager.h"

using namespace Theme;

juce::String groupTitleFor (const juce::String& paramId)
{
    const auto prefix = paramId.upToFirstOccurrenceOf ("_", false, false);
    for (const auto& g : Params::groups())
        if (prefix == g.prefix)
            return g.title;
    return prefix.toUpperCase();
}

juce::String noteName (int note)
{
    return juce::MidiMessage::getMidiNoteName (note, true, true, 3) + " (" + juce::String (note) + ")";
}

juce::String padTitle (int pad)
{
    return juce::String (PadMap::names[static_cast<size_t> (juce::jlimit (0, PadMap::numPads - 1, pad))]).toUpperCase();
}

juce::String padNoteText (const NoteMap& map, int pad, bool withName)
{
    const auto n = map.notesForPad (pad);
    if (n.count == 0)
        return "--";
    // the pad's own grid note (36 + pad) when it still plays this pad, else its lowest note
    const int home = PadMap::firstNote + pad;
    const int shown = map.padForNote (home) == pad ? home : n.firstNote;
    juce::String t (shown);
    if (withName)
        t << "  " << juce::MidiMessage::getMidiNoteName (shown, true, true, 3);
    if (n.count > 1)
        t << " +" << (n.count - 1);
    return t;
}

void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour accent, const juce::String& title)
{
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 6.0f);
    g.setGradientFill (juce::ColourGradient (panel, 0.0f, r.getY(), panelLo, 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (accent.withAlpha (0.22f));
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    juce::ColourGradient edge (accent, r.getX(), 0.0f, accent.withAlpha (0.15f), r.getRight(), 0.0f, false);
    g.setGradientFill (edge);
    juce::Path top;
    top.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), 3.0f, 3.0f, 3.0f, true, true, false, false);
    g.fillPath (top);
    if (title.isNotEmpty())
    {
        g.setColour (accent);
        g.setFont (display (12.0f));
        g.drawText (title, r.toNearestInt().reduced (14, 0).withTrimmedTop (12).withHeight (16), juce::Justification::centredLeft);
    }
}

//==============================================================================
void addEngineItems (juce::PopupMenu& m, int current)
{
    for (auto fam : { Engines::Family::Braids, Engines::Family::Plaits, Engines::Family::Peaks })
    {
        m.addSectionHeader (Engines::familyName (fam));
        for (int i = 0; i < Engines::numEngines; ++i)
        {
            const auto& info = Engines::all[static_cast<size_t> (i)];
            if (info.family == fam)
                m.addItem (engineMenuBase + i, info.shortName, true, i == current);
        }
    }
}

void applyEngineChoice (UiContext& ctx, int pad, int engine)
{
    ctx.proc.setPadEngine (pad, engine);
    if (ctx.setLcd)
        ctx.setLcd (padTitle (pad) + " <- " + Engines::get (engine).name, familyColour (static_cast<int> (Engines::get (engine).family)));
    ctx.proc.auditionPad (pad);
    if (ctx.engineChanged) ctx.engineChanged (pad);
}

void addTriggerItems (juce::PopupMenu& m, int current)
{
    for (int t = 0; t < Mod::numTriggers; ++t)
        m.addItem (triggerMenuBase + t, t == 0 ? juce::String ("OFF  (sequencer / MIDI only)") : juce::String (Mod::triggerNames[t]), true, t == current);
}

juce::Colour triggerColour (int trigger)
{
    switch (trigger)
    {
        case Mod::TrigClock: return sourceColour (Mod::Clock);
        case Mod::TrigBurst: return sourceColour (Mod::Burst);
        case Mod::TrigLfo1:  return sourceColour (Mod::Lfo1);
        case Mod::TrigLfo2:  return sourceColour (Mod::Lfo2);
        default:             return dim;
    }
}

void applyTriggerChoice (UiContext& ctx, int pad, int trigger)
{
    ctx.proc.setPadTrigger (pad, trigger);
    if (ctx.setLcd)
        ctx.setLcd (padTitle (pad) + (trigger > 0 ? " TRIG <- " + juce::String (Mod::triggerNames[trigger]) : juce::String (" TRIG OFF")),
                    triggerColour (trigger));
}

void showEngineMenu (UiContext& ctx, int pad, juce::Component* target, std::function<void()> after)
{
    juce::PopupMenu m;
    m.addSectionHeader (padTitle (pad) + "  //  ENGINE");
    addEngineItems (m, ctx.proc.getPadEngine (pad));
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target),
                     [&ctx, pad, after = std::move (after)] (int r)
                     {
                         if (r < engineMenuBase) return;
                         applyEngineChoice (ctx, pad, r - engineMenuBase);
                         if (after) after();
                     });
}

//==============================================================================
namespace
{
    void saveVoiceDialog (UiContext& ctx, int pad, std::function<void()> after)
    {
        auto* w = new juce::AlertWindow ("SAVE VOICE", "Name for this " + padTitle (pad) + " voice:", juce::MessageBoxIconType::NoIcon);
        const auto current = ctx.proc.voicePresetName[static_cast<size_t> (pad)];
        w->addTextEditor ("name", current.isNotEmpty() && ! current.contains ("//") ? current : "MY " + padTitle (pad));
        w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([&ctx, pad, w, after] (int result)
        {
            if (result != 1) return;
            const auto name = PatchManager::sanitiseName (w->getTextEditorContents ("name"));
            if (name.isEmpty()) { if (ctx.setLcd) ctx.setLcd ("THE NAME CAN'T BE EMPTY", magenta); return; }
            auto save = [&ctx, pad, name, after]
            {
                const bool ok = ctx.proc.saveUserVoice (pad, name);
                if (ctx.setLcd) ctx.setLcd (ok ? "VOICE SAVED: " + name : juce::String ("COULDN'T SAVE - CHECK THE VOICE FOLDER"), ok ? violet : magenta);
                if (after) after();
            };
            if (SynthProcessor::userVoiceExists (name))
                juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon)
                                                  .withTitle ("REPLACE VOICE?").withMessage ("A voice called \"" + name + "\" already exists. Replace it?")
                                                  .withButton ("REPLACE").withButton ("CANCEL"),
                                              [save] (int r) { if (r == 1) save(); });
            else
                save();
        }), true);
    }
}

void showVoiceMenu (UiContext& ctx, int pad, juce::Component* target, std::function<void()> after)
{
    enum { saveId = 1, folderId = 2, userBase = 100, deleteBase = 3000, factoryBase = 10000 };
    const auto current = ctx.proc.voicePresetName[static_cast<size_t> (pad)];
    const auto users = SynthProcessor::listUserVoices();
    const auto& factory = VoicePresets::factory();

    juce::PopupMenu m;
    m.addSectionHeader (padTitle (pad) + "  //  VOICE PRESETS");
    m.addItem (saveId, "Save this voice as...");
    m.addSeparator();
    m.addSectionHeader ("YOUR VOICES");
    if (users.empty())
        m.addItem (-1, "(none yet - use Save this voice as...)", false);
    for (int i = 0; i < static_cast<int> (users.size()); ++i)
        m.addItem (userBase + i, users[static_cast<size_t> (i)].name, true, users[static_cast<size_t> (i)].name == current);
    m.addSectionHeader ("FACTORY VOICES");
    const juce::String home (VoicePresets::categoryForPad (pad));
    for (const char* cat : VoicePresets::categories)
    {
        juce::PopupMenu sub;
        bool any = false;
        for (int i = 0; i < static_cast<int> (factory.size()); ++i)
            if (factory[static_cast<size_t> (i)].category == cat)
            {
                const juce::String n (factory[static_cast<size_t> (i)].name);
                const auto& e = Engines::get (Engines::indexOf (factory[static_cast<size_t> (i)].voice.engine.c_str()));
                sub.addItem (factoryBase + i, n + "   (" + Engines::familyName (e.family) + " " + e.shortName + ")", true, n == current);
                any = true;
            }
        if (any) m.addSubMenu (juce::String (cat) + (home == cat ? "  *" : ""), sub);
    }
    m.addSeparator();
    if (! users.empty())
    {
        juce::PopupMenu del;
        for (int i = 0; i < static_cast<int> (users.size()); ++i)
            del.addItem (deleteBase + i, users[static_cast<size_t> (i)].name);
        m.addSubMenu ("Delete one of your voices", del);
    }
    m.addItem (folderId, "Open voice folder");

    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target),
                     [&ctx, pad, users, after] (int r)
                     {
                         if (r <= 0) return;
                         if (r == saveId) { saveVoiceDialog (ctx, pad, after); return; }
                         if (r == folderId)
                         {
                             const auto folder = SynthProcessor::getVoiceFolder();
                             folder.createDirectory();
                             folder.startAsProcess();
                             return;
                         }
                         if (r >= factoryBase)
                         {
                             const auto& pr = VoicePresets::factory()[static_cast<size_t> (r - factoryBase)];
                             ctx.proc.applyVoice (pad, pr.voice, pr.name);
                             if (ctx.setLcd) ctx.setLcd (padTitle (pad) + " <- " + juce::String (pr.name), ctx.proc.padColour (pad));
                         }
                         else if (r >= deleteBase)
                         {
                             const auto f = users[static_cast<size_t> (r - deleteBase)];
                             juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::WarningIcon)
                                                               .withTitle ("DELETE VOICE?").withMessage ("Delete your voice \"" + f.name + "\"?")
                                                               .withButton ("DELETE").withButton ("CANCEL"),
                                                           [&ctx, f] (int ok) { if (ok == 1 && f.file.deleteFile() && ctx.setLcd) ctx.setLcd ("DELETED: " + f.name, violet); });
                             return;
                         }
                         else if (r >= userBase)
                         {
                             const auto& f = users[static_cast<size_t> (r - userBase)];
                             if (! ctx.proc.loadUserVoice (pad, f.file))
                             {
                                 if (ctx.setLcd) ctx.setLcd ("COULDN'T READ THAT VOICE FILE", magenta);
                                 return;
                             }
                             if (ctx.setLcd) ctx.setLcd (padTitle (pad) + " <- " + f.name, ctx.proc.padColour (pad));
                         }
                         ctx.proc.auditionPad (pad);
                         if (ctx.engineChanged) ctx.engineChanged (pad);
                         if (after) after();
                     });
}

//==============================================================================
namespace
{
    bool isBipolar (Params::Unit u) { return u == Params::Unit::Bipolar || u == Params::Unit::Pan || u == Params::Unit::Depth; }
    constexpr int cvRowHeight = 22;
}

Knob::Knob (UiContext& c, int index, juce::Colour acc, juce::String labelOverride, juce::String subLabel, bool cvRow)
    : ctx (c), paramIndex (index), accent (acc), hasCvRow (cvRow)
{
    const auto& spec = Params::specs[static_cast<size_t> (index)];
    label = labelOverride.isNotEmpty() ? labelOverride : juce::String (spec.knob);
    sub = subLabel;
    title = groupTitleFor (spec.id);

    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setTooltip (spec.name);
    slider.getProperties().set ("inlaySeed", index + 1);
    slider.getProperties().set ("bipolar", isBipolar (spec.unit));
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ctx.proc.apvts, spec.id, slider);
    slider.setDoubleClickReturnValue (true, spec.def);
    slider.onDragStart   = [this] { reportValue(); };
    slider.onValueChange = [this] { if (slider.isMouseButtonDown()) reportValue(); };
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);

    if (spec.pad >= 0 && spec.slot >= 0 && spec.cvOf < 0)
    {
        pad = spec.pad;
        slot = spec.slot;
        cvSourceIx = Params::cvSourceIndex (pad, slot);
        cvDepthIx = Params::cvDepthIndex (pad, slot);
    }
    if (hasCvRow && cvDepthIx >= 0)
    {
        const auto& ds = Params::specs[static_cast<size_t> (cvDepthIx)];
        depth.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        depth.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        depth.setColour (juce::Slider::rotarySliderFillColourId, woggle);
        depth.getProperties().set ("bipolar", true);
        depth.setTooltip (ds.name);
        depthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ctx.proc.apvts, ds.id, depth);
        depth.setDoubleClickReturnValue (true, ds.def);
        depth.onValueChange = [this]
        {
            if (depth.isMouseButtonDown() && ctx.setLcd)
                if (auto* p = ctx.proc.apvts.getParameter (Params::specs[static_cast<size_t> (cvDepthIx)].id))
                    ctx.setLcd (title + " " + label + "  CV DEPTH " + p->getCurrentValueAsText(), woggle);
        };
        addAndMakeVisible (depth);
    }
    setRepaintsOnMouseActivity (false);
}

Knob::~Knob()
{
    slider.removeMouseListener (this);
}

int Knob::cvSource() const
{
    return cvSourceIx >= 0 ? juce::roundToInt (ctx.proc.apvts.getRawParameterValue (Params::specs[static_cast<size_t> (cvSourceIx)].id)->load()) : 0;
}

void Knob::reportValue()
{
    if (ctx.setLcd == nullptr) return;
    if (auto* p = ctx.proc.apvts.getParameter (Params::specs[static_cast<size_t> (paramIndex)].id))
        ctx.setLcd (title + " " + label + "  " + p->getCurrentValueAsText(), Theme::lavender);
}

void Knob::showCvMenu()
{
    if (cvSourceIx < 0) return;
    juce::PopupMenu m;
    m.addSectionHeader (title + " " + label + "  //  CV IN");
    const int current = cvSource();
    for (int s = 0; s < Mod::numSources; ++s)
        m.addItem (100 + s, s == 0 ? juce::String ("NONE") : juce::String (Mod::sourceNames[s]), true, s == current);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                     [safe = juce::Component::SafePointer<Knob> (this)] (int r)
                     {
                         if (safe == nullptr || r < 100) return;
                         if (auto* p = safe->ctx.proc.apvts.getParameter (Params::specs[static_cast<size_t> (safe->cvSourceIx)].id))
                         {
                             p->beginChangeGesture();
                             p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (r - 100)));
                             p->endChangeGesture();
                         }
                         if (safe->ctx.setLcd)
                             safe->ctx.setLcd (safe->title + " " + safe->label + "  CV <- " + (r == 100 ? juce::String ("NONE") : juce::String (Mod::sourceNames[r - 100])),
                                               sourceColour (r - 100));
                         safe->tick();
                         safe->repaint();
                     });
}

void Knob::mouseDown (const juce::MouseEvent& e)
{
    if (e.eventComponent == this && hasCvRow && chipArea().contains (e.getPosition()))
    {
        showCvMenu();
        return;
    }
    if (! e.mods.isPopupMenu())
        return;

    const int cc = ctx.proc.ccForParam (paramIndex);
    juce::PopupMenu m;
    m.addSectionHeader (Params::specs[static_cast<size_t> (paramIndex)].name);
    m.addItem (1, "Learn MIDI CC...");
    m.addItem (2, cc >= 0 ? "Clear MIDI CC (CC " + juce::String (cc) + ")" : juce::String ("Clear MIDI CC"), cc >= 0);
    m.addItem (3, "Reset to default");
    if (cvSourceIx >= 0)
    {
        juce::PopupMenu src, dep;
        const int current = cvSource();
        for (int s = 0; s < Mod::numSources; ++s)
            src.addItem (100 + s, s == 0 ? juce::String ("NONE") : juce::String (Mod::sourceNames[s]), true, s == current);
        const float d = ctx.proc.apvts.getRawParameterValue (Params::specs[static_cast<size_t> (cvDepthIx)].id)->load();
        for (int k = 0; k < 9; ++k)
        {
            const float v = -1.0f + 0.25f * static_cast<float> (k);
            dep.addItem (200 + k, (v > 0.0f ? "+" : "") + juce::String (juce::roundToInt (v * 100.0f)) + "%", true, std::abs (v - d) < 0.01f);
        }
        m.addSeparator();
        m.addSubMenu ("CV source", src);
        m.addSubMenu ("CV depth", dep);
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&slider),
                     [safe = juce::Component::SafePointer<Knob> (this)] (int r)
                     {
                         if (safe == nullptr) return;
                         auto set = [&safe] (int ix, float v)
                         {
                             if (auto* p = safe->ctx.proc.apvts.getParameter (Params::specs[static_cast<size_t> (ix)].id))
                             {
                                 p->beginChangeGesture();
                                 p->setValueNotifyingHost (p->convertTo0to1 (v));
                                 p->endChangeGesture();
                             }
                         };
                         if (r == 1 && safe->ctx.armKnobLearn) safe->ctx.armKnobLearn (safe->paramIndex);
                         if (r == 2) safe->ctx.proc.clearCcForParam (safe->paramIndex);
                         if (r == 3) safe->slider.setValue (Params::specs[static_cast<size_t> (safe->paramIndex)].def, juce::sendNotificationSync);
                         if (r >= 100 && r < 100 + Mod::numSources) set (safe->cvSourceIx, static_cast<float> (r - 100));
                         if (r >= 200 && r < 209) set (safe->cvDepthIx, -1.0f + 0.25f * static_cast<float> (r - 200));
                         safe->tick();
                         safe->repaint();
                     });
}

void Knob::mouseMove (const juce::MouseEvent& e)
{
    if (e.eventComponent != this || ! hasCvRow) return;
    const bool h = chipArea().contains (e.getPosition());
    if (h != chipHover) { chipHover = h; setMouseCursor (h ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); repaint (chipArea()); }
}

void Knob::mouseExit (const juce::MouseEvent&)
{
    if (chipHover) { chipHover = false; repaint(); }
}

namespace
{
    int knobLabelHeight (int w, int h) { return h > 100 && w > 90 ? 18 : 13; }
}

juce::Rectangle<int> Knob::chipArea() const
{
    if (! hasCvRow || cvSourceIx < 0) return {};
    auto row = getLocalBounds().removeFromBottom (cvRowHeight).reduced (4, 1);
    return row.withTrimmedRight (cvRowHeight + 2);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    if (hasCvRow && cvSourceIx >= 0)
    {
        auto row = r.removeFromBottom (cvRowHeight);
        depth.setBounds (row.removeFromRight (cvRowHeight + 2).withTrimmedRight (2));
        r.removeFromBottom (2);
    }
    r.removeFromBottom (knobLabelHeight (getWidth(), getHeight()) + (sub.isNotEmpty() ? 11 : 0));
    if (getHeight() > 100) r.reduce (0, 4);
    const int size = juce::jmin (r.getWidth(), r.getHeight(), large ? 120 : 1000);
    slider.setBounds (r.withSizeKeepingCentre (size, size));
}

void Knob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    juce::Rectangle<int> row;
    if (hasCvRow && cvSourceIx >= 0)
    {
        row = r.removeFromBottom (cvRowHeight);
        r.removeFromBottom (2);
    }
    if (sub.isNotEmpty())
    {
        g.setColour (dim.withAlpha (0.8f));
        g.setFont (mono (9.5f));
        g.drawFittedText (sub, r.removeFromBottom (11), juce::Justification::centred, 1, 0.6f);
    }
    g.setColour (text);
    const int lh = knobLabelHeight (getWidth(), getHeight());
    g.setFont (mono (lh > 14 ? 13.5f : 10.0f));
    g.drawFittedText (label, r.removeFromBottom (lh), juce::Justification::centred, 1, 0.55f);

    if (! row.isEmpty())
    {
        const int src = cvSource();
        auto chip = chipArea().toFloat();
        const auto col = sourceColour (src);
        g.setColour (src > 0 ? col.withAlpha (chipHover ? 0.35f : 0.22f) : panelLo.withAlpha (chipHover ? 1.0f : 0.7f));
        g.fillRoundedRectangle (chip, 4.0f);
        g.setColour (src > 0 ? col : (chipHover ? lavender : slateLine));
        g.drawRoundedRectangle (chip.reduced (0.5f), 4.0f, 1.0f);
        g.setFont (mono (10.0f));
        g.setColour (src > 0 ? col.brighter (0.3f) : dim);
        g.drawFittedText (src > 0 ? juce::String ("CV ") + Mod::sourceShort[src] : juce::String ("CV --"),
                          chip.toNearestInt().reduced (4, 0), juce::Justification::centred, 1, 0.7f);
        depth.setAlpha (src > 0 ? 1.0f : 0.35f);
    }
}

void Knob::paintOverChildren (juce::Graphics& g)
{
    // where the CV has taken the value: a dot on the knob's ring, joined to the knob's own value
    if (modShown < 0.0f || cvSourceIx < 0) return;
    const auto b = slider.getBounds().toFloat();
    const float d = juce::jmin (b.getWidth(), b.getHeight()) - 4.0f;
    const float rt = d * 0.5f * 0.94f;
    const auto c = b.getCentre();
    constexpr float start = juce::MathConstants<float>::pi * 1.2f, end = juce::MathConstants<float>::pi * 2.8f;
    const auto* p = ctx.proc.apvts.getParameter (Params::specs[static_cast<size_t> (paramIndex)].id);
    const float base = p != nullptr ? p->getValue() : 0.0f;
    const float a0 = start + base * (end - start), a1 = start + modShown * (end - start);
    const auto col = sourceColour (sourceShown);
    juce::Path arc;
    arc.addCentredArc (c.x, c.y, rt + 4.0f, rt + 4.0f, 0.0f, juce::jmin (a0, a1), juce::jmax (a0, a1), true);
    g.setColour (col.withAlpha (0.8f));
    g.strokePath (arc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float x = c.x + std::sin (a1) * (rt + 4.0f), y = c.y - std::cos (a1) * (rt + 4.0f);
    g.setColour (col);
    g.fillEllipse (x - 3.5f, y - 3.5f, 7.0f, 7.0f);
}

void Knob::tick()
{
    if (cvSourceIx < 0) return;
    const int src = cvSource();
    const float m = src > 0 ? ctx.proc.getModulatedValue (pad, slot) : -1.0f;
    if (src != sourceShown)
    {
        sourceShown = src;
        modShown = m;
        repaint();
        return;
    }
    if (std::abs (m - modShown) > 0.004f)
    {
        modShown = m;
        repaint (slider.getBounds().expanded (8));
    }
}

//==============================================================================
PlaceholderKnob::PlaceholderKnob (juce::String labelText, float angleDegrees, bool large)
    : label (std::move (labelText)), angle (juce::degreesToRadians (angleDegrees)), isLarge (large)
{
    setInterceptsMouseClicks (false, false);
}

void PlaceholderKnob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    auto labelArea = r.removeFromBottom (14);
    const int size = juce::jmin (r.getWidth(), r.getHeight(), isLarge ? 84 : 44);
    drawKnob (g, r.withSizeKeepingCentre (size, size).toFloat(), angle, isLarge ? magenta : violet, false);
    g.setColour (dim.withAlpha (0.8f));
    g.setFont (mono (10.0f));
    g.drawText (label, labelArea, juce::Justification::centred, false);
}

//==============================================================================
PadControl::PadControl (UiContext& c, int padIndex, bool isImplemented)
    : ctx (c), pad (padIndex), implemented (isImplemented)
{
    setRepaintsOnMouseActivity (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void PadControl::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        m.addSectionHeader (padTitle (pad) + "  //  ENGINE");
        addEngineItems (m, ctx.proc.getPadEngine (pad));
        m.addSectionHeader ("TRIGGER  //  PLAYS THE PAD ON ITS OWN");
        addTriggerItems (m, ctx.proc.getPadTrigger (pad));
        m.addSeparator();
        m.addItem (2, "Voice presets...");
        m.addItem (1, "Clear MIDI notes for this pad");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                         [safe = juce::Component::SafePointer<PadControl> (this)] (int r)
                         {
                             if (safe == nullptr) return;
                             if (r == 1) safe->ctx.proc.noteMap.clearPad (safe->pad);
                             if (r == 2) showVoiceMenu (safe->ctx, safe->pad, safe.getComponent());
                             if (r >= triggerMenuBase) applyTriggerChoice (safe->ctx, safe->pad, r - triggerMenuBase);
                             else if (r >= engineMenuBase) applyEngineChoice (safe->ctx, safe->pad, r - engineMenuBase);
                         });
        return;
    }
    if (ctx.padClicked) ctx.padClicked (pad);
}

void PadControl::setNoteText (const juce::String& t)
{
    if (t != noteText) { noteText = t; repaint(); }
}

void PadControl::drawTriggerTag (juce::Graphics& g, juce::Rectangle<int> area, juce::Justification just) const
{
    const int t = ctx.proc.getPadTrigger (pad);
    if (t <= 0) return;
    g.setColour (triggerColour (t));
    g.setFont (mono (10.5f));
    g.drawText (Mod::triggerShort[t], area, just, false);
}

void PadControl::decayFlash()
{
    if (const int t = ctx.proc.getPadTrigger (pad); t != shownTrigger)
    {
        shownTrigger = t;
        repaint();
    }
    if (flashLevel > 0.0f)
    {
        flashLevel = flashLevel < 0.03f ? 0.0f : flashLevel * 0.8f;
        repaint();
    }
}

//==============================================================================
StripPad::StripPad (UiContext& c, int p, bool impl, bool percStyle)
    : PadControl (c, p, impl), perc (percStyle) {}

void StripPad::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const auto accent = ctx.proc.padColour (pad);

    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 4.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2e2b4b).interpolatedWith (accent, 0.4f * flashLevel), 0.0f, r.getY(),
                                             juce::Colour (0xff1a1830).interpolatedWith (accent.darker (0.6f), 0.4f * flashLevel), 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (isMouseOver() ? accent.withAlpha (0.8f) : slateLine);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    auto led = r.reduced (10.0f, 0.0f).withHeight (2.5f).translated (0.0f, 4.0f);
    g.setColour (accent.withAlpha (0.25f + 0.7f * flashLevel));
    g.fillRoundedRectangle (led, 1.5f);

    g.setColour (text.withAlpha (0.85f));
    g.setFont (mono (12.0f));
    g.drawText (noteText, r.toNearestInt().withTrimmedTop (5), juce::Justification::centred, false);
    drawTriggerTag (g, r.toNearestInt().reduced (6, 0).withTrimmedTop (5), juce::Justification::centredRight);
}

//==============================================================================
PadTile::PadTile (UiContext& c, int p, bool impl, juce::Colour)
    : PadControl (c, p, impl) {}

void PadTile::updateMeter()
{
    if (const int e = ctx.proc.getPadEngine (pad); e != shownEngine) { shownEngine = e; repaint(); }
    const float peak = ctx.proc.getPadPeak (pad);
    const float db = juce::Decibels::gainToDecibels (peak, -60.0f);
    const float next = juce::jmax (juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f), meter * 0.85f);
    if (std::abs (next - meter) > 0.004f)
    {
        meter = next < 0.01f ? 0.0f : next;
        repaint (getLocalBounds().removeFromBottom (14));
    }
}

void PadTile::paint (juce::Graphics& g)
{
    const auto colour = ctx.proc.padColour (pad);
    const auto& info = Engines::get (ctx.proc.getPadEngine (pad));
    auto r = getLocalBounds().toFloat().reduced (5.0f);
    const float corner = 8.0f;

    auto fill = juce::Colour (0xe0252545);
    if (isMouseOver()) fill = fill.brighter (0.07f);
    fill = fill.interpolatedWith (colour.darker (0.4f), 0.55f * flashLevel);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), corner);
    g.setGradientFill (juce::ColourGradient (fill.brighter (0.06f), 0.0f, r.getY(), fill.darker (0.35f), 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);
    // a warm glow rising from the bottom of the pad, like the sky behind
    juce::ColourGradient warm (colour.withAlpha (0.0f), 0.0f, r.getCentreY(), colour.withAlpha (0.10f + 0.25f * flashLevel), 0.0f, r.getBottom(), false);
    g.setGradientFill (warm);
    g.fillRoundedRectangle (r, corner);

    if (selected)
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (colour.withAlpha (0.09f * static_cast<float> (4 - i)));
            g.drawRoundedRectangle (r.expanded (static_cast<float> (i) * 1.8f), corner + 2.0f, 2.0f);
        }
    g.setColour (selected ? colour : slateLine.brighter (0.1f));
    g.drawRoundedRectangle (r, corner, selected ? 2.0f : 1.0f);
    g.setColour (colour.withAlpha (0.3f + 0.7f * flashLevel));
    g.fillRoundedRectangle (r.withHeight (3.0f).reduced (14.0f, 0.0f).translated (0.0f, 6.0f), 1.5f);

    auto content = getLocalBounds().reduced (16, 14);
    auto top = content.removeFromTop (16);
    g.setColour (dim);
    g.setFont (mono (12.0f));
    g.drawText (juce::String (pad + 1).paddedLeft ('0', 2), top, juce::Justification::topLeft);
    drawTriggerTag (g, top.withTrimmedLeft (26), juce::Justification::topLeft);   // TRIG source, in its colour
    const float vel = ctx.proc.getPadVelocity (pad);
    if (vel > 0.0f)
        g.drawText ("VEL " + juce::String (juce::roundToInt (vel * 127.0f)), top, juce::Justification::topRight);

    g.setColour (text);
    g.setFont (display (getWidth() < 120 ? 11.0f : 13.0f));
    g.drawFittedText (padTitle (pad), content.removeFromTop (36), juce::Justification::centredLeft, 2);

    g.setColour (colour);
    g.setFont (mono (11.0f));
    g.drawFittedText (juce::String (Engines::familyName (info.family)) + "  " + info.shortName,
                      content.removeFromTop (16), juce::Justification::centredLeft, 1, 0.7f);

    g.setFont (mono (12.5f));
    g.setColour (noteText == "--" ? dim : lavender);
    g.drawText (noteText, content.withTrimmedBottom (6), juce::Justification::bottomLeft);

    auto m = getLocalBounds().toFloat().reduced (16.0f, 0.0f).removeFromBottom (14.0f).withHeight (3.0f).translated (0.0f, 2.0f);
    g.setColour (panelLo);
    g.fillRoundedRectangle (m, 1.5f);
    if (meter > 0.0f)
    {
        g.setColour (colour.withAlpha (0.9f));
        g.fillRoundedRectangle (m.withWidth (m.getWidth() * meter), 1.5f);
    }
}

//==============================================================================
VoiceStrip::VoiceStrip (UiContext& c, int pad)
    : ctx (c), padIndex (pad)
{
    padButton = std::make_unique<StripPad> (ctx, pad, true, false);
    addAndMakeVisible (*padButton);
    build();
}

void VoiceStrip::build()
{
    engine = ctx.proc.getPadEngine (padIndex);
    knobs.clear();
    const auto accent = ctx.proc.padColour (padIndex);
    for (int s : Params::slotsFor (engine, true))
    {
        knobs.push_back (std::make_unique<Knob> (ctx, Params::padParamIndex (padIndex, s), accent,
                                                 juce::String (Params::knobLabel (engine, s))));
        addAndMakeVisible (*knobs.back());
    }
    resized();
    repaint();
}

void VoiceStrip::tick()
{
    if (ctx.proc.getPadEngine (padIndex) != engine)
        build();
    for (auto& k : knobs) k->tick();
}

juce::Rectangle<int> VoiceStrip::titleArea() const
{
    return getLocalBounds().withTrimmedTop (7).withHeight (19).reduced (6, 0);
}

juce::Rectangle<int> VoiceStrip::engineArea() const
{
    return getLocalBounds().withTrimmedTop (26).withHeight (18).reduced (6, 0);
}

void VoiceStrip::paint (juce::Graphics& g)
{
    const auto accent = ctx.proc.padColour (padIndex);
    drawPanel (g, getLocalBounds().toFloat(), accent);

    if (titleHover)
    {
        g.setColour (accent.withAlpha (0.15f));
        g.fillRoundedRectangle (titleArea().toFloat(), 3.0f);
    }
    g.setColour (titleHover ? accent.brighter (0.3f) : text);
    g.setFont (display (11.0f));
    g.drawFittedText (padTitle (padIndex), titleArea().withTrimmedTop (2), juce::Justification::centred, 1, 0.7f);

    auto ea = engineArea();
    g.setColour (accent.withAlpha (hover ? 0.25f : 0.12f));
    g.fillRoundedRectangle (ea.toFloat(), 3.0f);
    const auto& info = Engines::get (engine);
    g.setColour (hover ? accent.brighter (0.3f) : accent);
    g.setFont (mono (10.5f));
    g.drawFittedText (juce::String (Engines::familyName (info.family)).substring (0, 3) + " " + info.shortName,
                      ea.reduced (4, 0).withTrimmedRight (10), juce::Justification::centred, 1, 0.6f);
    juce::Path arrow;
    const float ax = static_cast<float> (ea.getRight()) - 8.0f, ay = static_cast<float> (ea.getCentreY());
    arrow.addTriangle (ax - 3.5f, ay - 2.0f, ax + 3.5f, ay - 2.0f, ax, ay + 2.5f);
    g.fillPath (arrow);
}

void VoiceStrip::mouseDown (const juce::MouseEvent& e)
{
    if (titleArea().contains (e.getPosition()))
    {
        showVoiceMenu (ctx, padIndex, this, [safe = juce::Component::SafePointer<VoiceStrip> (this)] { if (safe != nullptr) safe->build(); });
        return;
    }
    if (engineArea().contains (e.getPosition()))
        showEngineMenu (ctx, padIndex, this, [safe = juce::Component::SafePointer<VoiceStrip> (this)]
                        { if (safe != nullptr) safe->build(); });
}

void VoiceStrip::mouseMove (const juce::MouseEvent& e)
{
    const bool h = engineArea().contains (e.getPosition()), t = titleArea().contains (e.getPosition());
    if (h != hover || t != titleHover)
    {
        hover = h; titleHover = t;
        setMouseCursor (h || t ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        setTooltip (t ? "Voice presets: load or save this pad's sound" : (h ? "Engine" : ""));
        repaint (getLocalBounds().withHeight (48));
    }
}

void VoiceStrip::mouseExit (const juce::MouseEvent&)
{
    if (hover || titleHover) { hover = titleHover = false; repaint (getLocalBounds().withHeight (48)); }
}

void VoiceStrip::resized()
{
    auto r = getLocalBounds().reduced (6, 0);
    r.removeFromTop (titleHeight + 8);
    r.removeFromBottom (8);
    padButton->setBounds (r.removeFromBottom (padHeight));
    r.removeFromBottom (4);

    const int cols = 2;
    const int gap = 2;
    const int cellW = (r.getWidth() - gap) / cols;
    const int rows = (static_cast<int> (knobs.size()) + cols - 1) / cols;
    const int rowH = juce::jmin (78, r.getHeight() / juce::jmax (1, rows));
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int idx = static_cast<int> (i);
        knobs[i]->setBounds (r.getX() + (idx % cols) * (cellW + gap), r.getY() + (idx / cols) * rowH, cellW, rowH);
    }
}

void VoiceStrip::collectLearnTargets (std::vector<LearnTarget>& out)
{
    for (auto& k : knobs)
        out.push_back ({ k.get(), -1, k->getParamIndex() });
    out.push_back ({ padButton.get(), padButton->getPad(), -1 });
}

//==============================================================================
ParamToggle::ParamToggle (UiContext& c, const char* paramId, const juce::String& label, juce::Colour accent)
    : juce::TextButton (label), paramIndex (SynthProcessor::paramIndexForId (paramId))
{
    setClickingTogglesState (true);
    setColour (juce::TextButton::buttonOnColourId, accent);
    setTooltip (Params::specs[static_cast<size_t> (juce::jmax (0, paramIndex))].name);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (c.proc.apvts, paramId, *this);
}

ParamChoice::ParamChoice (UiContext& c, const char* paramId)
    : paramIndex (SynthProcessor::paramIndexForId (paramId))
{
    const auto& spec = Params::specs[static_cast<size_t> (juce::jmax (0, paramIndex))];
    for (int i = 0; i < spec.numChoices; ++i)
        addItem (spec.choices[i], i + 1);
    setTooltip (spec.name);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (c.proc.apvts, paramId, *this);
}

//==============================================================================
ModScope::ModScope (UiContext& c, int s, bool name) : ctx (c), source (s), showName (name)
{
    setInterceptsMouseClicks (false, false);
}

void ModScope::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (lcdBg.withAlpha (0.85f));
    g.fillRoundedRectangle (r, 4.0f);
    const auto col = sourceColour (source);
    g.setColour (col.withAlpha (0.25f));
    g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);

    auto plot = r.reduced (6.0f, 6.0f);
    if (showName)
    {
        g.setColour (col);
        g.setFont (mono (10.0f));
        g.drawText (Mod::sourceNames[source], plot.removeFromTop (12.0f).toNearestInt(), juce::Justification::centredLeft);
        plot.removeFromTop (2.0f);
    }
    const bool uni = Mod::isUnipolar (source);
    g.setColour (slateLine.withAlpha (0.6f));
    g.drawHorizontalLine (juce::roundToInt (uni ? plot.getBottom() : plot.getCentreY()), plot.getX(), plot.getRight());

    const auto& m = ctx.proc.getModulation();
    const int n = juce::jmin (Mod::Engine::scopeLength - 1, juce::jmax (8, static_cast<int> (plot.getWidth() / 1.5f)));
    juce::Path p;
    for (int i = 0; i < n; ++i)
    {
        const float v = m.scopeValue (source, n - 1 - i);
        const float y = uni ? plot.getBottom() - juce::jlimit (0.0f, 1.0f, v) * plot.getHeight()
                            : plot.getCentreY() - juce::jlimit (-1.2f, 1.2f, v) / 1.2f * plot.getHeight() * 0.5f;
        const float x = plot.getX() + plot.getWidth() * static_cast<float> (i) / static_cast<float> (n - 1);
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (col.withAlpha (0.25f));
    g.strokePath (p, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (col);
    g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // the current value as a dot
    const float v = m.scopeValue (source, 0);
    const float y = uni ? plot.getBottom() - juce::jlimit (0.0f, 1.0f, v) * plot.getHeight()
                        : plot.getCentreY() - juce::jlimit (-1.2f, 1.2f, v) / 1.2f * plot.getHeight() * 0.5f;
    g.fillEllipse (plot.getRight() - 3.0f, y - 3.0f, 6.0f, 6.0f);
}

//==============================================================================
//==============================================================================
void LevelMeter::setLevel (float peak)
{
    const float db = juce::Decibels::gainToDecibels (peak, -60.0f);
    const float target = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    const float next = juce::jmax (target, level * 0.86f);
    if (std::abs (next - level) > 0.002f) { level = next; repaint(); }
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    juce::ColourGradient grad (violet.darker (0.3f), 0.0f, r.getBottom(), magenta, 0.0f, r.getY(), false);
    grad.addColour (0.7, lavender);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 2.0f);
    g.setColour (panelLo);
    g.fillRect (r.withHeight (r.getHeight() * (1.0f - level)));
}

