// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "PadEngine.h"
#include "EngineCatalog.h"
#include "MiModules.h"
#include "Resampler.h"

#include <algorithm>
#include <cmath>

struct PadEngine::Impl
{
    MiModules::Braids* braids = nullptr;
    MiModules::Plaits* plaits = nullptr;
    MiModules::Peaks* peaks = nullptr;
    uint32_t seed = 0;

    Settings settings;
    Resampler resampler;
    double hostRate = 48000.0;
    int family = -1;              // family the resampler is set up for
    bool triggerPending = false;
    bool active = false;
    int quietSamples = 0;         // native samples in a row below the activity threshold
    float dcX = 0.0f, dcY = 0.0f, dcR = 0.9997f;   // 5 Hz DC blocker (the modules' outputs carry a small offset)

    void build()
    {
        braids = MiModules::createBraids (seed);
        plaits = MiModules::createPlaits();
        peaks = MiModules::createPeaks();
    }

    void destroyAll()
    {
        MiModules::destroy (braids);
        MiModules::destroy (plaits);
        MiModules::destroy (peaks);
        braids = nullptr; plaits = nullptr; peaks = nullptr;
    }

    static double nativeRate (int f)
    {
        switch (static_cast<Engines::Family> (f))
        {
            case Engines::Family::Braids: return MiModules::braidsRate;
            case Engines::Family::Plaits: return MiModules::plaitsRate;
            case Engines::Family::Peaks:  return MiModules::peaksRate;
        }
        return 48000.0;
    }

    void setFamily (int f)
    {
        family = f;
        resampler.configure (nativeRate (f), hostRate);
        dcR = static_cast<float> (1.0 - 2.0 * 3.141592653589793 * 5.0 / nativeRate (f));
        dcX = dcY = 0.0f;
    }

    bool gateOpen() const
    {
        return MiModules::gateOpen (plaits) || MiModules::gateOpen (peaks);
    }

    void produceBlock()
    {
        float block[32];
        size_t n = 0;
        const auto& info = Engines::get (settings.engine);
        switch (static_cast<Engines::Family> (family))
        {
            case Engines::Family::Braids: MiModules::render (braids, settings, info.code, triggerPending, block); n = MiModules::braidsBlock; break;
            case Engines::Family::Plaits: MiModules::render (plaits, settings, info.code, triggerPending, block); n = MiModules::plaitsBlock; break;
            case Engines::Family::Peaks:  MiModules::render (peaks,  settings, info.code, triggerPending, block); n = MiModules::peaksBlock;  break;
        }
        for (size_t i = 0; i < n; ++i)
        {
            const float y = block[i] - dcX + dcR * dcY;
            dcX = block[i];
            dcY = y;
            block[i] = y;
        }
        resampler.push (block, n);

        // stop rendering after 0.4 s below -80 dBFS with no gate open
        float peak = 0.0f;
        for (size_t i = 0; i < n; ++i) peak = std::max (peak, std::abs (block[i]));
        quietSamples = peak > 1.0e-4f ? 0 : quietSamples + static_cast<int> (n);
        if (quietSamples > static_cast<int> (0.4 * nativeRate (family)) && ! triggerPending && ! gateOpen())
            active = false;
    }
};

std::unique_ptr<PadEngine> PadEngine::create (uint32_t seed)
{
    std::unique_ptr<PadEngine> e (new PadEngine());
    e->impl = new Impl();
    e->impl->seed = seed;
    e->impl->build();
    e->impl->setFamily (static_cast<int> (Engines::get (0).family));
    return e;
}

PadEngine::~PadEngine()
{
    if (impl != nullptr)
    {
        impl->destroyAll();
        delete impl;
    }
}

void PadEngine::prepare (double hostSampleRate)
{
    impl->hostRate = hostSampleRate > 0.0 ? hostSampleRate : 48000.0;
    impl->setFamily (static_cast<int> (Engines::get (impl->settings.engine).family));
}

void PadEngine::reset()
{
    // all sound off: silence now (no allocation - this runs on the audio thread). The modules keep their
    // internal state; a ringing filter left inside is inaudible and is re-excited by the next hit anyway.
    impl->triggerPending = false;
    impl->active = false;
    impl->quietSamples = 0;
    impl->resampler.reset();
}

void PadEngine::setSettings (const Settings& s)
{
    impl->settings = s;
    // Braids CYMB is a continuous metallic noise source: it never dies away by itself, so without the AD envelope
    // on the VCA one hit (or the preview when you pick the engine) would drone for ever. On a drum pad it always
    // plays through its envelope - AD ATK / AD DEC shape it (every factory CYMB sound already worked this way).
    if (Engines::get (s.engine).family == Engines::Family::Braids && Engines::get (s.engine).code == Engines::kBraidsCymbal)
        impl->settings.adVca = true;
    const int f = static_cast<int> (Engines::get (s.engine).family);
    if (f != impl->family)
        impl->setFamily (f);   // another module: its own rate, nothing left of the old sound
}

void PadEngine::trigger()
{
    impl->triggerPending = true;
    impl->active = true;
    impl->quietSamples = 0;
}

void PadEngine::render (float* out, int numSamples)
{
    if (! impl->active)
    {
        std::fill (out, out + numSamples, 0.0f);
        return;
    }
    auto& r = impl->resampler;
    for (int i = 0; i < numSamples; ++i)
    {
        while (r.available() < r.needed())
            impl->produceBlock();
        out[i] = r.next();
    }
}

bool PadEngine::isActive() const { return impl->active; }
int PadEngine::currentEngine() const { return impl->settings.engine; }
