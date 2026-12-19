// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Parameters.h"
#include "Kits.h"
#include "Modulation.h"
#include <deque>
#include <map>

namespace Params
{
    namespace
    {
        const char* const bitsNames[] = { "2 BIT", "3 BIT", "4 BIT", "6 BIT", "8 BIT", "12 BIT", "16 BIT" };
        const char* const rateNames[] = { "4 KHZ", "8 KHZ", "16 KHZ", "24 KHZ", "32 KHZ", "48 KHZ", "96 KHZ" };
        const char* const outNames[]  = { "OUT", "AUX" };

        using U = Unit;
        constexpr int B = static_cast<int> (Engines::Family::Braids);
        constexpr int P = static_cast<int> (Engines::Family::Plaits);
        constexpr int K = static_cast<int> (Engines::Family::Peaks);
    }

    const char* const* engineNames()
    {
        static const auto names = []
        {
            std::array<const char*, Engines::numEngines> n {};
            for (int i = 0; i < Engines::numEngines; ++i) n[static_cast<size_t> (i)] = Engines::all[static_cast<size_t> (i)].name;
            return n;
        }();
        return names.data();
    }

    const std::vector<PadParam>& padParams()
    {
        static const std::vector<PadParam> list = []
        {
            std::vector<PadParam> v {
                { "engine", "Engine", "ENGINE", 0.0f, static_cast<float> (Engines::numEngines - 1), 0.0f, 0.0f, U::Choice, -1, false, engineNames(), Engines::numEngines },
                { "level",  "Level",  "LEVEL",  0.0f, 1.0f, 0.0f, 0.8f, U::Percent, -1, true },
                { "pan",    "Pan",    "PAN",   -1.0f, 1.0f, 0.0f, 0.0f, U::Pan, -1, true },

                // Braids: the two parameter knobs plus the module's own settings menu (BITS, RATE, the AD
                // envelope and its routings, SIGN, DRFT)
                { "b_pitch", "Braids Pitch",    "PITCH",  12.0f, 108.0f, 0.0f, 48.0f, U::Note, B, true },
                { "b_timbre","Braids Timbre",   "TIMBRE", 0.0f, 1.0f, 0.0f, 0.5f, U::Percent, B, true },
                { "b_color", "Braids Color",    "COLOR",  0.0f, 1.0f, 0.0f, 0.5f, U::Percent, B, true },
                { "b_atk",   "Braids AD Attack","AD ATK", 0.0f, 15.0f, 0.0f, 0.0f, U::Integer, B, true },
                { "b_dec",   "Braids AD Decay", "AD DEC", 0.0f, 15.0f, 0.0f, 7.0f, U::Integer, B, true },
                { "b_adfm",  "Braids AD > FM",  "AD>FM",  0.0f, 15.0f, 0.0f, 0.0f, U::Integer, B, true },
                { "b_adtim", "Braids AD > Timbre","AD>TIM",0.0f, 15.0f, 0.0f, 0.0f, U::Integer, B, true },
                { "b_adcol", "Braids AD > Color","AD>COL",0.0f, 15.0f, 0.0f, 0.0f, U::Integer, B, true },
                { "b_advca", "Braids AD > VCA", "AD>VCA", 0.0f, 1.0f, 0.0f, 0.0f, U::Toggle, B, true },
                { "b_bits",  "Braids Bits",     "BITS",   0.0f, 6.0f, 0.0f, 6.0f, U::Choice, B, true, bitsNames, 7 },
                { "b_rate",  "Braids Rate",     "RATE",   0.0f, 6.0f, 0.0f, 6.0f, U::Choice, B, true, rateNames, 7 },
                { "b_sign",  "Braids Signature","SIGN",   0.0f, 4.0f, 0.0f, 0.0f, U::Integer, B, true },
                { "b_drift", "Braids Drift",    "DRIFT",  0.0f, 4.0f, 0.0f, 0.0f, U::Integer, B, true },

                // Plaits: the knobs, the three attenuverters (with only TRIG patched they set how much the
                // internal decay envelope moves FREQ / TIMBRE / MORPH), and the hidden LPG settings
                { "pl_note",  "Plaits Frequency", "FREQ",      12.0f, 108.0f, 0.0f, 48.0f, U::Note, P, true },
                { "pl_harm",  "Plaits Harmonics", "HARMONICS", 0.0f, 1.0f, 0.0f, 0.5f, U::Percent, P, true },
                { "pl_timbre","Plaits Timbre",    "TIMBRE",    0.0f, 1.0f, 0.0f, 0.5f, U::Percent, P, true },
                { "pl_morph", "Plaits Morph",     "MORPH",     0.0f, 1.0f, 0.0f, 0.5f, U::Percent, P, true },
                { "pl_fm",    "Plaits FM Attenuverter",     "FM ENV",  -1.0f, 1.0f, 0.0f, 0.0f, U::Bipolar, P, true },
                { "pl_tmod",  "Plaits Timbre Attenuverter", "TIMB ENV",-1.0f, 1.0f, 0.0f, 0.0f, U::Bipolar, P, true },
                { "pl_mmod",  "Plaits Morph Attenuverter",  "MORPH ENV",-1.0f, 1.0f, 0.0f, 0.0f, U::Bipolar, P, true },
                { "pl_decay", "Plaits LPG Decay", "DECAY",     0.0f, 1.0f, 0.0f, 0.5f, U::Percent, P, true },
                { "pl_colour","Plaits LPG Colour","LPG COLOR", 0.0f, 1.0f, 0.0f, 0.5f, U::Percent, P, true },
                { "pl_out",   "Plaits Output",    "OUTPUT",    0.0f, 1.0f, 0.0f, 0.0f, U::Choice, P, true, outNames, 2 },

                // Peaks: the four knobs of a drum channel
                { "pk_1", "Peaks Knob 1", "KNOB 1", 0.0f, 1.0f, 0.0f, 0.5f, U::Percent, K, true },
                { "pk_2", "Peaks Knob 2", "KNOB 2", 0.0f, 1.0f, 0.0f, 0.5f, U::Percent, K, true },
                { "pk_3", "Peaks Knob 3", "KNOB 3", 0.0f, 1.0f, 0.0f, 0.5f, U::Percent, K, true },
                { "pk_4", "Peaks Knob 4", "KNOB 4", 0.0f, 1.0f, 0.0f, 0.5f, U::Percent, K, true },

                // TRIG: the pad also plays on every rising edge of a Woggle Bug gate or an LFO cycle, on its own -
                // no sequencer, DAW or MIDI needed (added in 1.2.0, hence version 2)
                { "trig", "Trigger Source", "TRIG", 0.0f, static_cast<float> (Mod::numTriggers - 1), 0.0f, 0.0f, U::Choice, -1, false,
                  Mod::triggerNames, Mod::numTriggers, 2 },
            };
            return v;
        }();
        return list;
    }

    const std::vector<Group>& groups()
    {
        static const std::vector<Group> list = []
        {
            std::vector<Group> g;
            static std::deque<std::string> titles;
            for (int p = 0; p < PadMap::numPads; ++p)
            {
                std::string t = PadMap::names[static_cast<size_t> (p)];
                for (auto& c : t) c = static_cast<char> (std::toupper (static_cast<unsigned char> (c)));
                titles.push_back (t);
                g.push_back ({ PadMap::keys[static_cast<size_t> (p)], titles.back().c_str() });
            }
            for (Group x : { Group { "wb", "WOGGLE BUG" }, Group { "lfo1", "LFO 1" }, Group { "lfo2", "LFO 2" },
                             Group { "master", "OUTPUT" } })
                g.push_back (x);
            return g;
        }();
        return list;
    }

    namespace
    {
        std::deque<std::string>& strings() { static std::deque<std::string> s; return s; }
        const char* keep (std::string s) { strings().push_back (std::move (s)); return strings().back().c_str(); }

        struct Tables
        {
            std::vector<Spec> specs;
            std::map<std::string, int> byId;
            std::vector<std::array<int, numPadSlots>> padIndex, cvSource, cvDepth;
        };

        Tables build()
        {
            Tables t;
            auto& out = t.specs;
            t.padIndex.resize (PadMap::numPads);
            t.cvSource.resize (PadMap::numPads);
            t.cvDepth.resize (PadMap::numPads);

            const auto& pps = padParams();
            for (int pad = 0; pad < PadMap::numPads; ++pad)
            {
                const auto setup = Kits::defaultKit()[static_cast<size_t> (pad)];
                const std::string key = PadMap::keys[static_cast<size_t> (pad)];
                const std::string padName = PadMap::names[static_cast<size_t> (pad)];
                auto& pi = t.padIndex[static_cast<size_t> (pad)];
                auto& cs = t.cvSource[static_cast<size_t> (pad)];
                auto& cd = t.cvDepth[static_cast<size_t> (pad)];
                pi.fill (-1); cs.fill (-1); cd.fill (-1);

                for (int slot = 0; slot < numPadSlots; ++slot)
                {
                    const auto& pp = pps[static_cast<size_t> (slot)];
                    Spec s {};
                    s.id = keep (key + "_" + pp.suffix);
                    s.name = keep (padName + " " + pp.name);
                    s.knob = pp.knob;
                    s.min = pp.min; s.max = pp.max; s.centre = pp.centre;
                    s.def = Kits::valueIn (setup, pp.suffix, pp.def);
                    s.unit = pp.unit;
                    s.choices = pp.choices; s.numChoices = pp.numChoices;
                    s.pad = pad; s.slot = slot; s.version = pp.version;
                    pi[static_cast<size_t> (slot)] = static_cast<int> (out.size());
                    out.push_back (s);
                }
                // the CV assignments, after the pad's own controls
                for (int slot = 0; slot < numPadSlots; ++slot)
                {
                    const auto& pp = pps[static_cast<size_t> (slot)];
                    if (! pp.modulatable) continue;
                    const int target = pi[static_cast<size_t> (slot)];

                    Spec src {};
                    src.id = keep (key + "_" + pp.suffix + "_cvs");
                    src.name = keep (padName + " " + pp.name + " CV Source");
                    src.knob = "CV";
                    src.min = 0.0f; src.max = static_cast<float> (Mod::numSources - 1); src.centre = 0.0f;
                    src.def = Kits::valueIn (setup, std::string (pp.suffix) + "_cvs", 0.0f);
                    src.unit = U::Choice; src.choices = Mod::sourceNames; src.numChoices = Mod::numSources;
                    src.automatable = false; src.pad = pad; src.slot = slot; src.cvOf = target;
                    cs[static_cast<size_t> (slot)] = static_cast<int> (out.size());
                    out.push_back (src);

                    Spec d {};
                    d.id = keep (key + "_" + pp.suffix + "_cvd");
                    d.name = keep (padName + " " + pp.name + " CV Depth");
                    d.knob = "DEPTH";
                    d.min = -1.0f; d.max = 1.0f; d.centre = 0.0f;
                    d.def = Kits::valueIn (setup, std::string (pp.suffix) + "_cvd", 0.5f);
                    d.unit = U::Depth; d.automatable = false; d.pad = pad; d.slot = slot; d.cvOf = target; d.cvDepth = true;
                    cd[static_cast<size_t> (slot)] = static_cast<int> (out.size());
                    out.push_back (d);
                }
            }

            // modulation section
            const auto g = [&out] (const char* id, const char* name, const char* knob, float mn, float mx, float c, float def, U u,
                                   const char* const* choices = nullptr, int n = 0)
            {
                Spec s {};
                s.id = id; s.name = name; s.knob = knob; s.min = mn; s.max = mx; s.centre = c; s.def = def; s.unit = u;
                s.choices = choices; s.numChoices = n;
                out.push_back (s);
            };
            const auto& mk = Kits::defaultModulation();
            g ("wb_rate",   "Woggle Bug Clock Rate", "RATE",   0.05f, 30.0f, 2.0f, mk.wbRate, U::Hz);
            g ("wb_sync",   "Woggle Bug Sync",       "SYNC",   0.0f, Mod::numSyncModes - 1.0f, 0.0f, mk.wbSync, U::Choice, Mod::syncNames, Mod::numSyncModes);
            g ("wb_div",    "Woggle Bug Division",   "DIV",    0.0f, Mod::numDivisions - 1.0f, 0.0f, mk.wbDiv, U::Choice, Mod::divisionNames, Mod::numDivisions);
            g ("wb_smooth", "Woggle Bug Smooth",     "SMOOTH", 0.0f, 1.0f, 0.0f, mk.wbSmooth, U::Percent);
            g ("wb_woggle", "Woggle Bug Woggle",     "WOGGLE", 0.0f, 1.0f, 0.0f, mk.wbWoggle, U::Percent);
            g ("wb_burst",  "Woggle Bug Burst",      "BURST",  0.0f, 1.0f, 0.0f, mk.wbBurst, U::Percent);
            for (int l = 0; l < 2; ++l)
            {
                const auto& lp = l == 0 ? mk.lfo1 : mk.lfo2;
                const std::string p = l == 0 ? "lfo1" : "lfo2", n = l == 0 ? "LFO 1 " : "LFO 2 ";
                g (keep (p + "_shape"), keep (n + "Shape"), "SHAPE", 0.0f, Mod::numShapes - 1.0f, 0.0f, lp.shape, U::Choice, Mod::shapeNames, Mod::numShapes);
                g (keep (p + "_rate"),  keep (n + "Rate"),  "RATE",  0.02f, 40.0f, 1.0f, lp.rate, U::Hz);
                g (keep (p + "_sync"),  keep (n + "Sync"),  "SYNC",  0.0f, Mod::numSyncModes - 1.0f, 0.0f, lp.sync, U::Choice, Mod::syncNames, Mod::numSyncModes);
                g (keep (p + "_div"),   keep (n + "Division"), "DIV", 0.0f, Mod::numDivisions - 1.0f, 0.0f, lp.div, U::Choice, Mod::divisionNames, Mod::numDivisions);
                g (keep (p + "_phase"), keep (n + "Phase"), "PHASE", 0.0f, 1.0f, 0.0f, lp.phase, U::Percent);
            }

            // output
            g ("master_level",   "Master Level",       "LEVEL",   0.0f, 1.0f, 0.0f, 0.57f, U::Percent);
            g ("master_protect", "Output Protection",  "PROTECT", 0.0f, 1.0f, 0.0f, 1.0f, U::Toggle);

            for (int i = 0; i < static_cast<int> (out.size()); ++i)
                t.byId[out[static_cast<size_t> (i)].id] = i;
            return t;
        }

        const Tables& tables() { static const Tables t = build(); return t; }
    }

    const std::vector<Spec>& all() { return tables().specs; }

    int indexOf (const std::string& id)
    {
        const auto& m = tables().byId;
        const auto it = m.find (id);
        return it == m.end() ? -1 : it->second;
    }

    int padParamIndex (int pad, int slot) { return tables().padIndex[static_cast<size_t> (pad)][static_cast<size_t> (slot)]; }
    int cvSourceIndex (int pad, int slot) { return tables().cvSource[static_cast<size_t> (pad)][static_cast<size_t> (slot)]; }
    int cvDepthIndex (int pad, int slot)  { return tables().cvDepth[static_cast<size_t> (pad)][static_cast<size_t> (slot)]; }
    std::string padId (int pad, const char* suffix) { return std::string (PadMap::keys[static_cast<size_t> (pad)]) + "_" + suffix; }

    const char* panelLabel (int slot) { return padParams()[static_cast<size_t> (slot)].knob; }

    const char* knobLabel (int engine, int slot)
    {
        const auto& info = Engines::get (engine);
        const auto& pp = padParams()[static_cast<size_t> (slot)];
        if (pp.family >= 0 && pp.family != static_cast<int> (info.family))
            return nullptr;
        if (slot == BAdVca && info.family == Engines::Family::Braids && info.code == Engines::kBraidsCymbal)
            return nullptr;   // CYMB always plays through its AD envelope (PadEngine::setSettings)
        switch (slot)
        {
            case BTimbre: return info.knob[0];
            case BColor:  return info.knob[1];
            case PHarm:   return info.knob[0];
            case PTimbre: return info.knob[1];
            case PMorph:  return info.knob[2];
            case K1: return info.knob[0];
            case K2: return info.knob[1];
            case K3: return info.knob[2];
            case K4: return info.knob[3];
            default: return pp.knob;
        }
    }

    std::vector<int> slotsFor (int engine, bool compact)
    {
        const auto fam = Engines::get (engine).family;
        std::vector<int> v;
        auto add = [&] (std::initializer_list<int> list)
        {
            for (int s : list)
                if (knobLabel (engine, s) != nullptr) v.push_back (s);
        };
        switch (fam)
        {
            case Engines::Family::Braids:
                if (compact) add ({ BPitch, BTimbre, BColor, BDecay });
                else add ({ BPitch, BTimbre, BColor, BAttack, BDecay, BAdFm, BAdTimbre, BAdColor, BAdVca, BBits, BRate, BSign, BDrift });
                break;
            case Engines::Family::Plaits:
                if (compact) add ({ PNote, PHarm, PTimbre, PMorph });
                else add ({ PNote, PHarm, PTimbre, PMorph, PFm, PTimbreMod, PMorphMod, PDecay, PColour, POut });
                break;
            case Engines::Family::Peaks:
                add ({ K1, K2, K3, K4 });
                break;
        }
        add ({ Level, Pan });
        return v;
    }
}
