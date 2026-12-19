// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "WoggleView.h"

using namespace Theme;

WoggleView::WoggleView (UiContext& c)
    : ctx (c), wbSync (c, "wb_sync"), wbDiv (c, "wb_div")
{
    rateKnob = &addKnob ("wb_rate", woggle, "CLOCK RATE");
    rateKnob->setLarge (true);
    addKnob ("wb_smooth", sourceColour (Mod::Smooth), "SMOOTH");
    addKnob ("wb_woggle", sourceColour (Mod::Woggle), "WOGGLE");
    addKnob ("wb_burst", sourceColour (Mod::Burst), "BURST");
    addAndMakeVisible (wbSync);
    addAndMakeVisible (wbDiv);
    for (int s = Mod::Stepped; s <= Mod::Clock; ++s)
    {
        outputs.push_back (std::make_unique<ModScope> (ctx, s));
        addAndMakeVisible (*outputs.back());
    }

    for (int l = 0; l < 2; ++l)
    {
        auto& p = lfos[l];
        const juce::String pre (l == 0 ? "lfo1_" : "lfo2_");
        p.shape = std::make_unique<ParamChoice> (ctx, (pre + "shape").toRawUTF8());
        p.sync = std::make_unique<ParamChoice> (ctx, (pre + "sync").toRawUTF8());
        p.div = std::make_unique<ParamChoice> (ctx, (pre + "div").toRawUTF8());
        const auto col = sourceColour (l == 0 ? Mod::Lfo1 : Mod::Lfo2);
        p.rate = std::make_unique<Knob> (ctx, SynthProcessor::paramIndexForId (pre + "rate"), col, "RATE");
        p.phase = std::make_unique<Knob> (ctx, SynthProcessor::paramIndexForId (pre + "phase"), col, "PHASE");
        p.scope = std::make_unique<ModScope> (ctx, l == 0 ? Mod::Lfo1 : Mod::Lfo2, false);
        for (juce::Component* comp : std::initializer_list<juce::Component*> { p.shape.get(), p.sync.get(), p.div.get(), p.rate.get(), p.phase.get(), p.scope.get() })
            addAndMakeVisible (comp);
    }
    updateRoutings();
}

Knob& WoggleView::addKnob (const char* id, juce::Colour c, const juce::String& label)
{
    knobs.push_back (std::make_unique<Knob> (ctx, SynthProcessor::paramIndexForId (id), c, label));
    addAndMakeVisible (*knobs.back());
    return *knobs.back();
}

void WoggleView::resized()
{
    auto r = getLocalBounds().reduced (20, 0).withTrimmedBottom (6);
    routeArea = r.removeFromBottom (150);
    r.removeFromBottom (12);
    wbArea = r.removeFromLeft (700);
    r.removeFromLeft (16);
    const int lfoH = (r.getHeight() - 12) / 2;
    lfos[0].area = r.removeFromTop (lfoH);
    r.removeFromTop (12);
    lfos[1].area = r.withHeight (lfoH);

    // Woggle Bug panel
    auto w = wbArea.reduced (18, 0).withTrimmedTop (56).withTrimmedBottom (14);
    auto outs = w.removeFromRight (240);
    {
        const int h = (outs.getHeight() - 4 * 6) / 5;
        for (auto& o : outputs) { o->setBounds (outs.removeFromTop (h)); outs.removeFromTop (6); }
    }
    w.removeFromRight (12);
    auto controls = w;
    circleArea = controls.removeFromTop (300);
    rateKnob->setBounds (circleArea.withSizeKeepingCentre (150, 170));
    controls.removeFromTop (6);
    auto row = controls.removeFromTop (110);
    const int kw = row.getWidth() / 3;
    for (size_t i = 1; i < knobs.size(); ++i) knobs[i]->setBounds (row.removeFromLeft (kw).reduced (6, 0));
    controls.removeFromTop (12);
    auto sel = controls.removeFromTop (54);
    auto a = sel.removeFromLeft (sel.getWidth() / 2).reduced (6, 0);
    a.removeFromTop (18);
    wbSync.setBounds (a.removeFromTop (28));
    auto b = sel.reduced (6, 0);
    b.removeFromTop (18);
    wbDiv.setBounds (b.removeFromTop (28));

    // LFOs
    for (auto& p : lfos)
    {
        auto q = p.area.reduced (18, 0).withTrimmedTop (40).withTrimmedBottom (14);
        auto left = q.removeFromLeft (300);
        auto combos = left.removeFromTop (100);
        const int ch = 28;
        auto line = [&combos, ch] () { auto l = combos.removeFromTop (ch + 4); return l.withTrimmedLeft (70).withHeight (ch); };
        p.shape->setBounds (line());
        p.sync->setBounds (line());
        p.div->setBounds (line());
        left.removeFromTop (6);
        const int kw2 = left.getWidth() / 2;
        p.rate->setBounds (left.removeFromLeft (kw2).reduced (8, 0));
        p.phase->setBounds (left.reduced (8, 0));
        q.removeFromLeft (14);
        p.scope->setBounds (q);
    }
}

void WoggleView::paint (juce::Graphics& g)
{
    drawPanel (g, wbArea.toFloat(), woggle);
    g.setColour (text);
    g.setFont (display (22.0f, true));
    g.drawText ("WOGGLE BUG", wbArea.reduced (20, 0).withTrimmedTop (14).withHeight (28), juce::Justification::centredLeft);
    g.setColour (dim);
    g.setFont (mono (11.0f));
    g.drawText ("RANDOM VOLTAGE GENERATOR  //  CONTROL OUTPUTS ONLY", wbArea.reduced (20, 0).withTrimmedTop (16).withHeight (28).withTrimmedLeft (190),
                juce::Justification::centredLeft);

    // ripples around the clock: the panel's concentric-circle motif, pulsing with the clock
    {
        const auto c = circleArea.getCentre().toFloat().translated (0.0f, -10.0f);
        for (int i = 0; i < 6; ++i)
        {
            const float rad = 92.0f + 22.0f * static_cast<float> (i);
            g.setColour (woggle.withAlpha ((0.30f - 0.04f * static_cast<float> (i)) * (0.6f + 0.4f * clockLed)));
            g.drawEllipse (c.x - rad, c.y - rad, rad * 2.0f, rad * 2.0f, 1.2f);
        }
        // the clock LED
        const auto led = juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ c.x + 160.0f, c.y - 110.0f });
        g.setColour (sourceColour (Mod::Clock).withAlpha (0.15f + 0.85f * clockLed));
        g.fillEllipse (led);
        g.setColour (sourceColour (Mod::Clock).withAlpha (0.25f * clockLed));
        g.fillEllipse (led.expanded (6.0f));
        g.setColour (dim);
        g.setFont (mono (10.0f));
        g.drawText ("CLOCK", led.translated (18.0f, 0.0f).withWidth (60.0f).toNearestInt(), juce::Justification::centredLeft);
    }

    // labels over the sync selectors
    g.setColour (dim);
    g.setFont (mono (10.5f));
    g.drawText ("SYNC", wbSync.getBounds().translated (0, -18).withHeight (16), juce::Justification::centredLeft);
    g.drawText ("DIVISION", wbDiv.getBounds().translated (0, -18).withHeight (16), juce::Justification::centredLeft);

    // LFO panels
    for (int l = 0; l < 2; ++l)
    {
        const auto& p = lfos[l];
        const auto col = sourceColour (l == 0 ? Mod::Lfo1 : Mod::Lfo2);
        drawPanel (g, p.area.toFloat(), col, l == 0 ? "LFO 1" : "LFO 2");
        g.setColour (dim);
        g.setFont (mono (10.5f));
        for (auto [comp, name] : { std::pair<juce::Component*, const char*> { p.shape.get(), "SHAPE" }, { p.sync.get(), "SYNC" }, { p.div.get(), "DIVISION" } })
            g.drawText (name, comp->getBounds().withX (p.area.getX() + 18).withWidth (66), juce::Justification::centredLeft);
    }

    // routings
    drawPanel (g, routeArea.toFloat(), lavender, "CV ROUTINGS IN THIS KIT  //  ASSIGN FROM ANY KNOB: THE CV CHIP IN PAD VIEW, OR RIGHT-CLICK");
    auto list = routeArea.reduced (18, 0).withTrimmedTop (36).withTrimmedBottom (10);
    g.setFont (mono (11.5f));
    if (routings.isEmpty())
    {
        g.setColour (dim);
        g.drawText ("NOTHING ROUTED YET", list, juce::Justification::topLeft);
    }
    const int colW = list.getWidth() / 3, lineH = 16;
    const int perCol = juce::jmax (1, list.getHeight() / lineH);
    for (int i = 0; i < routings.size() && i < perCol * 3; ++i)
    {
        const auto t = routings[i];
        const int src = t.getTrailingIntValue();
        g.setColour (sourceColour (src));
        g.drawText (t.upToLastOccurrenceOf ("#", false, false),
                    juce::Rectangle<int> (list.getX() + (i / perCol) * colW, list.getY() + (i % perCol) * lineH, colW - 10, lineH),
                    juce::Justification::centredLeft);
    }
    if (routings.size() > perCol * 3)
    {
        g.setColour (dim);
        g.drawText ("+ " + juce::String (routings.size() - perCol * 3) + " MORE", list, juce::Justification::bottomRight);
    }
}

void WoggleView::updateRoutings()
{
    juce::StringArray next;
    for (int pad = 0; pad < PadMap::numPads; ++pad)   // pads played by a gate source (TRIG) first
        if (const int t = ctx.proc.getPadTrigger (pad); t > 0)
        {
            static constexpr int sourceOf[Mod::numTriggers] = { Mod::None, Mod::Clock, Mod::Burst, Mod::Lfo1, Mod::Lfo2 };
            next.add (padTitle (pad) + " TRIG  <- " + Mod::triggerShort[t] + "#" + juce::String (sourceOf[t]));
        }
    for (int pad = 0; pad < PadMap::numPads; ++pad)
    {
        const int engine = ctx.proc.getPadEngine (pad);
        for (int slot : Params::slotsFor (engine, false))
        {
            const int si = Params::cvSourceIndex (pad, slot);
            if (si < 0) continue;
            const int src = juce::roundToInt (ctx.proc.apvts.getRawParameterValue (Params::specs[static_cast<size_t> (si)].id)->load());
            if (src <= 0) continue;
            const float d = ctx.proc.apvts.getRawParameterValue (Params::specs[static_cast<size_t> (Params::cvDepthIndex (pad, slot))].id)->load();
            const int pc = juce::roundToInt (d * 100.0f);
            next.add (padTitle (pad) + " " + Params::knobLabel (engine, slot) + "  <- " + Mod::sourceShort[src] + " "
                      + (pc > 0 ? "+" : "") + juce::String (pc) + "%#" + juce::String (src));
        }
    }
    if (next != routings)
    {
        routings = next;
        repaint (routeArea);
    }
}

void WoggleView::tick()
{
    const float clk = ctx.proc.getModulation().scopeValue (Mod::Clock, 0);
    const float next = juce::jmax (clk, clockLed * 0.75f);
    if (std::abs (next - clockLed) > 0.02f)
    {
        clockLed = next;
        repaint (circleArea.expanded (40, 40));
    }
    for (auto& o : outputs) o->tick();
    for (auto& p : lfos) p.scope->tick();
    for (auto& k : knobs) k->tick();

    // RATE is the free clock; DIVISION applies when synced
    const bool free = juce::roundToInt (ctx.proc.apvts.getRawParameterValue ("wb_sync")->load()) == Mod::Free;
    rateKnob->setAlpha (free ? 1.0f : 0.4f);
    wbDiv.setAlpha (free ? 0.4f : 1.0f);
    for (int l = 0; l < 2; ++l)
    {
        const bool lf = juce::roundToInt (ctx.proc.apvts.getRawParameterValue (l == 0 ? "lfo1_sync" : "lfo2_sync")->load()) == Mod::Free;
        lfos[l].rate->setAlpha (lf ? 1.0f : 0.4f);
        lfos[l].div->setAlpha (lf ? 0.4f : 1.0f);
    }
    if (++tickCount % 10 == 0)
        updateRoutings();
}

void WoggleView::collectLearnTargets (std::vector<LearnTarget>& out)
{
    for (auto& k : knobs) out.push_back ({ k.get(), -1, k->getParamIndex() });
    for (auto& p : lfos)
    {
        out.push_back ({ p.rate.get(), -1, p.rate->getParamIndex() });
        out.push_back ({ p.phase.get(), -1, p.phase->getParamIndex() });
    }
}
