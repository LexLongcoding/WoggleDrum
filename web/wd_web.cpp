// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Woggle Drum for the browser: the plugin's sound engine compiled to WebAssembly (see web/build.sh).
// The same code as the plugin - PadEngine (the unmodified Mutable Instruments Braids / Plaits / Peaks), the
// Woggle Bug + LFOs (Modulation.h), the CV resolution of PluginProcessor, the dseq sequencer - with the JUCE
// parts replaced by a flat parameter array and a free-running clock. Runs in an AudioWorklet; the page calls
// the exports below.
//
// Exports (used by web/ui.js and the shared DrumSeq panel):
//   init(sr) process(n) out_l() out_r() status() status_len()
//   set_param(i, v) hit(pad, vel) note_on(note, vel) panic() set_layout(l)
//   set_vel/prob/roll/shift(slot, track, step, v) set_len(slot, track, len) set_shuffle(slot, v) select_slot(s)
//   set_play(on) set_rec(on) set_tempo(bpm) set_mutes(mutes, solos) vel_ptr(slot)

#include "Engines/EngineCatalog.h"
#include "Engines/PadEngine.h"
#include "DspUtils.h"
#include "Modulation.h"
#include "PadMap.h"
#include "Parameters.h"
#include "Sequencer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

namespace
{
    constexpr int kMaxBlock = 1024;
    constexpr int kControlBlock = 32;

    double sampleRate = 48000.0;
    std::vector<float> values;                       // every parameter, real units (as the plugin's APVTS raw values)
    struct Range { float min, max, skew; bool stepped; };
    std::vector<Range> ranges;

    std::array<std::unique_ptr<PadEngine>, PadMap::numPads> engines;
    std::array<float, PadMap::numPads> padVel {}, choke {}, lastGainL {}, lastGainR {}, padPeak {};
    std::array<bool, PadMap::numPads> choking {}, padUsed {};
    std::array<float, PadMap::numPads> hitCount {};
    std::array<std::array<float, kMaxBlock>, PadMap::numPads * 2> padBuf;
    std::array<float, kMaxBlock> mono {}, outL {}, outR {};
    std::array<std::array<float, Params::numPadSlots>, PadMap::numPads> modView {};

    Mod::Engine* mod = nullptr;
    Mod::Timing modTiming;
    dseq::Sequencer* seq = nullptr;
    std::array<uint8_t, dseq::kSeqTracks * dseq::kSeqSteps> velCopy {};

    struct SlotIx { int value = -1, cvSource = -1, cvDepth = -1; };
    std::array<std::array<SlotIx, Params::numPadSlots>, PadMap::numPads> slotIx {};
    int ixMaster = -1, ixProtect = -1;
    struct ModIx { int rate, sync, div, smooth, woggle, burst; std::array<int, 5> lfo1, lfo2; } mx {};

    // transport (the drum machine's own clock - there is no DAW in the browser)
    bool playing = false, rec = false;
    double tempo = 124.0, ppq = 0.0;
    uint32_t muteMask = 0, soloMask = 0;
    float recorded = 0.0f;
    float meterL = 0.0f, meterR = 0.0f;

    // MIDI note -> pad (the plugin's NoteMap layouts)
    std::array<int8_t, 128> noteMap {};
    int layout = 3;

    struct Event { int pos; int pad; float vel; };
    std::array<Event, 256> events {};
    int numEvents = 0;
    std::array<Event, 64> pendingHits {};
    int numPendingHits = 0;

    std::vector<float> statusBuf;

    // --- JUCE NormalisableRange with setSkewForCentre, as the plugin's parameters
    float to0to1 (int i, float v)
    {
        const auto& r = ranges[static_cast<size_t> (i)];
        const float p = std::clamp ((v - r.min) / (r.max - r.min), 0.0f, 1.0f);
        return r.skew == 1.0f ? p : std::pow (p, r.skew);
    }
    float from0to1 (int i, float n)
    {
        const auto& r = ranges[static_cast<size_t> (i)];
        n = std::clamp (n, 0.0f, 1.0f);
        return r.min + (r.max - r.min) * (r.skew == 1.0f ? n : std::exp (std::log (std::max (n, 1.0e-12f)) / r.skew));
    }

    float pv (int i) { return values[static_cast<size_t> (i)]; }

    // PluginProcessor::resolved
    float resolved (int pad, int slot)
    {
        const auto& ix = slotIx[static_cast<size_t> (pad)][static_cast<size_t> (slot)];
        const float value = pv (ix.value);
        float out = value;
        if (ix.cvSource >= 0)
        {
            const int source = static_cast<int> (std::lround (pv (ix.cvSource)));
            float norm = -1.0f;
            if (source > 0)
            {
                norm = std::clamp (to0to1 (ix.value, value) + pv (ix.cvDepth) * mod->value (source), 0.0f, 1.0f);
                out = from0to1 (ix.value, norm);
            }
            modView[static_cast<size_t> (pad)][static_cast<size_t> (slot)] = norm;
        }
        if (ranges[static_cast<size_t> (ix.value)].stepped)
            out = std::round (out);
        return out;
    }

    // PluginProcessor::resolvePad
    PadEngine::Settings resolvePad (int pad)
    {
        using namespace Params;
        PadEngine::Settings s;
        s.engine = std::clamp (static_cast<int> (std::lround (pv (slotIx[static_cast<size_t> (pad)][Engine].value))), 0, Engines::numEngines - 1);
        auto r = [pad] (int slot) { return resolved (pad, slot); };
        auto i = [pad] (int slot) { return static_cast<int> (std::lround (resolved (pad, slot))); };
        switch (Engines::get (s.engine).family)
        {
            case Engines::Family::Braids:
                s.braidsPitch = std::clamp (static_cast<int> (std::lround (r (BPitch) * 128.0f)), 0, 16383);
                s.braidsTimbre = std::clamp (static_cast<int> (std::lround (r (BTimbre) * 32767.0f)), 0, 32767);
                s.braidsColor = std::clamp (static_cast<int> (std::lround (r (BColor) * 32767.0f)), 0, 32767);
                s.adAttack = std::clamp (i (BAttack), 0, 15);
                s.adDecay = std::clamp (i (BDecay), 0, 15);
                s.adFm = std::clamp (i (BAdFm), 0, 15);
                s.adTimbre = std::clamp (i (BAdTimbre), 0, 15);
                s.adColor = std::clamp (i (BAdColor), 0, 15);
                s.adVca = i (BAdVca) > 0;
                s.bits = std::clamp (i (BBits), 0, 6);
                s.rate = std::clamp (i (BRate), 0, 6);
                s.signature = std::clamp (i (BSign), 0, 4);
                s.drift = std::clamp (i (BDrift), 0, 4);
                break;
            case Engines::Family::Plaits:
                s.note = r (PNote); s.harmonics = r (PHarm); s.timbre = r (PTimbre); s.morph = r (PMorph);
                s.fmAmount = r (PFm); s.timbreAmount = r (PTimbreMod); s.morphAmount = r (PMorphMod);
                s.decay = r (PDecay); s.lpgColour = r (PColour); s.aux = i (POut) > 0;
                break;
            case Engines::Family::Peaks:
                for (int k = 0; k < 4; ++k)
                    s.peaks[k] = static_cast<uint16_t> (std::clamp (static_cast<int> (std::lround (r (K1 + k) * 65535.0f)), 0, 65535));
                break;
        }
        return s;
    }

    void updateModParams()
    {
        auto ip = [] (int i) { return static_cast<int> (std::lround (pv (i))); };
        Mod::WoggleBug::Params w;
        w.rateHz = pv (mx.rate); w.sync = ip (mx.sync); w.division = ip (mx.div);
        w.smooth = pv (mx.smooth); w.woggle = pv (mx.woggle); w.burst = pv (mx.burst);
        auto lfo = [&] (const std::array<int, 5>& ix)
        {
            Mod::Lfo::Params l;
            l.shape = ip (ix[0]); l.rateHz = pv (ix[1]); l.sync = ip (ix[2]); l.division = ip (ix[3]); l.phase = pv (ix[4]);
            return l;
        };
        mod->setParams (w, lfo (mx.lfo1), lfo (mx.lfo2));
    }

    void triggerPad (int pad, float vel)
    {
        if (pad < 0 || pad >= PadMap::numPads) return;
        const auto p = static_cast<size_t> (pad);
        hitCount[p] += 1.0f;
        if (pad == PadMap::ClosedHat || pad == PadMap::PedalHat)
            choking[PadMap::OpenHat] = engines[PadMap::OpenHat]->isActive();
        padVel[p] = vel;
        choke[p] = 1.0f;
        choking[p] = false;
        engines[p]->setSettings (resolvePad (pad));
        engines[p]->trigger();
    }

    // PluginProcessor::renderPads
    void renderPads (int start, int end)
    {
        for (int pos = start; pos < end;)
        {
            const int n = std::min (kControlBlock, end - pos);
            mod->advance (modTiming, pos, n);
            for (int p = 0; p < PadMap::numPads; ++p)   // TRIG: pads played by a gate source, on their own
                if (const int trig = static_cast<int> (std::lround (pv (slotIx[static_cast<size_t> (p)][Params::Trig].value))); trig > 0 && mod->fired (trig))
                    triggerPad (p, 0.85f);
            for (int p = 0; p < PadMap::numPads; ++p)
            {
                const auto ps = static_cast<size_t> (p);
                float* l = padBuf[ps * 2].data() + pos;
                float* r = padBuf[ps * 2 + 1].data() + pos;
                auto& e = *engines[ps];
                if (! e.isActive())
                {
                    std::fill (l, l + n, 0.0f);
                    std::fill (r, r + n, 0.0f);
                    lastGainL[ps] = lastGainR[ps] = 0.0f;
                    continue;
                }
                padUsed[ps] = true;
                e.setSettings (resolvePad (p));
                float* m = mono.data() + pos;
                e.render (m, n);
                const float level = resolved (p, Params::Level);
                const float pan = std::clamp (resolved (p, Params::Pan), -1.0f, 1.0f);
                const float angle = (pan + 1.0f) * 3.14159265f * 0.25f;
                const float g = level * level * padVel[ps] * 2.0f;
                const float gl = g * std::cos (angle), gr = g * std::sin (angle);
                const float dl = (gl - lastGainL[ps]) / static_cast<float> (n), dr = (gr - lastGainR[ps]) / static_cast<float> (n);
                float cl = lastGainL[ps], cr = lastGainR[ps], ck = choke[ps];
                const bool ch = choking[ps];
                for (int i = 0; i < n; ++i)
                {
                    cl += dl; cr += dr;
                    if (ch) ck *= 0.9985f;
                    l[i] = m[i] * cl * ck;
                    r[i] = m[i] * cr * ck;
                }
                lastGainL[ps] = gl; lastGainR[ps] = gr; choke[ps] = ck;
                if (ch && ck < 1.0e-4f) { e.reset(); choking[ps] = false; choke[ps] = 1.0f; }
            }
            pos += n;
        }
    }

    void addEvent (int pos, int pad, float vel)
    {
        if (numEvents < static_cast<int> (events.size())) events[static_cast<size_t> (numEvents++)] = { pos, pad, vel };
    }

    void applyLayout (int l)
    {
        layout = l;
        noteMap.fill (-1);
        const int base = l == 1 ? 48 : (l == 2 ? 60 : 36);
        for (int p = 0; p < PadMap::numPads; ++p) noteMap[static_cast<size_t> (base + p)] = static_cast<int8_t> (p);
        if (l != 3) return;
        using namespace PadMap;   // NoteMap::generalMidi
        auto assign = [] (int pad, std::initializer_list<int> notes) { for (int n : notes) noteMap[static_cast<size_t> (n)] = static_cast<int8_t> (pad); };
        assign (Kick, { 35 });
        assign (Crash, { 52, 55, 57 });
        assign (Ride, { 53, 59 });
        assign (PedalHat, { 54, 69, 70, 82 });
        assign (SideStick, { 56, 75, 76, 77, 67, 68 });
        assign (HighTom, { 60, 62, 65 });
        assign (HiMidTom, { 61, 63 });
        assign (LowTom, { 64, 66 });
        assign (OpenHat, { 80, 81 });
        assign (Clap, { 27, 28, 29, 30, 58, 71, 72, 73, 74, 78, 79 });
    }

    void queueHit (int pad, float vel)
    {
        if (numPendingHits < static_cast<int> (pendingHits.size())) pendingHits[static_cast<size_t> (numPendingHits++)] = { 0, pad, vel };
        if (rec && playing && seq->recordHit (pad, 0, static_cast<uint8_t> (std::clamp (vel * 127.0f, 1.0f, 127.0f))))
            recorded += 1.0f;
    }
}

EXPORT(init) void init (float sr)
{
    sampleRate = sr > 0.0f ? sr : 48000.0;
    const auto& specs = Params::specs;
    values.resize (specs.size());
    ranges.resize (specs.size());
    for (size_t i = 0; i < specs.size(); ++i)
    {
        const auto& s = specs[i];
        values[i] = s.def;
        float skew = 1.0f;
        if (s.centre > s.min && s.centre < s.max)
            skew = std::log (0.5f) / std::log ((s.centre - s.min) / (s.max - s.min));
        const bool stepped = s.unit == Params::Unit::Integer || s.unit == Params::Unit::Toggle || s.unit == Params::Unit::Choice;
        ranges[i] = { s.min, s.max, skew, stepped };
    }
    for (int pad = 0; pad < PadMap::numPads; ++pad)
        for (int slot = 0; slot < Params::numPadSlots; ++slot)
            slotIx[static_cast<size_t> (pad)][static_cast<size_t> (slot)] = { Params::padParamIndex (pad, slot), Params::cvSourceIndex (pad, slot), Params::cvDepthIndex (pad, slot) };
    auto ix = [] (const char* id) { return Params::indexOf (id); };
    ixMaster = ix ("master_level"); ixProtect = ix ("master_protect");
    mx.rate = ix ("wb_rate"); mx.sync = ix ("wb_sync"); mx.div = ix ("wb_div");
    mx.smooth = ix ("wb_smooth"); mx.woggle = ix ("wb_woggle"); mx.burst = ix ("wb_burst");
    for (int l = 0; l < 2; ++l)
    {
        const std::string p = l == 0 ? "lfo1_" : "lfo2_";
        auto& a = l == 0 ? mx.lfo1 : mx.lfo2;
        a = { Params::indexOf (p + "shape"), Params::indexOf (p + "rate"), Params::indexOf (p + "sync"), Params::indexOf (p + "div"), Params::indexOf (p + "phase") };
    }

    for (int pad = 0; pad < PadMap::numPads; ++pad)
    {
        engines[static_cast<size_t> (pad)] = PadEngine::create (0x2f6b1a37u * static_cast<uint32_t> (pad + 1));
        engines[static_cast<size_t> (pad)]->prepare (sampleRate);
        for (auto& m : modView[static_cast<size_t> (pad)]) m = -1.0f;
    }
    choke.fill (1.0f);
    mod = new Mod::Engine();
    seq = new dseq::Sequencer();
    applyLayout (3);
    statusBuf.assign (64 + PadMap::numPads * Params::numPadSlots, 0.0f);
}

EXPORT(set_param) void set_param (int i, float v)
{
    if (i >= 0 && i < static_cast<int> (values.size())) values[static_cast<size_t> (i)] = v;
}

EXPORT(hit) void hit (int pad, float vel) { queueHit (pad, vel); }

EXPORT(note_on) void note_on (int note, float vel)
{
    if (note < 0 || note > 127) return;
    const int pad = noteMap[static_cast<size_t> (note)];
    if (pad >= 0) queueHit (pad, vel);
}

EXPORT(set_layout) void set_layout (int l) { applyLayout (std::clamp (l, 0, 3)); }

EXPORT(panic) void panic()
{
    for (auto& e : engines) e->reset();
    choke.fill (1.0f);
    choking.fill (false);
    numPendingHits = 0;
}

// --- sequencer
EXPORT(set_vel) void set_vel (int s, int t, int k, int v)
{
    if (s >= 0 && s < dseq::kPatternSlots && t >= 0 && t < dseq::kSeqTracks && k >= 0 && k < dseq::kSeqSteps)
        seq->patterns[static_cast<size_t> (s)].velocity[t][k] = static_cast<uint8_t> (std::clamp (v, 0, 127));
}
EXPORT(set_prob) void set_prob (int s, int t, int k, int v)
{
    if (s >= 0 && s < dseq::kPatternSlots && t >= 0 && t < dseq::kSeqTracks && k >= 0 && k < dseq::kSeqSteps)
        seq->patterns[static_cast<size_t> (s)].probability[t][k] = static_cast<uint8_t> (std::clamp (v, 0, 100));
}
EXPORT(set_roll) void set_roll (int s, int t, int k, int v)
{
    if (s >= 0 && s < dseq::kPatternSlots && t >= 0 && t < dseq::kSeqTracks && k >= 0 && k < dseq::kSeqSteps)
        seq->patterns[static_cast<size_t> (s)].roll[t][k] = static_cast<uint8_t> (std::clamp (v, 0, dseq::kRollOptions - 1));
}
EXPORT(set_shift) void set_shift (int s, int t, int k, int v)
{
    if (s >= 0 && s < dseq::kPatternSlots && t >= 0 && t < dseq::kSeqTracks && k >= 0 && k < dseq::kSeqSteps)
        seq->patterns[static_cast<size_t> (s)].shift[t][k] = static_cast<int8_t> (std::clamp (v, -dseq::kMaxShift, dseq::kMaxShift));
}
EXPORT(set_len) void set_len (int s, int t, int len)
{
    if (s >= 0 && s < dseq::kPatternSlots && t >= 0 && t < dseq::kSeqTracks)
        seq->patterns[static_cast<size_t> (s)].length[t] = static_cast<uint8_t> (std::clamp (len, 1, dseq::kSeqSteps));
}
EXPORT(set_shuffle) void set_shuffle (int s, int v)
{
    if (s >= 0 && s < dseq::kPatternSlots) seq->patterns[static_cast<size_t> (s)].shuffle = static_cast<uint8_t> (std::clamp (v, 0, 127));
}
EXPORT(select_slot) void select_slot (int s) { seq->selectedSlot = std::clamp (s, 0, dseq::kPatternSlots - 1); }
EXPORT(set_play) void set_play (int on)
{
    if (on && ! playing) ppq = 0.0;
    playing = on != 0;
}
EXPORT(set_rec) void set_rec (int on) { rec = on != 0; }
EXPORT(set_tempo) void set_tempo (float bpm) { tempo = std::clamp (static_cast<double> (bpm), 20.0, 400.0); }
EXPORT(set_mutes) void set_mutes (int mutes, int solos) { muteMask = static_cast<uint32_t> (mutes); soloMask = static_cast<uint32_t> (solos); }
EXPORT(vel_ptr) uint8_t* vel_ptr (int s)
{
    s = std::clamp (s, 0, dseq::kPatternSlots - 1);
    for (int t = 0; t < dseq::kSeqTracks; ++t)
        for (int k = 0; k < dseq::kSeqSteps; ++k)
            velCopy[static_cast<size_t> (t * dseq::kSeqSteps + k)] = seq->patterns[static_cast<size_t> (s)].velocity[t][k].load();
    return velCopy.data();
}

// --- audio
EXPORT(out_l) float* out_l() { return outL.data(); }
EXPORT(out_r) float* out_r() { return outR.data(); }

EXPORT(process) void process (int numSamples)
{
    numSamples = std::clamp (numSamples, 1, kMaxBlock);
    updateModParams();
    padUsed.fill (false);

    dseq::Sequencer::Transport tr;
    tr.ppqPerSample = tempo / 60.0 / sampleRate;
    tr.playing = playing;
    tr.ppq = ppq;
    tr.freeRunning = true;
    tr.playSelected = playing;
    if (playing) ppq += numSamples * tr.ppqPerSample;

    modTiming.sampleRate = sampleRate;
    modTiming.dawPlaying = false;     // no DAW here: DAW sync follows the page's tempo, free
    modTiming.dawPpq = 0.0;
    modTiming.dawBpm = tempo;
    modTiming.drumRunning = playing;
    modTiming.drumPpq = tr.ppq;
    modTiming.drumBpm = tempo;

    uint32_t mutes = muteMask;
    if (soloMask != 0) mutes |= ~soloMask;
    seq->beginBlock (tr, numSamples, dseq::Sequencer::SourceInternal, mutes);

    numEvents = 0;
    for (int i = 0; i < numPendingHits; ++i) addEvent (0, pendingHits[static_cast<size_t> (i)].pad, pendingHits[static_cast<size_t> (i)].vel);
    numPendingHits = 0;
    seq->run (0, numSamples, [numSamples] (int sample, int track, uint8_t velocity)
    {
        addEvent (std::clamp (sample, 0, numSamples - 1), track, static_cast<float> (velocity) / 127.0f);
    });
    if (seq->songFinished.exchange (false)) playing = false;

    for (int i = 1; i < numEvents; ++i)
        for (int j = i; j > 0 && events[static_cast<size_t> (j - 1)].pos > events[static_cast<size_t> (j)].pos; --j)
            std::swap (events[static_cast<size_t> (j - 1)], events[static_cast<size_t> (j)]);

    int pos = 0;
    for (int e = 0; e < numEvents; ++e)
    {
        const auto& ev = events[static_cast<size_t> (e)];
        renderPads (pos, ev.pos);
        triggerPad (ev.pad, ev.vel);
        pos = ev.pos;
    }
    renderPads (pos, numSamples);

    const float master = pv (ixMaster);
    const bool protect = pv (ixProtect) > 0.5f;
    std::fill (outL.begin(), outL.begin() + numSamples, 0.0f);
    std::fill (outR.begin(), outR.begin() + numSamples, 0.0f);
    for (int p = 0; p < PadMap::numPads; ++p)
    {
        const auto ps = static_cast<size_t> (p);
        float peak = 0.0f;
        if (padUsed[ps])
        {
            const float* pl = padBuf[ps * 2].data();
            const float* pr = padBuf[ps * 2 + 1].data();
            for (int i = 0; i < numSamples; ++i)
            {
                outL[static_cast<size_t> (i)] += pl[i];
                outR[static_cast<size_t> (i)] += pr[i];
                peak = std::max ({ peak, std::abs (pl[i]), std::abs (pr[i]) });
            }
        }
        padPeak[ps] = std::max (peak, padPeak[ps] * 0.97f);
    }
    float pkL = 0.0f, pkR = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        float l = outL[static_cast<size_t> (i)] * master, r = outR[static_cast<size_t> (i)] * master;
        if (protect) { l = Dsp::softLimit (l, 0.89f); r = Dsp::softLimit (r, 0.89f); }
        outL[static_cast<size_t> (i)] = l; outR[static_cast<size_t> (i)] = r;
        pkL = std::max (pkL, std::abs (l)); pkR = std::max (pkR, std::abs (r));
    }
    meterL = std::max (pkL, meterL * 0.97f);
    meterR = std::max (pkR, meterR * 0.97f);
}

// status: [0..15] step per track, [16..31] pad peaks, [32] playing slot, [33] recorded hits, [34] playing,
// [35..36] meters L/R, [37..43] modulation sources 1-7, [44..59] hit counters, [64..] modulated value (0-1, -1 none)
// of every pad control
EXPORT(status) float* status()
{
    auto& s = statusBuf;
    for (int t = 0; t < 16; ++t) s[static_cast<size_t> (t)] = static_cast<float> (seq->uiStep[static_cast<size_t> (t)].load());
    for (int p = 0; p < 16; ++p) s[static_cast<size_t> (16 + p)] = padPeak[static_cast<size_t> (p)];
    s[32] = static_cast<float> (seq->uiPlayingSlot.load());
    s[33] = recorded;
    s[34] = playing ? 1.0f : 0.0f;
    s[35] = meterL; s[36] = meterR;
    for (int m = 1; m < Mod::numSources; ++m) s[static_cast<size_t> (36 + m)] = mod->value (m);
    for (int p = 0; p < 16; ++p) s[static_cast<size_t> (44 + p)] = hitCount[static_cast<size_t> (p)];
    for (int p = 0; p < 16; ++p)
        for (int k = 0; k < Params::numPadSlots; ++k)
            s[static_cast<size_t> (64 + p * Params::numPadSlots + k)] = modView[static_cast<size_t> (p)][static_cast<size_t> (k)];
    return s.data();
}
EXPORT(status_len) int status_len() { return static_cast<int> (statusBuf.size()); }

// The WASI libc++ is built with exceptions; this module isn't. operator new's out-of-memory path references
// these: abort instead (it never happens - all memory is allocated in init()).
extern "C" void* __cxa_allocate_exception (unsigned long) { __builtin_trap(); }
extern "C" void __cxa_throw (void*, void*, void (*) (void*)) { __builtin_trap(); }
