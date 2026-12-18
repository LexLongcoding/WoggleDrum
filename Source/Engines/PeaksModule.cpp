// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Peaks' drum generators (peaks/drums), configured and processed as peaks/processors.cc does in its drum
// modes: Configure (the four knobs, full control mode) then Process with the gate flags, at 48 kHz.

#include "MiModules.h"
#include "peaks/drums/bass_drum.h"
#include "peaks/drums/fm_drum.h"
#include "peaks/drums/high_hat.h"
#include "peaks/drums/snare_drum.h"

#include <cstring>
#include <new>

struct MiModules::Peaks
{
    peaks::BassDrum bass_drum_;
    peaks::SnareDrum snare_drum_;
    peaks::FmDrum fm_drum_;
    peaks::HighHat high_hat_;
    peaks::GateFlags previous;
    int gateSamples;
};

MiModules::Peaks* MiModules::createPeaks()
{
    void* mem = ::operator new (sizeof (Peaks));
    std::memset (mem, 0, sizeof (Peaks));
    auto* p = new (mem) Peaks;
    // processors.cc Processors::Init()
    p->bass_drum_.Init();
    p->snare_drum_.Init();
    p->fm_drum_.Init();
    p->fm_drum_.set_sd_range (false);   // channel 1
    p->high_hat_.Init();
    return p;
}

void MiModules::destroy (Peaks* p)
{
    if (p == nullptr) return;
    p->~Peaks();
    ::operator delete (static_cast<void*> (p));
}

bool MiModules::gateOpen (const Peaks* p) { return p->gateSamples > 0; }

void MiModules::render (Peaks* p, const PadEngine::Settings& s, int drum, bool& trigger, float* out)
{
    uint16_t parameter[4] = { s.peaks[0], s.peaks[1], s.peaks[2], s.peaks[3] };

    peaks::GateFlags gate_flags[peaksBlock];
    for (size_t i = 0; i < peaksBlock; ++i)
    {
        if (trigger)
        {
            // 10 ms gate; a retrigger while it's high drops it for one sample so it rises again
            if (p->gateSamples > 0) p->previous = peaks::GATE_FLAG_LOW;
            p->gateSamples = 480;
            trigger = false;
        }
        const bool high = p->gateSamples > 0;
        if (p->gateSamples > 0) --p->gateSamples;
        peaks::GateFlags f = high ? peaks::GATE_FLAG_HIGH : peaks::GATE_FLAG_LOW;
        const bool wasHigh = (p->previous & peaks::GATE_FLAG_HIGH) != 0;
        if (high && ! wasHigh) f |= peaks::GATE_FLAG_RISING;
        if (! high && wasHigh) f |= peaks::GATE_FLAG_FALLING;
        gate_flags[i] = f;
        p->previous = f;
    }

    int16_t buffer[peaksBlock];
    switch (drum)
    {
        case 0:  p->bass_drum_.Configure (parameter, peaks::CONTROL_MODE_FULL);  p->bass_drum_.Process (gate_flags, buffer, peaksBlock); break;
        case 1:  p->snare_drum_.Configure (parameter, peaks::CONTROL_MODE_FULL); p->snare_drum_.Process (gate_flags, buffer, peaksBlock); break;
        case 2:  p->fm_drum_.Configure (parameter, peaks::CONTROL_MODE_FULL);    p->fm_drum_.Process (gate_flags, buffer, peaksBlock); break;
        default: p->high_hat_.Configure (parameter, peaks::CONTROL_MODE_FULL);   p->high_hat_.Process (gate_flags, buffer, peaksBlock); break;
    }
    for (size_t i = 0; i < peaksBlock; ++i)
        out[i] = static_cast<float> (buffer[i]) * (1.0f / 32768.0f);
}
