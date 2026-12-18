// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <array>
#include <cstddef>

// Every sound a pad can be assigned. Each one is the original Mutable Instruments code (ThirdParty/eurorack),
// run at the module's own sample rate (Braids 96 kHz, Plaits and Peaks 48 kHz) and resampled to the host's.
// The list order is the order in the engine menus; saved sessions store the index, so only append.
namespace Engines
{
    enum class Family : int { Braids = 0, Plaits, Peaks };

    struct Info
    {
        const char* name;        // "PLAITS BASS DRUM"
        const char* shortName;   // "BASS DRUM" (menus group by module)
        Family family;
        int code;                // braids::MacroOscillatorShape / plaits engine index / peaks drum (0 BD, 1 SD, 2 FM, 3 HH)
        // What the module's knobs do in this model (the panel name stays underneath, e.g. "DECAY" over "TIMBRE").
        // Braids: TIMBRE, COLOR. Plaits: HARMONICS, TIMBRE, MORPH. Peaks: knobs 1-4 (nullptr = not used).
        const char* knob[4];
        const char* description;
    };

    // braids::MacroOscillatorShape values of the five percussion shapes (braids/settings.h)
    constexpr int kBraidsBell = 32, kBraidsDrum = 33, kBraidsKick = 34, kBraidsCymbal = 35, kBraidsSnare = 36;

    constexpr std::array<Info, 17> all {{
        { "BRAIDS BELL",   "BELL", Family::Braids, kBraidsBell,   { "DAMPING", "INHARM", nullptr, nullptr },
          "Additive synthesis bell (STRUCK BELL)." },
        { "BRAIDS DRUM",   "DRUM", Family::Braids, kBraidsDrum,   { "DAMPING", "BRIGHT", nullptr, nullptr },
          "Metallic drum built from additive partials (STRUCK DRUM)." },
        { "BRAIDS KICK",   "KICK", Family::Braids, kBraidsKick,   { "DECAY", "TONE", nullptr, nullptr },
          "TR-808 style bass drum." },
        { "BRAIDS CYMB",   "CYMB", Family::Braids, kBraidsCymbal, { "CUTOFF", "NOISE", nullptr, nullptr },
          "Cymbal: digital noise and square waves. PITCH also shortens the decay." },
        { "BRAIDS SNAR",   "SNAR", Family::Braids, kBraidsSnare,  { "TONE", "SNAPPY", nullptr, nullptr },
          "TR-808 style snare drum." },

        { "PLAITS GRANULAR",  "GRANULAR",  Family::Plaits, 16, { "RANDOM", "DENSITY", "GRAIN" },
          "Granular cloud of sawtooth / sine grains (swarm)." },
        { "PLAITS NOISE",     "NOISE",     Family::Plaits, 17, { "LP-BP-HP", "CLOCK", "RESONANCE" },
          "Clocked noise through a resonant filter." },
        { "PLAITS PARTICLE",  "PARTICLE",  Family::Plaits, 18, { "RANDOM", "DENSITY", "FILTER" },
          "Dust / particle noise through resonators or all-pass filters." },
        { "PLAITS STRING",    "STRING",    Family::Plaits, 19, { "MATERIAL", "BRIGHT", "DECAY" },
          "Extended Karplus-Strong string." },
        { "PLAITS MODAL",     "MODAL",     Family::Plaits, 20, { "MATERIAL", "BRIGHT", "DECAY" },
          "Modal resonator." },
        { "PLAITS BASS DRUM", "BASS DRUM", Family::Plaits, 21, { "PUNCH", "BRIGHT", "DECAY" },
          "Analog kick emulation. AUX: a different, oscillator-based kick." },
        { "PLAITS SNARE",     "SNARE",     Family::Plaits, 22, { "SNAPPY", "TONE", "DECAY" },
          "Analog snare emulation. AUX: FM sine oscillators and filtered noise." },
        { "PLAITS HI-HAT",    "HI-HAT",    Family::Plaits, 23, { "NOISINESS", "TONE", "DECAY" },
          "Analog hi-hat emulation. AUX: a different set of ring-modulated square oscillators." },

        { "PEAKS BD",      "BASS DRUM",  Family::Peaks, 0, { "FREQ", "PUNCH", "TONE", "DECAY" },
          "Peaks drum mode, channel 1: analog bass drum." },
        { "PEAKS SD",      "SNARE DRUM", Family::Peaks, 1, { "FREQ", "TONE", "SNAPPY", "DECAY" },
          "Peaks drum mode, channel 2: analog snare drum." },
        { "PEAKS FM DRUM", "FM DRUM",    Family::Peaks, 2, { "FREQ", "FM", "DECAY", "NOISE" },
          "Peaks' FM drum generator (also in the Peaks source)." },
        { "PEAKS HI-HAT",  "HI-HAT",     Family::Peaks, 3, { nullptr, nullptr, nullptr, nullptr },
          "Peaks' 808-style hi-hat (also in the Peaks source). It has no controls on the module." },
    }};

    constexpr int numEngines = static_cast<int> (all.size());

    inline const Info& get (int index)
    {
        return all[static_cast<std::size_t> (index < 0 ? 0 : (index >= numEngines ? numEngines - 1 : index))];
    }

    inline const char* familyName (Family f)
    {
        switch (f)
        {
            case Family::Braids: return "BRAIDS";
            case Family::Plaits: return "PLAITS";
            case Family::Peaks:  return "PEAKS";
        }
        return "";
    }

    // index of an engine by name ("PLAITS BASS DRUM"), -1 if unknown
    inline int indexOf (const char* name)
    {
        for (int i = 0; i < numEngines; ++i)
        {
            const char* a = all[static_cast<std::size_t> (i)].name;
            const char* b = name;
            while (*a != 0 && *a == *b) { ++a; ++b; }
            if (*a == 0 && *b == 0) return i;
        }
        return -1;
    }
}
