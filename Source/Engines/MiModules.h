// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "PadEngine.h"
#include <cstddef>

// One file per Mutable Instruments module (BraidsModule.cpp, PlaitsModule.cpp, PeaksModule.cpp): the modules'
// resource headers define the same macro names with different values, so they never share a translation unit.
// Each module object is built in zeroed memory (the firmware's state lives in BSS on the hardware).
namespace MiModules
{
    struct Braids;
    struct Plaits;
    struct Peaks;

    constexpr double braidsRate = 96000.0, plaitsRate = 48000.0, peaksRate = 48000.0;
    constexpr size_t braidsBlock = 24, plaitsBlock = 12, peaksBlock = 16;

    Braids* createBraids (uint32_t seed);
    void destroy (Braids*);
    // renders braidsBlock samples, exactly as braids.cc's RenderBlock; `trigger` is consumed (set false)
    void render (Braids*, const PadEngine::Settings&, int shape, bool& trigger, float* out);

    Plaits* createPlaits();
    void destroy (Plaits*);
    void render (Plaits*, const PadEngine::Settings&, int engine, bool& trigger, float* out);   // plaitsBlock samples
    bool gateOpen (const Plaits*);   // trigger gate still high

    Peaks* createPeaks();
    void destroy (Peaks*);
    void render (Peaks*, const PadEngine::Settings&, int drum, bool& trigger, float* out);      // peaksBlock samples
    bool gateOpen (const Peaks*);
}
