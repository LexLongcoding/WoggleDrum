// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Engine + modulation tests, no JUCE needed (CI runs this):
//   c++ -std=c++17 -O2 -DTEST -include Source/Engines/mi_compat.h -I ThirdParty/eurorack -I Source \
//       Tests/engine_test.cpp Source/Engines/*.cpp $(find ThirdParty/eurorack -name '*.cc') -o engine_test && ./engine_test
// Every engine at 44.1 / 48 / 96 kHz: a hit sounds, stays finite and in range; a retrigger sounds again;
// the Woggle Bug and LFOs lock to a clock.
#include "Engines/EngineCatalog.h"
#include "Engines/PadEngine.h"
#include "Modulation.h"
#include <cmath>
#include <cstdio>
#include <vector>

static int failures = 0;
static void check (bool ok, const char* what, double a = 0.0, double b = 0.0)
{
    std::printf ("%s  %s  %.3f %.3f\n", ok ? "PASS" : "FAIL", what, a, b);
    if (! ok) ++failures;
}

int main()
{
    for (double sr : { 44100.0, 48000.0, 96000.0 })
        for (int e = 0; e < Engines::numEngines; ++e)
        {
            auto pe = PadEngine::create (1234u + static_cast<uint32_t> (e));
            pe->prepare (sr);
            PadEngine::Settings s;
            s.engine = e;
            s.note = 48.0f;
            s.braidsPitch = 48 << 7;
            s.adVca = Engines::get (e).code == Engines::kBraidsCymbal;   // CYMB rings forever without its VCA
            s.adDecay = 8;
            pe->setSettings (s);
            std::vector<float> buf (static_cast<size_t> (sr * 1.0));
            float peak = 0.0f, peak2 = 0.0f;
            bool finite = true;
            pe->trigger();
            for (size_t i = 0; i < buf.size(); i += 64)
            {
                const int n = static_cast<int> (std::min<size_t> (64, buf.size() - i));
                if (i <= buf.size() / 2 && buf.size() / 2 < i + 64) pe->trigger();   // retrigger halfway
                pe->render (&buf[i], n);
                for (int k = 0; k < n; ++k)
                {
                    finite &= std::isfinite (buf[i + static_cast<size_t> (k)]);
                    (i < buf.size() / 2 ? peak : peak2) = std::max (i < buf.size() / 2 ? peak : peak2, std::abs (buf[i + static_cast<size_t> (k)]));
                }
            }
            char what[96];
            std::snprintf (what, sizeof what, "%-17s @ %5.0f Hz: sounds, retriggers, finite, <= 1.2", Engines::get (e).name, sr);
            check (finite && peak > 0.03f && peak2 > 0.03f && peak < 1.2f && peak2 < 1.2f, what, peak, peak2);
        }

    // Braids CYMB with AD>VCA off (as on a pad switched over from another engine): one hit must still die away,
    // not drone for ever
    for (int e = 0; e < Engines::numEngines; ++e)
    {
        if (Engines::get (e).family != Engines::Family::Braids) continue;
        auto pe = PadEngine::create (99u);
        pe->prepare (48000.0);
        PadEngine::Settings s;
        s.engine = e; s.braidsPitch = 60 << 7; s.adVca = false; s.adDecay = 7;
        pe->setSettings (s);
        pe->trigger();
        std::vector<float> buf (64);
        int blocks = 0;
        while (pe->isActive() && blocks < 48000 * 20 / 64) { pe->render (buf.data(), 64); ++blocks; }
        char what[96];
        std::snprintf (what, sizeof what, "%-17s, AD>VCA off: a hit dies away (s)", Engines::get (e).name);
        check (! pe->isActive(), what, blocks * 64.0 / 48000.0, 20.0);
    }

    // Woggle Bug locked to the drum clock: 120 BPM, 1/16 -> 8 new values a second
    {
        Mod::Engine m;
        Mod::WoggleBug::Params w; w.sync = Mod::DrumClock; w.division = 8;   // 1/16
        Mod::Lfo::Params l1; l1.sync = Mod::DrumClock; l1.division = 2; l1.shape = Mod::RampUp;   // 1 bar
        m.setParams (w, l1, {});
        Mod::Timing t; t.sampleRate = 48000.0; t.drumRunning = true; t.drumBpm = 120.0;
        int changes = 0; float last = 2.0f; float minL = 2.0f, maxL = -2.0f;
        for (int block = 0; block < 48000 * 4 / 512; ++block)
        {
            t.drumPpq = block * 512 * (120.0 / 60.0 / 48000.0);
            for (int off = 0; off < 512; off += 32)
            {
                m.advance (t, off, 32);
                const float v = m.value (Mod::Stepped);
                if (v != last) { ++changes; last = v; }
                minL = std::min (minL, m.value (Mod::Lfo1)); maxL = std::max (maxL, m.value (Mod::Lfo1));
            }
        }
        check (changes >= 31 && changes <= 34, "Woggle Bug 1/16 at 120 BPM: 32 steps in 4 s", changes, 32);
        check (minL < -0.95f && maxL > 0.95f, "LFO 1 ramp over a bar covers -1..1", minL, maxL);
    }
    // free running at 4 Hz
    {
        Mod::Engine m;
        Mod::WoggleBug::Params w; w.sync = Mod::Free; w.rateHz = 4.0f;
        m.setParams (w, {}, {});
        Mod::Timing t; t.sampleRate = 48000.0;
        int changes = 0; float last = 2.0f;
        for (int i = 0; i < 48000 * 2 / 32; ++i) { m.advance (t, 0, 32); if (m.value (Mod::Stepped) != last) { ++changes; last = m.value (Mod::Stepped); } }
        check (changes >= 8 && changes <= 10, "Woggle Bug free at 4 Hz: 8 steps in 2 s", changes, 8);
    }
    // TRIG sources: one hit per clock tick / LFO cycle, and every BURST gate's rising edge
    {
        Mod::Engine m;
        Mod::WoggleBug::Params w; w.sync = Mod::Free; w.rateHz = 4.0f; w.burst = 1.0f;   // a burst on every tick
        Mod::Lfo::Params l1; l1.sync = Mod::Free; l1.rateHz = 2.0f; l1.shape = Mod::Square;
        m.setParams (w, l1, {});
        Mod::Timing t; t.sampleRate = 48000.0;
        int clk = 0, lfo = 0, burst = 0, gates = 0; float lastGate = 0.0f;
        for (int i = 0; i < 48000 * 2 / 32; ++i)
        {
            m.advance (t, 0, 32);
            clk += m.fired (Mod::TrigClock); lfo += m.fired (Mod::TrigLfo1); burst += m.fired (Mod::TrigBurst);
            const float gte = m.value (Mod::Burst);
            gates += gte > 0.5f && lastGate < 0.5f; lastGate = gte;
            if (m.fired (Mod::TrigLfo1) && m.value (Mod::Lfo1) < 0.5f) check (false, "LFO trigger lands on the square's high half");
            if (m.fired (Mod::TrigOff)) check (false, "TRIG OFF never fires");
        }
        check (clk >= 8 && clk <= 10, "TRIG WB CLOCK at 4 Hz: 8 hits in 2 s", clk, 8);
        check (lfo >= 4 && lfo <= 5, "TRIG LFO 1 at 2 Hz: 4 hits in 2 s", lfo, 4);
        check (burst >= gates && burst >= 2 * clk, "TRIG WB BURST: a hit per burst gate (2-6 per tick)", burst, gates);
    }

    std::printf ("\n%s (%d failed)\n", failures == 0 ? "ALL PASS" : "FAILURES", failures);
    return failures == 0 ? 0 : 1;
}
