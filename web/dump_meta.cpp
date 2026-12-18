// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Writes the plugin's parameter table, engines, pads, modulation names and factory kits as JSON for the web
// page (web/build.sh embeds it), so the browser version always matches the plugin.
#include "Engines/EngineCatalog.h"
#include "FactoryPatches.h"
#include "Modulation.h"
#include "PadMap.h"
#include "Parameters.h"
#include "VoicePresets.h"
#include <cstdio>
#include <string>

static std::string q (const std::string& s)
{
    std::string o = "\"";
    for (char c : s) { if (c == '"' || c == '\\') o += '\\'; o += c; }
    return o + "\"";
}
static std::string num (float v) { char b[32]; std::snprintf (b, sizeof b, "%.6g", static_cast<double> (v)); return b; }
template <typename F> static std::string arr (int n, F f) { std::string o = "["; for (int i = 0; i < n; ++i) { if (i) o += ","; o += f (i); } return o + "]"; }

int main()
{
    using namespace Params;
    std::string o = "{";
    o += "\"params\":" + arr (numParams, [] (int i)
    {
        const auto& s = specs[static_cast<size_t> (i)];
        std::string e = "{\"id\":" + q (s.id) + ",\"name\":" + q (s.name) + ",\"knob\":" + q (s.knob) + ",\"min\":" + num (s.min)
                      + ",\"max\":" + num (s.max) + ",\"centre\":" + num (s.centre) + ",\"def\":" + num (s.def)
                      + ",\"unit\":" + std::to_string (static_cast<int> (s.unit)) + ",\"pad\":" + std::to_string (s.pad)
                      + ",\"slot\":" + std::to_string (s.slot) + ",\"cvOf\":" + std::to_string (s.cvOf);
        if (s.numChoices > 0) e += ",\"choices\":" + arr (s.numChoices, [&s] (int k) { return q (s.choices[k]); });
        return e + "}";
    });
    o += ",\"padParams\":" + arr (numPadSlots, [] (int k)
    {
        const auto& p = padParams()[static_cast<size_t> (k)];
        return "{\"suffix\":" + q (p.suffix) + ",\"knob\":" + q (p.knob) + ",\"family\":" + std::to_string (p.family)
             + ",\"mod\":" + (p.modulatable ? "true" : "false") + "}";
    });
    o += ",\"engines\":" + arr (Engines::numEngines, [] (int e)
    {
        const auto& in = Engines::get (e);
        return "{\"name\":" + q (in.name) + ",\"short\":" + q (in.shortName) + ",\"family\":" + std::to_string (static_cast<int> (in.family))
             + ",\"desc\":" + q (in.description)
             + ",\"labels\":" + arr (numPadSlots, [e] (int s) { const char* l = knobLabel (e, s); return l ? q (l) : std::string ("null"); })
             + ",\"full\":" + arr (static_cast<int> (slotsFor (e, false).size()), [e] (int i) { return std::to_string (slotsFor (e, false)[static_cast<size_t> (i)]); })
             + ",\"compact\":" + arr (static_cast<int> (slotsFor (e, true).size()), [e] (int i) { return std::to_string (slotsFor (e, true)[static_cast<size_t> (i)]); })
             + "}";
    });
    o += ",\"pads\":" + arr (PadMap::numPads, [] (int p) { return "{\"name\":" + q (PadMap::names[static_cast<size_t> (p)]) + ",\"key\":" + q (PadMap::keys[static_cast<size_t> (p)]) + "}"; });
    o += ",\"sources\":" + arr (Mod::numSources, [] (int s) { return q (Mod::sourceNames[s]); });
    o += ",\"sourcesShort\":" + arr (Mod::numSources, [] (int s) { return q (Mod::sourceShort[s]); });
    o += ",\"kits\":" + arr (static_cast<int> (FactoryPatches::all().size()), [] (int k)
    {
        const auto& p = FactoryPatches::all()[static_cast<size_t> (k)];
        std::string v = "{";
        bool first = true;
        for (const auto& [id, x] : p.values) { if (! first) v += ","; first = false; v += q (id) + ":" + num (x); }
        return "{\"name\":" + q (p.name) + ",\"desc\":" + q (p.description) + ",\"v\":" + v + "}}";
    });
    const auto& vp = VoicePresets::factory();
    o += ",\"voices\":" + arr (static_cast<int> (vp.size()), [&vp] (int i)
    {
        const auto& p = vp[static_cast<size_t> (i)];
        std::string v = "{";
        bool first = true;
        for (const auto& [k, x] : p.voice.values) { if (! first) v += ","; first = false; v += q (k) + ":" + num (x); }
        return "{\"name\":" + q (p.name) + ",\"cat\":" + q (p.category) + ",\"engine\":" + q (p.voice.engine) + ",\"v\":" + v + "}}";
    });
    o += ",\"voiceCats\":" + arr (7, [] (int i) { return q (VoicePresets::categories[i]); });
    o += "}";
    std::puts (o.c_str());
}
