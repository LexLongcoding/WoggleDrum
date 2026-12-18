// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <cstdint>
#include <memory>

// One pad's sound source: a Braids macro oscillator, a Plaits voice and the Peaks drum generators, all built
// from the unmodified Mutable Instruments code, of which the pad plays one at a time (its assigned engine).
// Each module runs at its own sample rate with its own block size, exactly as on the hardware, and a
// windowed-sinc resampler converts to the host rate. No allocation after create(); audio thread only.
//
// This header has no Mutable Instruments includes (their macros stay out of the JUCE code).
class PadEngine
{
public:
    // Everything the modules' knobs, CV inputs and hidden settings control, in the modules' own units.
    struct Settings
    {
        int engine = 0;            // Engines::all index

        // Braids (braids.cc RenderBlock): pitch = MIDI note * 128, parameters 0-32767, settings 0-15 etc.
        int32_t braidsPitch = 60 << 7;
        int32_t braidsTimbre = 16384, braidsColor = 16384;
        int adAttack = 0, adDecay = 0, adFm = 0, adTimbre = 0, adColor = 0;   // 0-15
        bool adVca = false;
        int bits = 6, rate = 6;     // 0-6 (2 bit .. 16 bit, 4 kHz .. 96 kHz)
        int signature = 0;          // 0-4
        int drift = 0;              // 0-4

        // Plaits (plaits::Patch): note in semitones (69 = A440), others 0-1, attenuverters -1..1
        float note = 48.0f, harmonics = 0.5f, timbre = 0.5f, morph = 0.5f;
        float fmAmount = 0.0f, timbreAmount = 0.0f, morphAmount = 0.0f;
        float decay = 0.5f, lpgColour = 0.5f;
        bool aux = false;           // AUX output instead of OUT

        // Peaks drum knobs, 0-65535
        uint16_t peaks[4] = { 32768, 32768, 32768, 32768 };
    };

    static std::unique_ptr<PadEngine> create (uint32_t seed);   // seed: Braids' signature waveshaper
    ~PadEngine();

    void prepare (double hostSampleRate);
    void reset();                                  // silence at once (all sound off)
    void setSettings (const Settings&);            // per control block
    void trigger();                                // a hit at the next native sample
    void render (float* out, int numSamples);      // mono, host rate, -1..1 (adds nothing, overwrites)
    bool isActive() const;                         // false once a hit has died away (skip rendering)

    // what the pad is actually playing (for the editor)
    int currentEngine() const;

    struct Impl;

private:
    PadEngine() = default;
    Impl* impl = nullptr;
};
