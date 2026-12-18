// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include "Kits.h"
#include "Parameters.h"
#include <string>
#include <utility>
#include <vector>

// Factory patches = INIT (every parameter at its default: the Groove Agent / GM kit) + the 15 kits in Kits.cpp,
// written out as parameter values. A kit voice sets the whole pad (engine, every control, every CV assignment;
// what it doesn't mention is at the control's neutral value), and the kit's modulation and bus settings.
namespace FactoryPatches
{
    struct Patch
    {
        std::string name;
        std::string description;
        std::vector<std::pair<std::string, float>> values;
    };

    inline std::vector<std::pair<std::string, float>> valuesFor (const Kits::Kit& kit)
    {
        std::vector<std::pair<std::string, float>> out;
        const auto& pps = Params::padParams();
        for (int pad = 0; pad < PadMap::numPads; ++pad)
        {
            const auto& voice = kit.pads[static_cast<size_t> (pad)];
            if (voice.engine.empty())
                continue;   // INIT voice: defaults
            for (int slot = 0; slot < Params::numPadSlots; ++slot)
            {
                const auto& pp = pps[static_cast<size_t> (slot)];
                out.emplace_back (Params::padId (pad, pp.suffix), Kits::valueIn (voice, pp.suffix, pp.def));
                if (pp.modulatable)
                {
                    out.emplace_back (Params::padId (pad, pp.suffix) + "_cvs", Kits::valueIn (voice, std::string (pp.suffix) + "_cvs", 0.0f));
                    out.emplace_back (Params::padId (pad, pp.suffix) + "_cvd", Kits::valueIn (voice, std::string (pp.suffix) + "_cvd", 0.5f));
                }
            }
        }
        const auto& m = kit.mod;
        out.insert (out.end(), { { "wb_rate", m.wbRate }, { "wb_sync", m.wbSync }, { "wb_div", m.wbDiv },
                                 { "wb_smooth", m.wbSmooth }, { "wb_woggle", m.wbWoggle }, { "wb_burst", m.wbBurst } });
        for (int l = 0; l < 2; ++l)
        {
            const auto& lp = l == 0 ? m.lfo1 : m.lfo2;
            const std::string p = l == 0 ? "lfo1_" : "lfo2_";
            out.insert (out.end(), { { p + "shape", lp.shape }, { p + "rate", lp.rate }, { p + "sync", lp.sync },
                                     { p + "div", lp.div }, { p + "phase", lp.phase } });
        }
        for (const auto& v : kit.bus)   // only what this version still has (the output level)
            if (Params::indexOf (v.first) >= 0)
                out.push_back (v);
        return out;
    }

    inline const std::vector<Patch>& all()
    {
        static const std::vector<Patch> patches = []
        {
            std::vector<Patch> p;
            p.push_back ({ "INIT", "The Groove Agent / General MIDI kit: every pad sounds like its GM drum.", {} });
            for (const auto& kit : Kits::factoryKits())
                p.push_back ({ kit.name, kit.description, valuesFor (kit) });
            return p;
        }();
        return patches;
    }
}
