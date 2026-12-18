// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>

#ifndef M_PI
 #define M_PI 3.14159265358979323846
#endif

//==========================================================================
// Streaming windowed-sinc resampler: the module renders blocks at its own rate into a ring, the host pulls
// samples at its rate. Cutoff just under the lower Nyquist; identity when the rates match.
class Resampler
{
public:
    static constexpr int kHalf = 12, kTaps = kHalf * 2, kPhases = 256, kRing = 512;

    void configure (double inRate, double outRate)
    {
        step = inRate / outRate;
        const bool identity = std::abs (step - 1.0) < 1e-9;
        const double fc = identity ? 0.5 : 0.5 * std::min (1.0, outRate / inRate) * 0.91;   // cycles / input sample
        for (int p = 0; p <= kPhases; ++p)
        {
            const double frac = static_cast<double> (p) / kPhases;
            double sum = 0.0;
            for (int k = 0; k < kTaps; ++k)
            {
                const double d = frac + (kHalf - 1) - k;   // distance from the read position to tap k
                double h = 0.0;
                if (std::abs (d) < kHalf)
                {
                    const double x = 2.0 * fc * d;
                    const double sinc = std::abs (x) < 1e-12 ? 1.0 : std::sin (M_PI * x) / (M_PI * x);
                    const double w = d / kHalf;   // Blackman window over -kHalf..kHalf
                    const double win = 0.42 + 0.5 * std::cos (M_PI * w) + 0.08 * std::cos (2.0 * M_PI * w);
                    h = 2.0 * fc * sinc * win;
                }
                table[p][k] = static_cast<float> (h);
                sum += h;
            }
            if (sum != 0.0)
                for (int k = 0; k < kTaps; ++k) table[p][k] = static_cast<float> (table[p][k] / sum);
        }
        reset();
    }

    void reset()
    {
        std::fill (std::begin (ring), std::end (ring), 0.0f);
        written = 0;
        readInt = 0;
        readFrac = 0.0;
    }

    void push (const float* x, size_t n)
    {
        for (size_t i = 0; i < n; ++i)
            ring[static_cast<size_t> ((written++) & (kRing - 1))] = x[i];
    }

    // input samples that must exist before the next output can be computed
    int64_t needed() const { return readInt + kHalf + 1; }
    int64_t available() const { return written; }

    float next()
    {
        const double pos = readFrac * kPhases;
        const int p = static_cast<int> (pos);
        const float t = static_cast<float> (pos - p);
        const float* h0 = table[p];
        const float* h1 = table[std::min (p + 1, kPhases)];
        const int64_t first = readInt - kHalf + 1;
        float acc = 0.0f;
        for (int k = 0; k < kTaps; ++k)
        {
            const float x = ring[static_cast<size_t> ((first + k) & (kRing - 1))];
            acc += x * (h0[k] + t * (h1[k] - h0[k]));
        }
        readFrac += step;
        const double whole = std::floor (readFrac);
        readInt += static_cast<int64_t> (whole);
        readFrac -= whole;
        return acc;
    }

private:
    float table[kPhases + 1][kTaps] {};
    float ring[kRing] {};
    int64_t written = 0, readInt = 0;
    double readFrac = 0.0, step = 1.0;
};
