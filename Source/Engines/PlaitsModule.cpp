// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Plaits, as plaits/plaits.cc runs it: one Voice, 16 KB of shared engine RAM, rendered 12 samples at a time
// at 48 kHz from a Patch (the knobs) and Modulations (the CV inputs). The pad is a gate into TRIG and nothing
// else is patched, so the internal decay envelope drives the FM / TIMBRE / MORPH attenuverters and the
// low-pass gate pings, exactly as on the module with only TRIG connected.

#include "MiModules.h"
#include "plaits/dsp/voice.h"

#include <cstring>
#include <new>

struct MiModules::Plaits
{
    plaits::Voice voice;
    char shared_buffer[16384];   // plaits.cc
    plaits::Patch patch;
    plaits::Modulations modulations;
    int triggerBlocks;
};

MiModules::Plaits* MiModules::createPlaits()
{
    void* mem = ::operator new (sizeof (Plaits));
    std::memset (mem, 0, sizeof (Plaits));
    auto* p = new (mem) Plaits;
    stmlib::BufferAllocator allocator (p->shared_buffer, 16384);
    p->voice.Init (&allocator);
    return p;
}

void MiModules::destroy (Plaits* p)
{
    if (p == nullptr) return;
    p->~Plaits();
    ::operator delete (static_cast<void*> (p));
}

bool MiModules::gateOpen (const Plaits* p) { return p->triggerBlocks > 0; }

void MiModules::render (Plaits* p, const PadEngine::Settings& s, int engine, bool& trigger, float* out)
{
    auto& patch = p->patch;
    patch.engine = engine;
    patch.note = s.note;
    patch.harmonics = s.harmonics;
    patch.timbre = s.timbre;
    patch.morph = s.morph;
    patch.frequency_modulation_amount = s.fmAmount;
    patch.timbre_modulation_amount = s.timbreAmount;
    patch.morph_modulation_amount = s.morphAmount;
    patch.decay = s.decay;
    patch.lpg_colour = s.lpgColour;

    auto& m = p->modulations;
    m.engine = 0.0f;
    m.note = 0.0f;
    m.frequency = 0.0f;
    m.harmonics = 0.0f;
    m.timbre = 0.0f;
    m.morph = 0.0f;
    m.level = 0.0f;
    m.frequency_patched = false;
    m.timbre_patched = false;
    m.morph_patched = false;
    m.trigger_patched = true;
    m.level_patched = false;

    if (trigger)
    {
        // a 2 ms gate (8 blocks of 12 samples at 48 kHz), low for at least one block first so a fast
        // retrigger is still a rising edge
        p->triggerBlocks = 9;
        trigger = false;
    }
    m.trigger = (p->triggerBlocks > 0 && p->triggerBlocks < 9) ? 1.0f : 0.0f;
    if (p->triggerBlocks > 0) --p->triggerBlocks;

    plaits::Voice::Frame frames[plaitsBlock];
    p->voice.Render (patch, m, frames, plaitsBlock);
    for (size_t i = 0; i < plaitsBlock; ++i)
        out[i] = static_cast<float> (s.aux ? frames[i].aux : frames[i].out) * (1.0f / 32768.0f);
}
