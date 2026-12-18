// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Small, allocation-free DSP helpers shared by the voices and the bus.
// Kept JUCE-free so the voices can be unit-tested on their own.
namespace Dsp
{
    constexpr float pi    = 3.14159265359f;
    constexpr float twoPi = 6.28318530718f;

    // Coefficient for a one-pole exponential decay reaching -60 dB after `seconds`.
    inline float decayCoeff (float seconds, double sampleRate) noexcept
    {
        const float s = std::max (seconds, 0.001f);
        return std::pow (0.001f, 1.0f / (s * static_cast<float> (sampleRate)));
    }

    // Fast deterministic white noise (xorshift32), output in [-1, 1).
    class Noise
    {
    public:
        explicit Noise (uint32_t seed = 0x9E3779B9u) : initial (seed ? seed : 1u), state (initial) {}

        void reset() noexcept { state = initial; }   // repeatable after All Sound Off

        float next() noexcept
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return static_cast<float> (static_cast<int32_t> (state)) * (1.0f / 2147483648.0f);
        }

    private:
        uint32_t initial, state;
    };

    // Topology-preserving-transform state variable filter (Zavalishin / Simper).
    // One call gives low, band and high outputs.
    class Svf
    {
    public:
        struct Out { float low, band, high; };

        void setCoefficients (float cutoffHz, float q, double sampleRate) noexcept
        {
            const float sr = static_cast<float> (sampleRate);
            const float fc = std::clamp (cutoffHz, 10.0f, 0.45f * sr);
            const float g = std::tan (pi * fc / sr);
            k  = 1.0f / std::max (q, 0.1f);
            a1 = 1.0f / (1.0f + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }

        void reset() noexcept { ic1 = ic2 = 0.0f; }

        Out process (float x) noexcept
        {
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            return { v2, v1, x - k * v1 - v2 };
        }

    private:
        float k = 1.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
        float ic1 = 0.0f, ic2 = 0.0f;
    };

    // Lo-fi "Crush": sample-rate reduction (sample & hold) plus bit-depth reduction.
    // amount 0 = bypass, 1 = roughly 3 kHz / 4-bit.
    class Crusher
    {
    public:
        void setAmount (float amount, double sampleRate) noexcept
        {
            amt = std::clamp (amount, 0.0f, 1.0f);
            const float srScale = static_cast<float> (sampleRate) / 44100.0f;
            holdLength = (1.0f + amt * amt * 14.0f) * srScale;   // in samples
            levels = std::pow (2.0f, 16.0f - 12.0f * amt);      // 16-bit .. 4-bit
        }

        void reset() noexcept { counter = 1.0e9f; held = 0.0f; }   // latch on next sample

        float process (float x) noexcept
        {
            if (amt <= 0.0f)
                return x;

            counter += 1.0f;
            if (counter >= holdLength)
            {
                counter -= holdLength;
                if (counter >= holdLength) counter = 0.0f;   // after reset / hold change
                held = std::round (x * levels) / levels;
            }
            return held;
        }

    private:
        float amt = 0.0f, holdLength = 1.0f, levels = 65536.0f;
        float counter = 1.0e9f, held = 0.0f;
    };

    // Transparent below `knee`, then rolls off smoothly toward 1.0 (slope-continuous).
    // Used on the master bus so stacked hits saturate instead of hard-clipping.
    inline float softLimit (float x, float knee = 0.8f) noexcept
    {
        const float a = std::abs (x);
        if (a <= knee)
            return x;
        const float headroom = 1.0f - knee;
        const float y = knee + headroom * std::tanh ((a - knee) / headroom);
        return x < 0.0f ? -y : y;
    }

    // Fast sine: 4096-point table with linear interpolation (about -100 dB error, far below the noise
    // of every voice that uses it). `phase` is in cycles; any value works (wrapped here).
    class SineTable
    {
    public:
        static constexpr int size = 4096;
        static const SineTable& get() { static const SineTable t; return t; }

        float operator() (float phase) const noexcept
        {
            const float p = (phase - std::floor (phase)) * static_cast<float> (size);
            const int i = static_cast<int> (p);
            const float f = p - static_cast<float> (i);
            return table[static_cast<size_t> (i)] + f * (table[static_cast<size_t> (i + 1)] - table[static_cast<size_t> (i)]);
        }

    private:
        SineTable()
        {
            for (int i = 0; i <= size; ++i)
                table[static_cast<size_t> (i)] = static_cast<float> (std::sin (6.283185307179586 * i / size));
        }
        float table[size + 1] {};
    };

    inline float fastSin (float phaseCycles) noexcept { return SineTable::get() (phaseCycles); }

    // One-pole lowpass / highpass (matched-z), for tone tilts, DC blocking and envelope smoothing.
    class OnePole
    {
    public:
        void setCutoff (float hz, double sampleRate) noexcept
        {
            const float x = std::exp (-twoPi * std::clamp (hz, 1.0f, 0.49f * static_cast<float> (sampleRate))
                                      / static_cast<float> (sampleRate));
            a = 1.0f - x; b = x;
        }
        void reset (float v = 0.0f) noexcept { z = v; }
        float lowpass (float x) noexcept  { z = a * x + b * z; return z; }
        float highpass (float x) noexcept { return x - lowpass (x); }
        float state() const noexcept { return z; }

    private:
        float a = 1.0f, b = 0.0f, z = 0.0f;
    };

    // Velocity -> amplitude. Soft-ish curve: accents (127) sit about +3 dB over normal hits (100),
    // ghost notes stay audible.
    inline float velocityGain (float vel) noexcept
    {
        const float v = std::clamp (vel, 0.0f, 1.0f);
        return 0.12f + 0.88f * v * v;
    }

    // Asymmetric soft saturation (adds even harmonics), unity slope at 0, bounded.
    inline float asymSat (float x, float asym = 0.2f) noexcept
    {
        const float y = std::tanh (x + asym) - std::tanh (asym);
        return y / (1.0f - std::tanh (asym) * std::tanh (asym));   // unity small-signal gain
    }

    inline float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }
    inline float gainToDb (float g) noexcept  { return 20.0f * std::log10 (std::max (g, 1.0e-6f)); }

    // Normalised tanh drive: unity at full scale regardless of gain.
    inline float drive (float x, float amount, float maxGain = 10.0f) noexcept
    {
        const float g = 1.0f + amount * maxGain;
        return std::tanh (g * x) / std::tanh (g);
    }
}
