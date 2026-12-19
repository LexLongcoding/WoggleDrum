// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Views.h"

using namespace Theme;

namespace
{
    void drawSectionLabel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t, juce::Colour c, juce::Colour line)
    {
        g.setColour (c);
        g.setFont (mono (12.0f));
        const int w = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), t);
        g.drawText (t, r, juce::Justification::centredLeft, false);
        g.setColour (line);
        g.fillRect (r.getX() + w + 12, r.getCentreY(), r.getRight() - (r.getX() + w + 12), 1);
    }
}

//==============================================================================
RackView::RackView (UiContext& c) : ctx (c)
{
    for (int pad = 0; pad < PadMap::numPads; ++pad)
    {
        strips.push_back (std::make_unique<VoiceStrip> (ctx, pad));
        addAndMakeVisible (*strips.back());
    }
    refreshNotes();
}

void RackView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().reduced (20, 0);
    drawSectionLabel (g, r.withHeight (14), "PADS 1-8  //  KICK - SNARE - CLAP - TOMS - HATS   (CLICK AN ENGINE TO CHANGE IT, RIGHT-CLICK A KNOB FOR CV, RIGHT-CLICK A PAD FOR TRIG)",
                      lavender, lavender.withAlpha (0.25f));
    drawSectionLabel (g, r.withY (secondRowY - 22).withHeight (14), "PADS 9-16  //  HATS - TOMS - CRASH - RIDE", lavender, lavender.withAlpha (0.25f));
}

void RackView::resized()
{
    auto r = getLocalBounds().reduced (20, 0);
    r.removeFromTop (22);
    const int rowH = (r.getHeight() - 30) / 2;
    auto top = r.removeFromTop (rowH);
    r.removeFromTop (30);
    secondRowY = r.getY();
    auto bottom = r.withHeight (rowH);

    const int gap = 8;
    const int w = (top.getWidth() - gap * 7) / 8;
    for (int i = 0; i < PadMap::numPads; ++i)
    {
        auto& row = i < 8 ? top : bottom;
        strips[static_cast<size_t> (i)]->setBounds (row.removeFromLeft (w));
        row.removeFromLeft (gap);
    }
}

void RackView::collectLearnTargets (std::vector<LearnTarget>& out)
{
    for (auto& s : strips) s->collectLearnTargets (out);
}

void RackView::refreshNotes()
{
    for (auto& s : strips)
        s->getPad().setNoteText (padNoteText (ctx.proc.noteMap, s->getPad().getPad(), true));
}

void RackView::flashPad (int pad)
{
    strips[static_cast<size_t> (pad)]->getPad().flash();
}

void RackView::tick()
{
    for (auto& s : strips)
    {
        s->getPad().decayFlash();
        s->tick();
    }
}

//==============================================================================
PadView::PadView (UiContext& c) : ctx (c)
{
    for (int i = 0; i < PadMap::numPads; ++i)
    {
        tiles.push_back (std::make_unique<PadTile> (ctx, i, true, violet));
        addAndMakeVisible (*tiles.back());
    }
    for (int s = Mod::Stepped; s < Mod::numSources; ++s)
    {
        scopes.push_back (std::make_unique<ModScope> (ctx, s));
        addAndMakeVisible (*scopes.back());
    }

    for (auto fam : { Engines::Family::Braids, Engines::Family::Plaits, Engines::Family::Peaks })
    {
        engineBox.addSectionHeading (Engines::familyName (fam));
        for (int i = 0; i < Engines::numEngines; ++i)
            if (Engines::all[static_cast<size_t> (i)].family == fam)
                engineBox.addItem (Engines::all[static_cast<size_t> (i)].name, i + 1);
    }
    engineBox.setTooltip ("The engine this pad plays (right-click a pad for the same menu)");
    engineBox.onChange = [this]
    {
        const int e = engineBox.getSelectedId() - 1;
        if (e >= 0 && e != ctx.proc.getPadEngine (selected))
            applyEngineChoice (ctx, selected, e);
    };
    addAndMakeVisible (engineBox);
    voiceButton.setTooltip ("Load a factory voice or one of yours into this pad, or save this pad's voice");
    voiceButton.onClick = [this] { showVoiceMenu (ctx, selected, &voiceButton, [safe = juce::Component::SafePointer<PadView> (this)] { if (safe != nullptr) safe->rebuild(); }); };
    addAndMakeVisible (voiceButton);
    selectPad (PadMap::Kick);
    refreshNotes();
}

void PadView::selectPad (int pad)
{
    pad = juce::jlimit (0, PadMap::numPads - 1, pad);
    if (pad == selected && ! voiceKnobs.empty() && shownEngine == ctx.proc.getPadEngine (pad))
        return;
    selected = pad;
    for (auto& t : tiles)
        t->setSelected (t->getPad() == selected);
    rebuild();
}

void PadView::rebuild()
{
    shownEngine = ctx.proc.getPadEngine (selected);
    engineBox.setSelectedId (shownEngine + 1, juce::dontSendNotification);
    engineBox.setColour (juce::ComboBox::textColourId, ctx.proc.padColour (selected));
    engineBox.setColour (juce::ComboBox::outlineColourId, ctx.proc.padColour (selected).withAlpha (0.6f));
    engineBox.setColour (juce::ComboBox::arrowColourId, ctx.proc.padColour (selected));

    trigBox = std::make_unique<ParamChoice> (ctx, Params::padId (selected, "trig").c_str());
    trigBox->setTooltip ("TRIG: plays this pad on its own on every Woggle Bug CLOCK or BURST gate, or every LFO cycle "
                         "(with SQUARE: its rising edge) - with or without the sequencer, the DAW or MIDI");
    addAndMakeVisible (*trigBox);
    shownTrigger = -1;
    colourTrigBox();

    voiceKnobs.clear();
    const auto accent = ctx.proc.padColour (selected);
    for (int s : Params::slotsFor (shownEngine, false))
    {
        const juce::String lab (Params::knobLabel (shownEngine, s));
        const juce::String panelName (Params::panelLabel (s));
        voiceKnobs.push_back (std::make_unique<Knob> (ctx, Params::padParamIndex (selected, s), accent, lab,
                                                      lab != panelName ? panelName : juce::String(), true));
        voiceKnobs.back()->setLarge (true);
        addAndMakeVisible (*voiceKnobs.back());
    }
    layoutVoiceKnobs();
    repaint();
}

void PadView::paint (juce::Graphics& g)
{
    const auto accent = ctx.proc.padColour (selected);
    drawPanel (g, voiceArea.toFloat(), accent);
    drawPanel (g, modArea.toFloat(), woggle, "CV SOURCES  //  WOGGLE BUG + LFOS");

    auto title = voiceArea.reduced (24, 0).withTrimmedTop (18).withHeight (34);
    g.setColour (text);
    g.setFont (display (24.0f, true));
    g.drawText (padTitle (selected), title, juce::Justification::centredLeft);
    g.setColour (accent);
    g.setFont (mono (14.0f));
    g.drawText ("PAD " + juce::String (selected + 1).paddedLeft ('0', 2) + "  //  NOTE "
                    + padNoteText (ctx.proc.noteMap, selected, true),
                title, juce::Justification::centredRight);

    const auto& info = Engines::get (shownEngine);
    g.setColour (dim);
    g.setFont (mono (11.5f));
    g.drawFittedText (info.description, voiceArea.reduced (24, 0).withTrimmedTop (56).withHeight (46)
                                            .withTrimmedLeft (trigBox != nullptr ? trigBox->getRight() + 16 - voiceArea.getX() - 24 : 430),
                      juce::Justification::centredLeft, 3, 0.8f);
    g.setColour (shownTrigger > 0 ? triggerColour (shownTrigger) : dim);
    g.setFont (mono (12.0f));
    g.drawText ("TRIG", trigLabelArea(), juce::Justification::centredRight);
    shownVoice = ctx.proc.voicePresetName[static_cast<size_t> (selected)];
    g.setColour (lavender.withAlpha (0.8f));
    g.setFont (mono (11.0f));
    g.drawText (shownVoice.isNotEmpty() ? "VOICE  " + shownVoice : juce::String ("VOICE  --"),
                voiceArea.reduced (24, 0).withTrimmedTop (48).withHeight (14), juce::Justification::centredLeft);
}

void PadView::resized()
{
    auto r = getLocalBounds().reduced (20, 0).withTrimmedBottom (6);
    auto left = r.removeFromLeft (560);
    const int grid = 560;
    auto gridArea = left.removeFromTop (grid);
    const int cell = grid / 4;
    for (int i = 0; i < PadMap::numPads; ++i)
    {
        const int col = i % 4, row = i / 4;   // pad 1 bottom-left, like Groove Agent
        tiles[static_cast<size_t> (i)]->setBounds (gridArea.getX() + col * cell, gridArea.getBottom() - (row + 1) * cell, cell, cell);
    }
    left.removeFromTop (10);
    modArea = left.withTrimmedLeft (5).withTrimmedRight (5);
    {
        auto sr = modArea.reduced (10, 0).withTrimmedTop (34).withTrimmedBottom (10);
        const int n = static_cast<int> (scopes.size());
        const int w = (sr.getWidth() - 6 * (n - 1)) / n;
        for (auto& sc : scopes)
        {
            sc->setBounds (sr.removeFromLeft (w));
            sr.removeFromLeft (6);
        }
    }

    r.removeFromLeft (20);
    voiceArea = r.withTrimmedTop (5);
    engineBox.setBounds (voiceArea.getX() + 24, voiceArea.getY() + 66, 220, 28);
    voiceButton.setBounds (engineBox.getRight() + 10, engineBox.getY(), 132, 28);
    if (trigBox != nullptr)
        trigBox->setBounds (voiceButton.getRight() + 52, engineBox.getY(), 124, 28);
    layoutVoiceKnobs();
}

juce::Rectangle<int> PadView::trigLabelArea() const
{
    return juce::Rectangle<int> (voiceButton.getRight() + 4, voiceButton.getY(), 42, voiceButton.getHeight());
}

void PadView::colourTrigBox()
{
    const int t = ctx.proc.getPadTrigger (selected);
    if (trigBox == nullptr || t == shownTrigger) return;
    shownTrigger = t;
    const auto c = triggerColour (t);
    trigBox->setColour (juce::ComboBox::textColourId, t > 0 ? c : dim);
    trigBox->setColour (juce::ComboBox::outlineColourId, c.withAlpha (t > 0 ? 0.7f : 0.35f));
    trigBox->setColour (juce::ComboBox::arrowColourId, t > 0 ? c : dim);
    repaint (trigLabelArea());
}

void PadView::layoutVoiceKnobs()
{
    if (trigBox != nullptr && ! voiceButton.getBounds().isEmpty())
        trigBox->setBounds (voiceButton.getRight() + 52, voiceButton.getY(), 124, 28);
    if (voiceArea.isEmpty()) return;
    auto r = voiceArea.reduced (18, 0).withTrimmedTop (108).withTrimmedBottom (12);
    const int cols = 5;
    const int rows = juce::jmax (3, (static_cast<int> (voiceKnobs.size()) + cols - 1) / cols);
    const int cw = r.getWidth() / cols;
    const int ch = r.getHeight() / rows;
    for (size_t i = 0; i < voiceKnobs.size(); ++i)
    {
        const int col = static_cast<int> (i) % cols, row = static_cast<int> (i) / cols;
        voiceKnobs[i]->setBounds (juce::Rectangle<int> (r.getX() + col * cw, r.getY() + row * ch, cw, ch).reduced (8, 6));
    }
}

void PadView::collectLearnTargets (std::vector<LearnTarget>& out)
{
    for (auto& t : tiles)
        out.push_back ({ t.get(), t->getPad(), -1 });
    for (auto& k : voiceKnobs)
        out.push_back ({ k.get(), -1, k->getParamIndex() });
    if (trigBox != nullptr)
        out.push_back ({ trigBox.get(), -1, trigBox->getParamIndex() });
}

void PadView::refreshNotes()
{
    for (auto& t : tiles)
        t->setNoteText (padNoteText (ctx.proc.noteMap, t->getPad(), true));
}

void PadView::flashPad (int pad)
{
    tiles[static_cast<size_t> (pad)]->flash();
}

void PadView::tick()
{
    if (ctx.proc.getPadEngine (selected) != shownEngine)
        rebuild();
    else if (ctx.proc.voicePresetName[static_cast<size_t> (selected)] != shownVoice)
        repaint (voiceArea.withHeight (70));
    colourTrigBox();
    for (auto& t : tiles)
    {
        t->decayFlash();
        t->updateMeter();
    }
    for (auto& k : voiceKnobs) k->tick();
    for (auto& sc : scopes) sc->tick();
}

//==============================================================================
LearnOverlay::LearnOverlay (UiContext& c, std::function<SynthView*()> currentView)
    : ctx (c), view (std::move (currentView))
{
}

std::vector<std::pair<LearnTarget, juce::Rectangle<int>>> LearnOverlay::targetsWithBounds()
{
    std::vector<LearnTarget> targets;
    if (auto* v = view())
        v->collectLearnTargets (targets);

    std::vector<std::pair<LearnTarget, juce::Rectangle<int>>> out;
    // visible within the editor (not isShowing(), which also depends on the host window)
    auto visibleInEditor = [this] (juce::Component* c)
    {
        for (; c != nullptr && c != getParentComponent(); c = c->getParentComponent())
            if (! c->isVisible()) return false;
        return c != nullptr;
    };
    for (const auto& t : targets)
        if (visibleInEditor (t.comp))
            out.emplace_back (t, getLocalArea (t.comp, t.comp->getLocalBounds()));
    return out;
}

void LearnOverlay::paint (juce::Graphics& g)
{
    g.fillAll (bg.withAlpha (0.5f));

    const int armedPad = ctx.proc.getArmedPad();
    const int armedParam = ctx.proc.getArmedCcParam();

    for (const auto& [t, r] : targetsWithBounds())
    {
        const bool armed = (t.pad >= 0 && t.pad == armedPad) || (t.param >= 0 && t.param == armedParam);
        juce::String badge;
        bool mapped = false;
        if (t.pad >= 0)
        {
            badge = padNoteText (ctx.proc.noteMap, t.pad, false);
            mapped = badge != "--";
            if (mapped) badge = "N " + badge;
        }
        else
        {
            const int cc = ctx.proc.ccForParam (t.param);
            mapped = cc >= 0;
            badge = mapped ? "CC " + juce::String (cc) : juce::String ("--");
        }

        const auto rf = r.toFloat().reduced (1.0f);
        if (armed)
        {
            g.setColour (learn.withAlpha (0.28f));
            g.fillRoundedRectangle (rf, 4.0f);
        }
        g.setColour (learn.withAlpha (armed ? 1.0f : (mapped ? 0.85f : 0.4f)));
        g.drawRoundedRectangle (rf, 4.0f, armed ? 2.5f : 1.2f);

        g.setFont (mono (10.0f));
        if (armed) badge = t.pad >= 0 ? "HIT KEY" : "MOVE CC";
        const int bw = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), badge) + 8;
        auto br = juce::Rectangle<int> (r.getRight() - bw - 2, r.getY() + 2, bw, 13).toFloat();
        g.setColour (mapped || armed ? learn : panelLo);
        g.fillRoundedRectangle (br, 3.0f);
        g.setColour (mapped || armed ? bg : dim);
        g.drawText (badge, br.toNearestInt(), juce::Justification::centred, false);
    }
}

void LearnOverlay::mouseDown (const juce::MouseEvent& e)
{
    for (const auto& [t, r] : targetsWithBounds())
    {
        if (! r.contains (e.getPosition()))
            continue;

        if (e.mods.isPopupMenu())   // right-click clears that mapping
        {
            if (t.pad >= 0) ctx.proc.noteMap.clearPad (t.pad);
            else            ctx.proc.clearCcForParam (t.param);
            repaint();
            return;
        }

        const bool alreadyArmed = (t.pad >= 0 && ctx.proc.getArmedPad() == t.pad)
                               || (t.param >= 0 && ctx.proc.getArmedCcParam() == t.param);
        if (alreadyArmed)
        {
            ctx.proc.cancelAllLearning();
            if (onCancelled) onCancelled();
        }
        else
        {
            if (t.pad >= 0) ctx.proc.armLearn (t.pad);
            else            ctx.proc.armCcLearn (t.param);
            if (onArmed) onArmed (t);
        }
        repaint();
        return;
    }

    ctx.proc.cancelAllLearning();   // click on empty space
    if (onCancelled) onCancelled();
    repaint();
}
