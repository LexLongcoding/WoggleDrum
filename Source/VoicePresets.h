// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "Kits.h"
#include "Parameters.h"
#include <set>
#include <string>
#include <vector>

// Voice presets: one pad's sound - its engine, every control and every CV routing - without its LEVEL and PAN,
// so loading one keeps your mix. A preset isn't tied to a pad: any preset loads into any pad.
//
// Factory voices are every voice of the factory kits (INIT and the 15 kits), named "KIT // PAD" and grouped by
// drum type. Your own are .wdvoice files in the user folder (VoiceFiles in PluginProcessor).
namespace VoicePresets
{
    struct Preset
    {
        std::string name;        // "808 DAWN // KICK"
        std::string category;    // "KICKS"
        Kits::Voice voice;
    };

    constexpr const char* categories[] = { "KICKS", "SNARES", "CLAPS", "SIDE STICKS", "TOMS", "HATS", "CYMBALS" };

    inline const char* categoryForPad (int pad)
    {
        using namespace PadMap;
        switch (pad)
        {
            case Kick: return "KICKS";
            case Snare: case Snare2: return "SNARES";
            case Clap: return "CLAPS";
            case SideStick: return "SIDE STICKS";
            case ClosedHat: case PedalHat: case OpenHat: return "HATS";
            case Crash: case Ride: return "CYMBALS";
            default: return "TOMS";
        }
    }

    // a voice's settings in a stable text form (to drop duplicates)
    inline std::string fingerprint (const Kits::Voice& v)
    {
        std::string f = v.engine;
        for (const auto& pp : Params::padParams())
        {
            const std::string s (pp.suffix);
            if (s == "engine" || s == "level" || s == "pan" || s == "trig") continue;
            f += "|" + std::to_string (Kits::valueIn (v, s, pp.def));
            if (pp.modulatable)
                f += "," + std::to_string (Kits::valueIn (v, s + "_cvs", 0.0f)) + "," + std::to_string (Kits::valueIn (v, s + "_cvd", 0.5f));
        }
        return f;
    }

    inline const std::vector<Preset>& factory()
    {
        static const std::vector<Preset> list = []
        {
            std::vector<Preset> out;
            std::set<std::string> seen;
            auto add = [&] (const std::string& kit, int pad, const Kits::Voice& v)
            {
                if (v.engine.empty() || ! seen.insert (fingerprint (v)).second) return;
                std::string padName = PadMap::names[static_cast<size_t> (pad)];
                for (auto& c : padName) c = static_cast<char> (std::toupper (static_cast<unsigned char> (c)));
                out.push_back ({ kit + " // " + padName, categoryForPad (pad), v });
            };
            for (int p = 0; p < PadMap::numPads; ++p)
                add ("INIT", p, Kits::defaultKit()[static_cast<size_t> (p)]);
            for (const auto& kit : Kits::factoryKits())
                for (int p = 0; p < PadMap::numPads; ++p)
                    add (kit.name, p, kit.pads[static_cast<size_t> (p)]);
            return out;
        }();
        return list;
    }
}
