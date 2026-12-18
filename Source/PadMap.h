// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <array>

// 16 pads laid out like Steinberg Groove Agent's pads / the General MIDI drum map: pad 1 is note 36 (C1) at the
// bottom-left, counting up chromatically to pad 16 = note 51 (D#2) at the top-right, and every pad is named
// after (and by default sounds like) its General MIDI drum. Any pad can be given any engine.
//
//   top      | 48 Hi-Mid Tom    | 49 Crash      | 50 High Tom        | 51 Ride        |
//            | 44 Pedal Hat     | 45 Low Tom    | 46 Open Hat        | 47 Low-Mid Tom |
//            | 40 Snare 2       | 41 Low Floor  | 42 Closed Hat      | 43 High Floor  |
//   bottom   | 36 Kick          | 37 Side Stick | 38 Snare           | 39 Hand Clap   |
namespace PadMap
{
    constexpr int numPads = 16;
    constexpr int firstNote = 36;   // pad p = note firstNote + p

    enum PadIndex : int
    {
        Kick = 0, SideStick, Snare, Clap,
        Snare2, LowFloorTom, ClosedHat, HighFloorTom,
        PedalHat, LowTom, OpenHat, LowMidTom,
        HiMidTom, Crash, HighTom, Ride
    };

    constexpr std::array<const char*, numPads> names {{
        "Kick", "Side Stick", "Snare", "Hand Clap",
        "Snare 2", "Low Floor Tom", "Closed Hat", "High Floor Tom",
        "Pedal Hat", "Low Tom", "Open Hat", "Low-Mid Tom",
        "Hi-Mid Tom", "Crash", "High Tom", "Ride" }};

    // parameter-ID prefix of each pad (saved in sessions and patches: never change)
    constexpr std::array<const char*, numPads> keys {{
        "kick", "stick", "snare", "clap",
        "snare2", "lftom", "chh", "hftom",
        "phh", "ltom", "ohh", "lmtom",
        "hmtom", "crash", "htom", "ride" }};
}
