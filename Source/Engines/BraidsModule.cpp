// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Braids, driven as braids/braids.cc drives it: once per 24-sample block at 96 kHz the AD envelope runs, TIMBRE
// and COLOR get the envelope's modulation, pitch gets drift and AD->FM, a trigger strikes the oscillator, and
// the block is rendered and sent through the sample-rate / bit reduction, VCA and signature waveshaper.
// The code between the "braids.cc" markers is the firmware's, with its knob/CV reads replaced by our settings.

#include "MiModules.h"
#include "EngineCatalog.h"

#include "braids/envelope.h"
#include "braids/macro_oscillator.h"
#include "braids/signature_waveshaper.h"
#include "braids/vco_jitter_source.h"

#include <algorithm>
#include <cstring>
#include <new>

static_assert (Engines::kBraidsBell == braids::MACRO_OSC_SHAPE_STRUCK_BELL, "Braids shape table");
static_assert (Engines::kBraidsDrum == braids::MACRO_OSC_SHAPE_STRUCK_DRUM, "Braids shape table");
static_assert (Engines::kBraidsKick == braids::MACRO_OSC_SHAPE_KICK, "Braids shape table");
static_assert (Engines::kBraidsCymbal == braids::MACRO_OSC_SHAPE_CYMBAL, "Braids shape table");
static_assert (Engines::kBraidsSnare == braids::MACRO_OSC_SHAPE_SNARE, "Braids shape table");

namespace
{
    // braids.cc
    const uint16_t bit_reduction_masks[] = {
        0xc000,
        0xe000,
        0xf000,
        0xf800,
        0xff00,
        0xfff0,
        0xffff };

    const uint16_t decimation_factors[] = { 24, 12, 6, 4, 3, 2, 1 };
    // end braids.cc
}

struct MiModules::Braids
{
    braids::MacroOscillator osc;
    braids::Envelope envelope;
    braids::SignatureWaveshaper ws;
    braids::VcoJitterSource jitter_source;
    uint16_t gain_lp;
};

MiModules::Braids* MiModules::createBraids (uint32_t seed)
{
    void* mem = ::operator new (sizeof (Braids));
    std::memset (mem, 0, sizeof (Braids));
    auto* b = new (mem) Braids;
    b->osc.Init();
    b->envelope.Init();
    b->ws.Init (seed);
    b->jitter_source.Init();
    return b;
}

void MiModules::destroy (Braids* b)
{
    if (b == nullptr) return;
    b->~Braids();
    ::operator delete (static_cast<void*> (b));
}

void MiModules::render (Braids* b, const PadEngine::Settings& s, int shape, bool& trigger_flag, float* out)
{
    using namespace braids;
    auto& osc = b->osc;
    auto& envelope = b->envelope;
    auto& ws = b->ws;
    auto& jitter_source = b->jitter_source;
    auto& gain_lp = b->gain_lp;
    const size_t kBlockSize = braidsBlock;
    int16_t render_buffer[braidsBlock];
    uint8_t sync_buffer[braidsBlock];

    // braids.cc RenderBlock()
    envelope.Update(
        s.adAttack * 8,
        s.adDecay * 8);
    uint32_t ad_value = envelope.Render();

    osc.set_shape(static_cast<MacroOscillatorShape>(shape));

    // Set timbre and color: CV + internal modulation.
    uint16_t parameters[2];
    for (uint16_t i = 0; i < 2; ++i) {
      int32_t value = i == 0 ? s.braidsTimbre : s.braidsColor;
      int32_t ad_mod_setting = i == 0 ? s.adTimbre : s.adColor;
      value += ad_value * ad_mod_setting >> 5;
      CONSTRAIN(value, 0, 32767);
      parameters[i] = value;
    }
    osc.set_parameters(parameters[0], parameters[1]);

    int32_t pitch = s.braidsPitch;
    pitch += jitter_source.Render(s.drift);
    pitch += ad_value * s.adFm >> 7;

    if (pitch > 16383) {
      pitch = 16383;
    } else if (pitch < 0) {
      pitch = 0;
    }
    osc.set_pitch(pitch);

    if (trigger_flag) {
      osc.Strike();
      envelope.Trigger(ENV_SEGMENT_ATTACK);
      trigger_flag = false;
    }

    memset(sync_buffer, 0, kBlockSize);
    osc.Render(sync_buffer, render_buffer, kBlockSize);

    // Copy to DAC buffer with sample rate and bit reduction applied.
    int16_t held_sample = 0;
    size_t decimation_factor = decimation_factors[std::clamp (s.rate, 0, 6)];
    uint16_t bit_mask = bit_reduction_masks[std::clamp (s.bits, 0, 6)];
    int32_t gain = s.adVca ? ad_value : 65535;
    uint16_t signature = s.signature * s.signature * 4095;
    for (size_t i = 0; i < kBlockSize; ++i) {
      if ((i % decimation_factor) == 0) {
        held_sample = render_buffer[i] & bit_mask;
      }
      int16_t sample = held_sample * gain_lp >> 16;
      gain_lp += (gain - gain_lp) >> 4;
      int16_t warped = ws.Transform(sample);
      render_buffer[i] = Mix(sample, warped, signature);
    }
    // end braids.cc

    for (size_t i = 0; i < kBlockSize; ++i)
        out[i] = static_cast<float> (render_buffer[i]) * (1.0f / 32768.0f);
}
