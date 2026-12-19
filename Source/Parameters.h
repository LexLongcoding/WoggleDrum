// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "PadMap.h"
#include "Engines/EngineCatalog.h"
#include <array>
#include <string>
#include <vector>

// Single source of truth for every parameter. The processor builds its APVTS layout from this table; the
// editor uses it for knob labels and grouping; patches and MIDI CC learn save by these IDs.
//
// Each pad has the same set: its ENGINE, LEVEL / PAN / SEND, the controls of all three modules (only the
// assigned module's are used and shown), and for every one of those a CV assignment: a source (a Woggle Bug or
// LFO output) and a depth. Parameter IDs are "<pad key>_<suffix>", e.g. "kick_pl_harm", "kick_pl_harm_cvs".
namespace Params
{
    enum class Unit { Percent, Hz, Time, Semitones, Ratio, Integer, Toggle, Bipolar, Decibels, Milliseconds,
                      Width, Choice, Note, Pan, Depth };

    struct Spec
    {
        const char* id;      // APVTS parameter ID (also the CC-map key)
        const char* name;    // full name shown to the host
        const char* knob;    // short knob label
        float min, max;
        float centre;        // skew centre; <= 0 means linear
        float def;
        Unit unit;
        const char* const* choices = nullptr;   // Unit::Choice
        int numChoices = 0;
        bool automatable = true;
        int pad = -1;        // pad this belongs to, -1 for global
        int slot = -1;       // pad parameters: index into padParams
        int cvOf = -1;       // CV source / depth: index (in specs) of the parameter it modulates
        bool cvDepth = false;
        int version = 1;     // JUCE ParameterID version hint: parameters added after 1.1.0 have 2
    };

    // The per-pad parameter set (in display order).
    struct PadParam
    {
        const char* suffix;
        const char* name;          // "Braids Timbre"
        const char* knob;          // panel label ("TIMBRE")
        float min, max, centre, def;
        Unit unit;
        int family;                // -1 common, else Engines::Family
        bool modulatable;
        const char* const* choices = nullptr;
        int numChoices = 0;
        int version = 1;
    };

    // index of each pad parameter in padParams
    enum PadSlot : int
    {
        Engine = 0, Level, Pan,
        BPitch, BTimbre, BColor, BAttack, BDecay, BAdFm, BAdTimbre, BAdColor, BAdVca, BBits, BRate, BSign, BDrift,
        PNote, PHarm, PTimbre, PMorph, PFm, PTimbreMod, PMorphMod, PDecay, PColour, POut,
        K1, K2, K3, K4,
        Trig,                // TRIG: a gate source that plays the pad by itself (Mod::Trigger), not a knob
        numPadSlots
    };

    const std::vector<PadParam>& padParams();

    // Groups (in display order) - the ID prefix before the first '_'. The first 16 are the pads.
    struct Group { const char* prefix; const char* title; };
    const std::vector<Group>& groups();

    const std::vector<Spec>& all();

    // the parameter list
    inline const std::vector<Spec>& specs = all();
    inline const int numParams = static_cast<int> (all().size());

    int indexOf (const std::string& id);                 // -1 if unknown
    int padParamIndex (int pad, int slot);               // index in specs
    int cvSourceIndex (int pad, int slot);               // -1 if the slot isn't modulatable
    int cvDepthIndex (int pad, int slot);
    std::string padId (int pad, const char* suffix);

    // labels for the knobs of the assigned engine ("DECAY" for Braids KICK's TIMBRE); nullptr if the slot isn't
    // used by that engine
    const char* knobLabel (int engine, int slot);
    // the panel name, for the second line ("TIMBRE")
    const char* panelLabel (int slot);
    // the slots shown for an engine, in display order (rack view: the first few)
    std::vector<int> slotsFor (int engine, bool compact);

    const char* const* engineNames();
}
