// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

// The modulation section: a Woggle Bug (the random voltage generator of the Wiard / Make Noise module, control
// outputs only - its audio-rate oscillator outputs are left out) and two classic LFOs. Each runs free at its
// own rate or locks to the DAW's clock or the drum machine's clock. Any engine parameter can take one of their
// outputs as its "CV" (source + depth), added to the knob like a patched CV input.
//
// Runs on the audio thread at control rate (every <= 32 samples). No allocation, no locks.
namespace Mod
{
    enum Source : int { None = 0, Stepped, Smooth, Woggle, Burst, Clock, Lfo1, Lfo2, numSources };

    constexpr const char* sourceNames[numSources] = {
        "--", "WB STEPPED", "WB SMOOTH", "WB WOGGLE", "WB BURST", "WB CLOCK", "LFO 1", "LFO 2" };
    constexpr const char* sourceShort[numSources] = { "--", "STEP", "SMTH", "WOGL", "BRST", "CLK", "LFO1", "LFO2" };

    inline bool isUnipolar (int s) { return s == Burst || s == Clock; }

    // Per-pad TRIG: a pad can be played by a gate source as well as by the sequencer / MIDI. Each rising edge
    // is a hit. LFO 1 / 2 fire once per cycle (with SQUARE: on its rising edge; with S+H: on each new value).
    enum Trigger : int { TrigOff = 0, TrigClock, TrigBurst, TrigLfo1, TrigLfo2, numTriggers };
    constexpr const char* triggerNames[numTriggers] = { "OFF", "WB CLOCK", "WB BURST", "LFO 1", "LFO 2" };
    constexpr const char* triggerShort[numTriggers] = { "--", "CLK", "BRST", "LFO1", "LFO2" };

    enum Sync : int { Free = 0, Daw, DrumClock, numSyncModes };
    constexpr const char* syncNames[numSyncModes] = { "FREE", "DAW", "DRUM CLOCK" };

    // tempo divisions, in beats (quarter notes)
    constexpr int numDivisions = 12;
    constexpr const char* divisionNames[numDivisions] = {
        "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/4T", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/2 D" };
    constexpr double divisionBeats[numDivisions] = {
        16.0, 8.0, 4.0, 2.0, 1.0, 2.0 / 3.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 3.0 };

    enum Shape : int { Sine = 0, Triangle, RampUp, RampDown, Square, SampleHold, SmoothRandom, numShapes };
    constexpr const char* shapeNames[numShapes] = { "SINE", "TRIANGLE", "RAMP UP", "RAMP DOWN", "SQUARE", "S+H", "SMOOTH RND" };

    // Where the two clocks are at the start of a block. ppq = quarter notes since the song start.
    struct Timing
    {
        bool dawPlaying = false;  double dawPpq = 0.0;  double dawBpm = 120.0;
        bool drumRunning = false; double drumPpq = 0.0; double drumBpm = 120.0;
        double sampleRate = 48000.0;
    };

    struct Rng
    {
        uint32_t s = 0x9e3779b9u;
        float next()   // uniform -1..1
        {
            s ^= s << 13; s ^= s >> 17; s ^= s << 5;
            return static_cast<float> (s >> 8) * (2.0f / 16777216.0f) - 1.0f;
        }
    };

    // A phase source that is either free-running at a rate in Hz, or a position on one of the two clocks.
    // When the chosen clock isn't running it keeps going at that clock's tempo.
    struct Clocked
    {
        double freeCycles = 0.0;    // cycles while not locked
        double cycles = 0.0;        // current position in cycles (integer part = tick count)
        bool locked = false;

        // returns the new position in cycles after `samples` samples from the block start `offset`
        void update (const Timing& t, int sync, double rateHz, double beatsPerCycle, int offset, int samples)
        {
            if (sync == Free)
            {
                locked = false;
                freeCycles += rateHz * samples / t.sampleRate;
                cycles = freeCycles;
                return;
            }
            const bool daw = sync == Daw;
            const bool running = daw ? t.dawPlaying : t.drumRunning;
            const double bpm = daw ? t.dawBpm : t.drumBpm;
            const double ppqPerSample = bpm / 60.0 / t.sampleRate;
            if (running)
            {
                const double ppq = (daw ? t.dawPpq : t.drumPpq) + (offset + samples) * ppqPerSample;
                cycles = ppq / beatsPerCycle;
                freeCycles = cycles;
                locked = true;
            }
            else
            {
                locked = false;
                freeCycles += samples * ppqPerSample / beatsPerCycle;
                cycles = freeCycles;
            }
        }
    };

    //==========================================================================
    // The Woggle Bug. A clock samples a random voltage:
    //   STEPPED - the held random value, a new one on every clock
    //   SMOOTH  - the same voltage slewed (SMOOTH sets the slew time)
    //   WOGGLE  - the stepped voltage through a resonant low-pass: it glides and then overshoots and rings
    //             around each new value (WOGGLE sets the resonance, SMOOTH the speed)
    //   BURST   - a burst of gates when a new value lands above a threshold (BURST sets how often)
    //   CLOCK   - the clock itself, as a square gate
    class WoggleBug
    {
    public:
        struct Params { float rateHz = 2.0f; int sync = Free; int division = 6; float smooth = 0.4f; float woggle = 0.5f; float burst = 0.3f; };

        void reset()
        {
            clock = {};
            lastTick = -1;
            stepped = rng.next();
            smoothV = stepped;
            ic1 = ic2 = stepped;
            wogV = stepped;
            burstLeft = 0;
            burstPhase = 0.0;
            burstGate = 0.0f;
            clockGate = 0.0f;
            clockEdge = burstEdge = false;
        }

        void advance (const Timing& t, const Params& p, int offset, int samples)
        {
            const double beats = divisionBeats[p.division < 0 || p.division >= numDivisions ? 6 : p.division];
            clock.update (t, p.sync, p.rateHz, beats, offset, samples);
            const double cyclesPerSecond = clock.locked || p.sync != Free
                                         ? (p.sync == Daw ? t.dawBpm : t.drumBpm) / 60.0 / beats
                                         : p.rateHz;
            const int64_t tick = static_cast<int64_t> (std::floor (clock.cycles));
            clockEdge = false;
            bool newBurst = false;
            if (tick != lastTick)
            {
                lastTick = tick;
                clockEdge = true;   // each tick starts the CLOCK gate's high half
                stepped = rng.next();
                // BURST: a new value above the threshold fires 2-6 gates (more for higher values)
                const float threshold = 1.0f - 2.0f * p.burst;
                if (p.burst > 0.001f && stepped > threshold)
                {
                    burstLeft = 2 + static_cast<int> ((stepped * 0.5f + 0.5f) * 4.0f);
                    burstPhase = 0.0;
                    newBurst = true;
                }
            }
            const double frac = clock.cycles - std::floor (clock.cycles);
            clockGate = frac < 0.5 ? 1.0f : 0.0f;

            const double dt = samples / t.sampleRate;

            // SMOOTH: one-pole slew, 2 ms .. 4 s
            const double tau = 0.002 * std::pow (2000.0, static_cast<double> (p.smooth));
            smoothV += static_cast<float> ((1.0 - std::exp (-dt / tau)) * (stepped - smoothV));

            // WOGGLE: resonant 2-pole low-pass (TPT state-variable filter) of the stepped voltage
            {
                const double fc = std::fmin (1.0 / (2.0 * 3.141592653589793 * tau) * 1.6, 0.2 / dt);
                const double g = std::tan (3.141592653589793 * fc * dt);
                const double q = 0.5 + 14.0 * std::pow (static_cast<double> (p.woggle), 2.0);
                const double k = 1.0 / q;
                const double a1 = 1.0 / (1.0 + g * (g + k)), a2 = g * a1, a3 = g * a2;
                const double v3 = stepped - ic2;
                const double v1 = a1 * ic1 + a2 * v3;
                const double v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = static_cast<float> (2.0 * v1 - ic1);
                ic2 = static_cast<float> (2.0 * v2 - ic2);
                wogV = static_cast<float> (std::fmax (-1.6, std::fmin (1.6, v2)));
            }

            // BURST: gates at 8x the clock rate
            const float prevBurst = burstGate;
            if (burstLeft > 0)
            {
                burstPhase += dt * cyclesPerSecond * 8.0;
                burstGate = (burstPhase - std::floor (burstPhase)) < 0.5 ? 1.0f : 0.0f;
                if (burstPhase >= static_cast<double> (burstLeft)) { burstLeft = 0; burstGate = 0.0f; }
            }
            else burstGate = 0.0f;
            burstEdge = burstGate > 0.5f && (prevBurst < 0.5f || newBurst);
        }

        // a rising edge of the gate happened in the last advance()
        bool edge (int source) const { return source == Clock ? clockEdge : source == Burst ? burstEdge : false; }

        float out (int source) const
        {
            switch (source)
            {
                case Stepped: return stepped;
                case Smooth:  return smoothV;
                case Woggle:  return wogV;
                case Burst:   return burstGate;
                case Clock:   return clockGate;
                default:      return 0.0f;
            }
        }

    private:
        Clocked clock;
        Rng rng;
        int64_t lastTick = -1;
        float stepped = 0.0f, smoothV = 0.0f, wogV = 0.0f, ic1 = 0.0f, ic2 = 0.0f;
        int burstLeft = 0;
        double burstPhase = 0.0;
        float burstGate = 0.0f, clockGate = 0.0f;
        bool clockEdge = false, burstEdge = false;
    };

    //==========================================================================
    class Lfo
    {
    public:
        struct Params { int shape = Sine; float rateHz = 1.0f; int sync = Free; int division = 2; float phase = 0.0f; };

        explicit Lfo (uint32_t seed = 1) { rng.s = seed; }

        void reset() { clock = {}; lastCycle = -1; held = rng.next(); prev = held; next = rng.next(); value = 0.0f; cycleEdge = false; }

        void advance (const Timing& t, const Params& p, int offset, int samples)
        {
            const double beats = divisionBeats[p.division < 0 || p.division >= numDivisions ? 2 : p.division];
            clock.update (t, p.sync, p.rateHz, beats, offset, samples);
            const double pos = clock.cycles + p.phase;
            const int64_t cycle = static_cast<int64_t> (std::floor (pos));
            cycleEdge = cycle != lastCycle;
            if (cycleEdge)
            {
                lastCycle = cycle;
                held = rng.next();
                prev = next;
                next = rng.next();
            }
            const float x = static_cast<float> (pos - std::floor (pos));
            switch (p.shape)
            {
                case Sine:         value = std::sin (x * 6.2831853f); break;
                case Triangle:     value = x < 0.5f ? 4.0f * x - 1.0f : 3.0f - 4.0f * x; break;
                case RampUp:       value = 2.0f * x - 1.0f; break;
                case RampDown:     value = 1.0f - 2.0f * x; break;
                case Square:       value = x < 0.5f ? 1.0f : -1.0f; break;
                case SampleHold:   value = held; break;
                case SmoothRandom: { const float w = 0.5f - 0.5f * std::cos (x * 3.14159265f); value = prev + (next - prev) * w; break; }
                default:           value = 0.0f; break;
            }
        }

        float out() const { return value; }
        double cycles() const { return clock.cycles; }
        bool newCycle() const { return cycleEdge; }   // a cycle started in the last advance()

    private:
        Clocked clock;
        Rng rng;
        int64_t lastCycle = -1;
        float held = 0.0f, prev = 0.0f, next = 0.0f, value = 0.0f;
        bool cycleEdge = false;
    };

    //==========================================================================
    // All sources together, plus a small history for the editor's scopes (written ~200 times a second).
    class Engine
    {
    public:
        static constexpr int scopeLength = 256;

        Engine() : lfo1 (0x1234567u), lfo2 (0x7654321u) { reset(); }

        void reset()
        {
            wb.reset(); lfo1.reset(); lfo2.reset();
            values.fill (0.0f);
            scopeCountdown = 0;
        }

        void setParams (const WoggleBug::Params& w, const Lfo::Params& l1, const Lfo::Params& l2) { wbp = w; l1p = l1; l2p = l2; }

        void advance (const Timing& t, int offset, int samples)
        {
            wb.advance (t, wbp, offset, samples);
            lfo1.advance (t, l1p, offset, samples);
            lfo2.advance (t, l2p, offset, samples);
            values[None] = 0.0f;
            for (int s = Stepped; s <= Clock; ++s) values[static_cast<size_t> (s)] = wb.out (s);
            values[Lfo1] = lfo1.out();
            values[Lfo2] = lfo2.out();

            scopeCountdown -= samples;
            if (scopeCountdown <= 0)
            {
                scopeCountdown += static_cast<int> (t.sampleRate / 200.0);
                const int w = scopeWrite.load (std::memory_order_relaxed);
                for (int s = 0; s < numSources; ++s)
                    scope[static_cast<size_t> (s)][static_cast<size_t> (w)].store (values[static_cast<size_t> (s)], std::memory_order_relaxed);
                scopeWrite.store ((w + 1) % scopeLength, std::memory_order_release);
            }
        }

        // TRIG: did this trigger source fire in the last advance()? (control-rate: at most 32 samples early)
        bool fired (int trigger) const
        {
            switch (trigger)
            {
                case TrigClock: return wb.edge (Clock);
                case TrigBurst: return wb.edge (Burst);
                case TrigLfo1:  return lfo1.newCycle();
                case TrigLfo2:  return lfo2.newCycle();
                default:        return false;
            }
        }

        float value (int source) const
        {
            return source > 0 && source < numSources ? values[static_cast<size_t> (source)] : 0.0f;
        }

        // editor
        float scopeValue (int source, int ago) const   // ago = 0 newest
        {
            const int w = scopeWrite.load (std::memory_order_acquire);
            const int i = ((w - 1 - ago) % scopeLength + scopeLength) % scopeLength;
            return scope[static_cast<size_t> (source)][static_cast<size_t> (i)].load (std::memory_order_relaxed);
        }

    private:
        WoggleBug wb;
        Lfo lfo1, lfo2;
        WoggleBug::Params wbp;
        Lfo::Params l1p, l2p;
        std::array<float, numSources> values {};
        int scopeCountdown = 0;
        std::array<std::array<std::atomic<float>, scopeLength>, numSources> scope {};
        std::atomic<int> scopeWrite { 0 };
    };
}
