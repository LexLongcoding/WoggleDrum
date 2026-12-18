// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "Engines/EngineCatalog.h"
#include "Modulation.h"
#include "PadMap.h"
#include <array>
#include <string>
#include <utility>
#include <vector>

// The sounds of the factory kits. A voice is an engine plus the values of its controls (by parameter suffix,
// e.g. "pl_morph"), including CV assignments ("pl_morph_cvs" = a Mod::Source, "pl_morph_cvd" = depth).
// Anything a voice doesn't set is at the control's neutral default. INIT is the default kit: every pad sounds
// like its Groove Agent / General MIDI drum.
namespace Kits
{
    using Values = std::vector<std::pair<std::string, float>>;

    struct Voice
    {
        std::string engine;   // empty: the pad keeps its INIT voice
        Values values;
    };

    inline float valueIn (const Voice& v, const std::string& suffix, float fallback)
    {
        if (suffix == "engine")
        {
            const int e = Engines::indexOf (v.engine.c_str());
            return e >= 0 ? static_cast<float> (e) : fallback;
        }
        for (const auto& [k, x] : v.values)
            if (k == suffix) return x;
        return fallback;
    }

    struct Lfo { float shape, rate, sync, div, phase; };
    struct ModSetup
    {
        float wbRate = 2.0f, wbSync = Mod::DrumClock, wbDiv = 6, wbSmooth = 0.4f, wbWoggle = 0.5f, wbBurst = 0.3f;
        Lfo lfo1 { Mod::Sine, 0.5f, Mod::Free, 2, 0.0f };
        Lfo lfo2 { Mod::Triangle, 1.0f, Mod::DrumClock, 4, 0.0f };
    };

    inline const ModSetup& defaultModulation() { static const ModSetup m; return m; }

    // CV shorthand: cv ("pl_morph", Mod::Smooth, 0.3f) -> both entries
    inline Values cv (const char* suffix, int source, float depth)
    {
        return { { std::string (suffix) + "_cvs", static_cast<float> (source) }, { std::string (suffix) + "_cvd", depth } };
    }
    inline Values operator+ (Values a, const Values& b) { a.insert (a.end(), b.begin(), b.end()); return a; }

    //==========================================================================
    // INIT: the Groove Agent / GM layout. Levels are matched so every pad sits at a similar loudness.
    inline const std::array<Voice, PadMap::numPads>& defaultKit()
    {
        static const std::array<Voice, PadMap::numPads> kit {{
            { "PLAITS BASS DRUM", { { "pl_note", 31 }, { "pl_harm", 0.4f }, { "pl_timbre", 0.45f }, { "pl_morph", 0.5f }, { "level", 0.66f } } },
            { "BRAIDS DRUM",      { { "b_pitch", 76 }, { "b_timbre", 0.12f }, { "b_color", 0.6f }, { "level", 0.55f }, { "pan", 0.1f } } },
            { "PLAITS SNARE",     { { "pl_note", 54 }, { "pl_harm", 0.55f }, { "pl_timbre", 0.45f }, { "pl_morph", 0.42f }, { "level", 0.89f } } },
            { "PLAITS PARTICLE",  { { "pl_note", 74 }, { "pl_harm", 0.35f }, { "pl_timbre", 0.85f }, { "pl_morph", 0.72f }, { "pl_decay", 0.14f }, { "pl_colour", 0.55f }, { "level", 0.81f } } },
            { "PEAKS SD",         { { "pk_1", 0.55f }, { "pk_2", 0.55f }, { "pk_3", 0.6f }, { "pk_4", 0.4f }, { "level", 0.79f } } },
            { "PEAKS BD",         { { "pk_1", 1.0f }, { "pk_2", 0.45f }, { "pk_3", 0.55f }, { "pk_4", 0.45f }, { "level", 0.48f }, { "pan", -0.35f } } },
            { "PLAITS HI-HAT",    { { "pl_note", 64 }, { "pl_harm", 0.55f }, { "pl_timbre", 0.55f }, { "pl_morph", 0.2f }, { "level", 0.85f }, { "pan", 0.2f } } },
            { "PLAITS BASS DRUM", { { "pl_note", 41 }, { "pl_harm", 0.2f }, { "pl_timbre", 0.45f }, { "pl_morph", 0.55f }, { "level", 0.62f }, { "pan", -0.2f } } },
            { "BRAIDS CYMB",      { { "b_pitch", 84 }, { "b_timbre", 0.7f }, { "b_color", 0.45f }, { "b_advca", 1 }, { "b_dec", 4 }, { "level", 1.00f }, { "pan", 0.2f } } },
            { "BRAIDS KICK",      { { "b_pitch", 43 }, { "b_timbre", 0.45f }, { "b_color", 0.45f }, { "level", 0.54f }, { "pan", -0.05f } } },
            { "PLAITS HI-HAT",    { { "pl_note", 64 }, { "pl_harm", 0.55f }, { "pl_timbre", 0.5f }, { "pl_morph", 0.55f }, { "level", 0.57f }, { "pan", 0.2f } } },
            { "BRAIDS KICK",      { { "b_pitch", 47 }, { "b_timbre", 0.42f }, { "b_color", 0.5f }, { "level", 0.59f }, { "pan", 0.1f } } },
            { "PLAITS BASS DRUM", { { "pl_note", 52 }, { "pl_out", 1 }, { "pl_harm", 0.25f }, { "pl_timbre", 0.5f }, { "pl_morph", 0.5f }, { "level", 0.58f }, { "pan", 0.25f } } },
            { "BRAIDS CYMB",      { { "b_pitch", 66 }, { "b_timbre", 0.75f }, { "b_color", 0.65f }, { "b_advca", 1 }, { "b_dec", 11 }, { "level", 0.52f }, { "pan", -0.3f } } },
            { "PLAITS MODAL",     { { "pl_note", 57 }, { "pl_harm", 0.35f }, { "pl_timbre", 0.45f }, { "pl_morph", 0.28f }, { "level", 0.71f }, { "pan", 0.35f } } },
            { "PLAITS HI-HAT",    { { "pl_note", 70 }, { "pl_out", 1 }, { "pl_harm", 0.3f }, { "pl_timbre", 0.6f }, { "pl_morph", 0.78f }, { "level", 0.42f }, { "pan", 0.35f } } },
        }};
        return kit;
    }

    //==========================================================================
    struct Kit
    {
        std::string name;
        std::string description;
        std::array<Voice, PadMap::numPads> pads;   // engine "" = INIT voice
        ModSetup mod;
        Values bus;                                // global parameters by full ID ("master_level")
    };

    const std::vector<Kit>& factoryKits();   // Kits.cpp: the 15 factory kits (INIT is separate)
}
