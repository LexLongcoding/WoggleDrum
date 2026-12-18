// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Kits.h"

namespace Kits
{
    namespace
    {
        // Braids voice: engine, PITCH (semitones), TIMBRE, COLOR (0-1), LEVEL, extras
        Voice B (const char* engine, float pitch, float timbre, float color, float level, Values extra = {})
        {
            return { engine, Values { { "b_pitch", pitch }, { "b_timbre", timbre }, { "b_color", color }, { "level", level } } + extra };
        }
        // Plaits voice: engine, FREQ (semitones), HARMONICS, TIMBRE, MORPH, LEVEL, extras
        Voice P (const char* engine, float note, float harm, float timbre, float morph, float level, Values extra = {})
        {
            return { engine, Values { { "pl_note", note }, { "pl_harm", harm }, { "pl_timbre", timbre }, { "pl_morph", morph }, { "level", level } } + extra };
        }
        // Peaks voice: engine, the four knobs, LEVEL, extras
        Voice K (const char* engine, float k1, float k2, float k3, float k4, float level, Values extra = {})
        {
            return { engine, Values { { "pk_1", k1 }, { "pk_2", k2 }, { "pk_3", k3 }, { "pk_4", k4 }, { "level", level } } + extra };
        }
        Values pan (float p) { return { { "pan", p } }; }
        Values aux() { return { { "pl_out", 1 } }; }
        Values vca (int decay, int attack = 0) { return { { "b_advca", 1 }, { "b_dec", static_cast<float> (decay) }, { "b_atk", static_cast<float> (attack) } }; }

        using namespace Mod;
    }

    const std::vector<Kit>& factoryKits()
    {
        static const std::vector<Kit> kits = []
        {
            std::vector<Kit> k;

            //------------------------------------------------------------------
            {
                Kit kit { "FIRST LIGHT", "Soft Plaits kit; the Woggle Bug gently drifts the hats and snare.", {}, {}, {} };
                kit.pads = {{
                    P ("PLAITS BASS DRUM", 30, 0.3f, 0.35f, 0.55f, 0.63f),
                    B ("BRAIDS DRUM", 79, 0.1f, 0.55f, 0.56f, pan (0.1f)),
                    P ("PLAITS SNARE", 53, 0.45f, 0.4f, 0.45f, 0.95f, cv ("pl_timbre", Smooth, 0.25f)),
                    P ("PLAITS PARTICLE", 72, 0.3f, 0.8f, 0.7f, 0.79f, Values { { "pl_decay", 0.16f } }),
                    K ("PEAKS SD", 0.5f, 0.45f, 0.5f, 0.45f, 0.79f),
                    K ("PEAKS BD", 0.95f, 0.35f, 0.45f, 0.5f, 0.45f, pan (-0.35f)),
                    P ("PLAITS HI-HAT", 63, 0.45f, 0.5f, 0.18f, 0.95f, pan (0.2f) + cv ("pl_timbre", Woggle, 0.3f)),
                    P ("PLAITS BASS DRUM", 40, 0.15f, 0.4f, 0.55f, 0.64f, pan (-0.2f)),
                    P ("PLAITS HI-HAT", 66, 0.4f, 0.45f, 0.12f, 0.79f, pan (0.25f)),
                    P ("PLAITS BASS DRUM", 45, 0.15f, 0.4f, 0.5f, 0.68f, pan (-0.05f)),
                    P ("PLAITS HI-HAT", 63, 0.45f, 0.45f, 0.55f, 0.54f, pan (0.2f) + cv ("pl_morph", Smooth, 0.15f)),
                    P ("PLAITS BASS DRUM", 48, 0.15f, 0.4f, 0.5f, 0.61f, pan (0.1f)),
                    P ("PLAITS BASS DRUM", 52, 0.15f, 0.45f, 0.48f, 0.61f, pan (0.25f)),
                    P ("PLAITS HI-HAT", 58, 0.75f, 0.4f, 0.82f, 0.51f, pan (-0.3f)),
                    P ("PLAITS MODAL", 59, 0.3f, 0.4f, 0.25f, 0.71f, pan (0.35f)),
                    P ("PLAITS HI-HAT", 72, 0.25f, 0.55f, 0.75f, 0.37f, aux() + pan (0.35f) + cv ("pl_timbre", Lfo1, 0.15f)),
                }};
                kit.mod.wbDiv = 8;  kit.mod.wbSmooth = 0.6f; kit.mod.wbWoggle = 0.4f; kit.mod.wbBurst = 0.1f;
                kit.mod.lfo1 = { Sine, 0.12f, Free, 2, 0.0f };
                kit.bus = { { "master_level", 0.59f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "808 DAWN", "All Braids: the 808-style KICK and SNAR, CYMB hats through the AD VCA, KICK toms.", {}, {}, {} };
                kit.pads = {{
                    B ("BRAIDS KICK", 31, 0.55f, 0.4f, 0.49f),
                    B ("BRAIDS DRUM", 81, 0.08f, 0.7f, 0.58f, pan (0.1f)),
                    B ("BRAIDS SNAR", 50, 0.45f, 0.55f, 0.80f),
                    B ("BRAIDS SNAR", 58, 0.2f, 0.9f, 0.76f, vca (6)),
                    B ("BRAIDS SNAR", 54, 0.7f, 0.3f, 0.78f),
                    B ("BRAIDS KICK", 40, 0.5f, 0.4f, 0.49f, pan (-0.35f)),
                    B ("BRAIDS CYMB", 96, 0.8f, 0.3f, 1.00f, vca (4) + pan (0.2f)),
                    B ("BRAIDS KICK", 43, 0.5f, 0.45f, 0.51f, pan (-0.2f)),
                    B ("BRAIDS CYMB", 100, 0.85f, 0.25f, 1.00f, vca (3) + pan (0.25f)),
                    B ("BRAIDS KICK", 46, 0.48f, 0.45f, 0.55f, pan (-0.05f)),
                    B ("BRAIDS CYMB", 96, 0.8f, 0.3f, 0.72f, vca (8) + pan (0.2f)),
                    B ("BRAIDS KICK", 50, 0.45f, 0.5f, 0.60f, pan (0.1f)),
                    B ("BRAIDS KICK", 53, 0.45f, 0.5f, 0.63f, pan (0.25f)),
                    B ("BRAIDS CYMB", 70, 0.7f, 0.7f, 0.50f, vca (11) + pan (-0.3f)),
                    B ("BRAIDS KICK", 57, 0.42f, 0.55f, 0.70f, pan (0.35f)),
                    B ("BRAIDS BELL", 84, 0.55f, 0.35f, 0.52f, pan (0.35f)),
                }};
                kit.bus = { { "master_level", 0.71f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "PEAKS PRESSURE", "Peaks' drum generators everywhere: BD, SD, the FM drum as toms and percussion, the 808 hat.", {}, {}, {} };
                kit.pads = {{
                    K ("PEAKS BD", 0.45f, 0.65f, 0.5f, 0.55f, 0.47f),
                    K ("PEAKS FM DRUM", 0.85f, 0.7f, 0.12f, 0.75f, 0.58f, pan (0.1f)),
                    K ("PEAKS SD", 0.5f, 0.5f, 0.65f, 0.45f, 0.82f),
                    K ("PEAKS FM DRUM", 0.9f, 0.15f, 0.2f, 1.0f, 0.74f),
                    K ("PEAKS SD", 0.7f, 0.35f, 0.85f, 0.3f, 0.76f),
                    K ("PEAKS FM DRUM", 0.18f, 0.35f, 0.55f, 0.5f, 0.41f, pan (-0.35f)),
                    K ("PEAKS HI-HAT", 0.5f, 0.5f, 0.5f, 0.5f, 0.77f, pan (0.2f)),
                    K ("PEAKS FM DRUM", 0.24f, 0.35f, 0.55f, 0.5f, 0.41f, pan (-0.2f)),
                    K ("PEAKS FM DRUM", 1.0f, 0.95f, 0.05f, 0.95f, 0.65f, pan (0.25f)),
                    K ("PEAKS FM DRUM", 0.3f, 0.35f, 0.5f, 0.5f, 0.43f, pan (-0.05f)),
                    K ("PEAKS FM DRUM", 1.0f, 1.0f, 0.4f, 1.0f, 0.46f, pan (0.2f)),
                    K ("PEAKS FM DRUM", 0.36f, 0.35f, 0.5f, 0.5f, 0.43f, pan (0.1f)),
                    K ("PEAKS FM DRUM", 0.42f, 0.35f, 0.45f, 0.5f, 0.45f, pan (0.25f)),
                    K ("PEAKS FM DRUM", 1.0f, 1.0f, 0.75f, 1.0f, 0.35f, pan (-0.3f)),
                    K ("PEAKS FM DRUM", 0.5f, 0.4f, 0.45f, 0.5f, 0.44f, pan (0.35f)),
                    K ("PEAKS FM DRUM", 0.95f, 0.85f, 0.55f, 0.85f, 0.33f, pan (0.35f)),
                }};
                kit.bus = { { "master_level", 0.69f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "PLAITS LAB", "Plaits' whole percussion bank: string and modal toms, noise and particle claps, granular ride.", {}, {}, {} };
                kit.pads = {{
                    P ("PLAITS BASS DRUM", 29, 0.55f, 0.5f, 0.45f, 0.72f, aux()),
                    P ("PLAITS MODAL", 76, 0.65f, 0.7f, 0.15f, 0.76f, pan (0.1f)),
                    P ("PLAITS SNARE", 55, 0.6f, 0.55f, 0.4f, 0.85f, aux()),
                    P ("PLAITS NOISE", 76, 0.55f, 0.8f, 0.55f, 0.83f, Values { { "pl_decay", 0.12f } }),
                    P ("PLAITS SNARE", 57, 0.75f, 0.3f, 0.35f, 0.74f),
                    P ("PLAITS STRING", 40, 0.25f, 0.5f, 0.25f, 1.00f, pan (-0.35f)),
                    P ("PLAITS HI-HAT", 66, 0.7f, 0.6f, 0.18f, 0.93f, aux() + pan (0.2f)),
                    P ("PLAITS STRING", 43, 0.25f, 0.5f, 0.25f, 1.00f, pan (-0.2f)),
                    P ("PLAITS PARTICLE", 84, 0.6f, 0.95f, 0.85f, 0.61f, Values { { "pl_decay", 0.08f } } + pan (0.25f)),
                    P ("PLAITS MODAL", 47, 0.2f, 0.35f, 0.3f, 0.75f, pan (-0.05f)),
                    P ("PLAITS HI-HAT", 66, 0.7f, 0.55f, 0.6f, 0.64f, aux() + pan (0.2f)),
                    P ("PLAITS MODAL", 50, 0.2f, 0.35f, 0.3f, 0.75f, pan (0.1f)),
                    P ("PLAITS MODAL", 54, 0.2f, 0.35f, 0.3f, 0.71f, pan (0.25f)),
                    P ("PLAITS NOISE", 88, 0.8f, 0.95f, 0.3f, 0.58f, Values { { "pl_decay", 0.55f }, { "pl_colour", 0.8f } } + pan (-0.3f)),
                    P ("PLAITS MODAL", 59, 0.2f, 0.35f, 0.3f, 0.71f, pan (0.35f)),
                    P ("PLAITS GRANULAR", 84, 0.2f, 0.8f, 0.3f, 0.80f, Values { { "pl_decay", 0.42f } } + pan (0.35f)),
                }};
                kit.bus = { { "master_level", 0.84f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "WOGGLE MACHINE", "The Woggle Bug plays the kit: stepped tom pitches, woggling snare tone, burst-driven hats.", {}, {}, {} };
                kit.pads = {{
                    P ("PLAITS BASS DRUM", 31, 0.45f, 0.4f, 0.5f, 0.77f, cv ("pl_timbre", Woggle, 0.25f)),
                    B ("BRAIDS DRUM", 76, 0.12f, 0.6f, 0.59f, pan (0.1f) + cv ("b_color", Stepped, 0.5f)),
                    P ("PLAITS SNARE", 54, 0.55f, 0.45f, 0.42f, 0.89f, cv ("pl_timbre", Woggle, 0.6f) + cv ("pl_harm", Smooth, 0.3f)),
                    P ("PLAITS PARTICLE", 74, 0.35f, 0.85f, 0.72f, 0.79f, Values { { "pl_decay", 0.14f } } + cv ("pl_note", Stepped, 0.15f)),
                    K ("PEAKS SD", 0.55f, 0.55f, 0.6f, 0.4f, 0.80f, cv ("pk_3", Burst, 0.4f)),
                    B ("BRAIDS KICK", 40, 0.5f, 0.45f, 0.54f, pan (-0.35f) + cv ("b_pitch", Stepped, 0.12f)),
                    P ("PLAITS HI-HAT", 64, 0.55f, 0.55f, 0.2f, 0.94f, pan (0.2f) + cv ("pl_morph", Burst, 0.3f) + cv ("pl_timbre", Woggle, 0.4f)),
                    B ("BRAIDS KICK", 43, 0.5f, 0.45f, 0.48f, pan (-0.2f) + cv ("b_pitch", Stepped, 0.12f)),
                    B ("BRAIDS CYMB", 84, 0.7f, 0.45f, 0.86f, vca (4) + pan (0.2f) + cv ("b_color", Woggle, 0.5f)),
                    B ("BRAIDS KICK", 46, 0.48f, 0.45f, 0.48f, pan (-0.05f) + cv ("b_pitch", Stepped, 0.12f)),
                    P ("PLAITS HI-HAT", 64, 0.55f, 0.5f, 0.55f, 0.77f, pan (0.2f) + cv ("pl_morph", Smooth, 0.35f)),
                    B ("BRAIDS KICK", 50, 0.45f, 0.5f, 0.74f, pan (0.1f) + cv ("b_pitch", Stepped, 0.12f)),
                    P ("PLAITS BASS DRUM", 52, 0.25f, 0.5f, 0.5f, 0.58f, aux() + pan (0.25f) + cv ("pl_note", Woggle, 0.12f)),
                    B ("BRAIDS CYMB", 66, 0.75f, 0.65f, 0.59f, vca (11) + pan (-0.3f) + cv ("b_timbre", Smooth, 0.4f)),
                    P ("PLAITS MODAL", 57, 0.35f, 0.45f, 0.28f, 0.70f, pan (0.35f) + cv ("pl_harm", Stepped, 0.6f)),
                    P ("PLAITS HI-HAT", 70, 0.3f, 0.6f, 0.78f, 0.33f, aux() + pan (0.35f) + cv ("pl_timbre", Lfo1, 0.3f)),
                }};
                kit.mod = {};
                kit.mod.wbDiv = 8; kit.mod.wbSmooth = 0.3f; kit.mod.wbWoggle = 0.8f; kit.mod.wbBurst = 0.45f;
                kit.mod.lfo1 = { Triangle, 0.25f, DrumClock, 1, 0.0f };
                kit.bus = { { "master_level", 0.57f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "BIT RISE", "Braids' BITS and RATE settings, swept by the LFOs and the Woggle Bug.", {}, {}, {} };
                kit.pads = {{
                    B ("BRAIDS KICK", 31, 0.5f, 0.4f, 0.51f, Values { { "b_bits", 4 } } + cv ("b_rate", Lfo1, -0.15f)),
                    B ("BRAIDS DRUM", 78, 0.1f, 0.6f, 0.53f, Values { { "b_bits", 2 }, { "b_rate", 3 } } + pan (0.1f)),
                    B ("BRAIDS SNAR", 52, 0.5f, 0.6f, 0.78f, Values { { "b_bits", 3 }, { "b_rate", 4 } } + cv ("b_bits", Stepped, 0.4f)),
                    B ("BRAIDS SNAR", 60, 0.15f, 0.95f, 0.73f, vca (6) + Values { { "b_bits", 1 }, { "b_rate", 3 } }),
                    B ("BRAIDS SNAR", 56, 0.7f, 0.3f, 0.76f, Values { { "b_rate", 2 } } + cv ("b_rate", Lfo2, 0.3f)),
                    B ("BRAIDS KICK", 40, 0.5f, 0.4f, 0.49f, Values { { "b_bits", 3 } } + pan (-0.35f)),
                    B ("BRAIDS CYMB", 96, 0.8f, 0.3f, 1.00f, vca (4) + Values { { "b_rate", 3 } } + pan (0.2f) + cv ("b_rate", Woggle, 0.4f)),
                    B ("BRAIDS KICK", 43, 0.5f, 0.45f, 0.51f, Values { { "b_bits", 3 } } + pan (-0.2f)),
                    B ("BRAIDS CYMB", 100, 0.85f, 0.25f, 1.00f, vca (3) + Values { { "b_bits", 2 } } + pan (0.25f)),
                    B ("BRAIDS KICK", 46, 0.48f, 0.45f, 0.54f, Values { { "b_bits", 3 } } + pan (-0.05f)),
                    B ("BRAIDS CYMB", 96, 0.8f, 0.3f, 0.72f, vca (8) + Values { { "b_rate", 2 } } + pan (0.2f) + cv ("b_bits", Lfo1, 0.5f)),
                    B ("BRAIDS KICK", 50, 0.45f, 0.5f, 0.59f, Values { { "b_bits", 3 } } + pan (0.1f)),
                    B ("BRAIDS BELL", 72, 0.35f, 0.5f, 0.82f, Values { { "b_bits", 2 }, { "b_rate", 2 } } + pan (0.25f)),
                    B ("BRAIDS CYMB", 70, 0.7f, 0.7f, 0.50f, vca (11) + Values { { "b_bits", 3 } } + pan (-0.3f) + cv ("b_rate", Lfo2, -0.4f)),
                    B ("BRAIDS BELL", 79, 0.4f, 0.55f, 0.66f, Values { { "b_bits", 1 }, { "b_rate", 3 } } + pan (0.35f)),
                    B ("BRAIDS BELL", 91, 0.6f, 0.3f, 0.50f, Values { { "b_bits", 4 } } + pan (0.35f) + cv ("b_bits", Smooth, 0.6f)),
                }};
                kit.mod.lfo1 = { RampDown, 0.5f, DrumClock, 2, 0.0f };
                kit.mod.lfo2 = { SampleHold, 4.0f, DrumClock, 8, 0.0f };
                kit.bus = { { "master_level", 0.66f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "MODAL GARDEN", "Tuned modal and string percussion (a pentatonic set of toms) with bells and soft hats.", {}, {}, {} };
                kit.pads = {{
                    P ("PLAITS BASS DRUM", 33, 0.25f, 0.35f, 0.6f, 0.62f),
                    P ("PLAITS MODAL", 81, 0.8f, 0.6f, 0.18f, 0.86f, pan (0.1f)),
                    P ("PLAITS SNARE", 57, 0.4f, 0.55f, 0.4f, 0.93f),
                    P ("PLAITS STRING", 69, 0.7f, 0.9f, 0.2f, 1.00f),
                    P ("PLAITS MODAL", 62, 0.55f, 0.8f, 0.2f, 0.78f),
                    P ("PLAITS MODAL", 45, 0.1f, 0.3f, 0.45f, 0.59f, pan (-0.35f)),
                    P ("PLAITS HI-HAT", 68, 0.3f, 0.65f, 0.15f, 0.85f, pan (0.2f)),
                    P ("PLAITS MODAL", 48, 0.1f, 0.3f, 0.45f, 0.59f, pan (-0.2f)),
                    P ("PLAITS STRING", 76, 0.6f, 0.9f, 0.12f, 0.77f, pan (0.25f)),
                    P ("PLAITS MODAL", 50, 0.1f, 0.3f, 0.45f, 0.60f, pan (-0.05f)),
                    P ("PLAITS HI-HAT", 68, 0.3f, 0.6f, 0.5f, 0.62f, pan (0.2f)),
                    P ("PLAITS MODAL", 52, 0.1f, 0.3f, 0.45f, 0.61f, pan (0.1f)),
                    P ("PLAITS MODAL", 55, 0.1f, 0.3f, 0.45f, 0.61f, pan (0.25f)),
                    B ("BRAIDS BELL", 74, 0.75f, 0.3f, 0.49f, pan (-0.3f)),
                    P ("PLAITS MODAL", 57, 0.1f, 0.3f, 0.45f, 0.59f, pan (0.35f) + cv ("pl_harm", Smooth, 0.2f)),
                    B ("BRAIDS BELL", 86, 0.7f, 0.15f, 0.43f, pan (0.35f) + cv ("b_color", Lfo1, 0.2f)),
                }};
                kit.mod.lfo1 = { SmoothRandom, 0.3f, Free, 2, 0.0f };
                kit.bus = { { "master_level", 0.77f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "GOLDEN HOUR", "Warm and long: a deep kick, soft hats, low toms and a long Braids cymbal.", {}, {}, {} };
                kit.pads = {{
                    P ("PLAITS BASS DRUM", 28, 0.5f, 0.3f, 0.7f, 0.56f),
                    B ("BRAIDS DRUM", 72, 0.2f, 0.45f, 0.54f, pan (0.1f)),
                    P ("PLAITS SNARE", 51, 0.5f, 0.3f, 0.55f, 0.88f),
                    P ("PLAITS PARTICLE", 70, 0.25f, 0.8f, 0.7f, 0.79f, Values { { "pl_decay", 0.22f } }),
                    K ("PEAKS SD", 0.4f, 0.7f, 0.45f, 0.7f, 0.79f),
                    K ("PEAKS BD", 0.85f, 0.3f, 0.35f, 0.62f, 0.40f, pan (-0.35f)),
                    P ("PLAITS HI-HAT", 60, 0.4f, 0.35f, 0.22f, 0.73f, pan (0.2f)),
                    P ("PLAITS BASS DRUM", 38, 0.15f, 0.3f, 0.65f, 0.57f, pan (-0.2f)),
                    P ("PLAITS HI-HAT", 62, 0.35f, 0.35f, 0.14f, 0.73f, pan (0.25f)),
                    P ("PLAITS BASS DRUM", 42, 0.15f, 0.3f, 0.62f, 0.63f, pan (-0.05f)),
                    P ("PLAITS HI-HAT", 60, 0.4f, 0.3f, 0.62f, 0.54f, pan (0.2f)),
                    P ("PLAITS BASS DRUM", 45, 0.15f, 0.3f, 0.6f, 0.63f, pan (0.1f)),
                    P ("PLAITS BASS DRUM", 49, 0.15f, 0.3f, 0.58f, 0.56f, pan (0.25f)),
                    B ("BRAIDS CYMB", 62, 0.6f, 0.7f, 0.47f, vca (12) + pan (-0.3f)),
                    P ("PLAITS BASS DRUM", 53, 0.15f, 0.3f, 0.56f, 0.57f, pan (0.35f)),
                    P ("PLAITS HI-HAT", 67, 0.25f, 0.4f, 0.82f, 0.57f, aux() + pan (0.35f)),
                }};
                kit.bus = { { "master_level", 0.69f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "DUST AND GRAIN", "Textures: particle, granular and clocked-noise percussion, moved by the Woggle Bug.", {}, {}, {} };
                kit.pads = {{
                    P ("PLAITS BASS DRUM", 30, 0.7f, 0.55f, 0.4f, 0.56f),
                    P ("PLAITS PARTICLE", 90, 0.7f, 0.95f, 0.9f, 0.66f, Values { { "pl_decay", 0.06f } } + pan (0.1f)),
                    P ("PLAITS NOISE", 64, 0.45f, 0.7f, 0.5f, 0.77f, Values { { "pl_decay", 0.2f } } + cv ("pl_harm", Woggle, 0.4f)),
                    P ("PLAITS PARTICLE", 72, 0.5f, 0.9f, 0.6f, 0.83f, Values { { "pl_decay", 0.2f } }),
                    P ("PLAITS NOISE", 70, 0.6f, 0.9f, 0.3f, 0.95f, Values { { "pl_decay", 0.12f } }),
                    P ("PLAITS GRANULAR", 40, 0.1f, 0.5f, 0.6f, 0.63f, Values { { "pl_decay", 0.25f } } + pan (-0.35f)),
                    P ("PLAITS NOISE", 96, 0.95f, 0.98f, 0.2f, 1.00f, Values { { "pl_decay", 0.05f } } + pan (0.2f) + cv ("pl_timbre", Stepped, 0.15f)),
                    P ("PLAITS GRANULAR", 44, 0.1f, 0.5f, 0.6f, 0.62f, Values { { "pl_decay", 0.25f } } + pan (-0.2f)),
                    P ("PLAITS PARTICLE", 96, 0.9f, 1.0f, 0.95f, 0.61f, Values { { "pl_decay", 0.04f } } + pan (0.25f)),
                    P ("PLAITS GRANULAR", 47, 0.1f, 0.5f, 0.6f, 0.62f, Values { { "pl_decay", 0.25f } } + pan (-0.05f)),
                    P ("PLAITS NOISE", 96, 0.95f, 0.98f, 0.2f, 0.87f, Values { { "pl_decay", 0.3f } } + pan (0.2f) + cv ("pl_morph", Smooth, 0.3f)),
                    P ("PLAITS GRANULAR", 51, 0.1f, 0.5f, 0.6f, 0.64f, Values { { "pl_decay", 0.25f } } + pan (0.1f)),
                    P ("PLAITS GRANULAR", 54, 0.1f, 0.5f, 0.6f, 0.63f, Values { { "pl_decay", 0.25f } } + pan (0.25f)),
                    P ("PLAITS PARTICLE", 84, 0.8f, 1.0f, 0.3f, 0.44f, Values { { "pl_decay", 0.6f } } + pan (-0.3f)),
                    P ("PLAITS GRANULAR", 58, 0.3f, 0.6f, 0.5f, 0.76f, Values { { "pl_decay", 0.3f } } + pan (0.35f) + cv ("pl_harm", Woggle, 0.5f)),
                    P ("PLAITS GRANULAR", 86, 0.5f, 0.9f, 0.2f, 0.95f, Values { { "pl_decay", 0.45f } } + pan (0.35f) + cv ("pl_timbre", Lfo2, 0.3f)),
                }};
                kit.mod.wbDiv = 9; kit.mod.wbWoggle = 0.7f;
                kit.mod.lfo2 = { SmoothRandom, 1.5f, DrumClock, 6, 0.0f };
                kit.bus = { { "master_level", 1.00f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "METAL CHIMES", "Braids' additive BELL and DRUM as metallic percussion, ring-mod hats from Plaits AUX.", {}, {}, {} };
                kit.pads = {{
                    B ("BRAIDS KICK", 31, 0.45f, 0.35f, 0.54f),
                    B ("BRAIDS DRUM", 84, 0.08f, 0.85f, 0.57f, pan (0.1f)),
                    P ("PLAITS SNARE", 56, 0.65f, 0.6f, 0.38f, 0.84f, aux()),
                    B ("BRAIDS DRUM", 88, 0.05f, 1.0f, 0.70f, pan (-0.1f)),
                    B ("BRAIDS SNAR", 55, 0.45f, 0.75f, 0.66f),
                    B ("BRAIDS DRUM", 52, 0.35f, 0.3f, 0.64f, pan (-0.35f)),
                    P ("PLAITS HI-HAT", 70, 0.15f, 0.7f, 0.2f, 0.62f, aux() + pan (0.2f)),
                    B ("BRAIDS DRUM", 55, 0.35f, 0.3f, 0.64f, pan (-0.2f)),
                    P ("PLAITS HI-HAT", 74, 0.1f, 0.75f, 0.12f, 0.63f, aux() + pan (0.25f)),
                    B ("BRAIDS DRUM", 59, 0.35f, 0.35f, 0.64f, pan (-0.05f)),
                    P ("PLAITS HI-HAT", 70, 0.15f, 0.65f, 0.55f, 0.50f, aux() + pan (0.2f)),
                    B ("BRAIDS DRUM", 62, 0.35f, 0.35f, 0.62f, pan (0.1f)),
                    B ("BRAIDS BELL", 67, 0.5f, 0.6f, 0.79f, pan (0.25f)),
                    B ("BRAIDS CYMB", 74, 0.85f, 0.55f, 0.56f, vca (12) + pan (-0.3f)),
                    B ("BRAIDS BELL", 72, 0.55f, 0.6f, 0.73f, pan (0.35f) + cv ("b_color", Woggle, 0.3f)),
                    B ("BRAIDS BELL", 79, 0.85f, 0.2f, 0.40f, pan (0.35f)),
                }};
                kit.bus = { { "master_level", 0.91f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "HORIZON FM", "The AUX models: Plaits' FM snare and oscillator kick, Peaks' FM drum toms.", {}, {}, {} };
                kit.pads = {{
                    P ("PLAITS BASS DRUM", 32, 0.6f, 0.6f, 0.5f, 0.69f, aux()),
                    K ("PEAKS FM DRUM", 0.8f, 0.8f, 0.1f, 0.6f, 0.56f, pan (0.1f)),
                    P ("PLAITS SNARE", 57, 0.45f, 0.7f, 0.42f, 0.83f, aux()),
                    K ("PEAKS FM DRUM", 0.95f, 0.2f, 0.18f, 1.0f, 0.75f),
                    P ("PLAITS SNARE", 61, 0.7f, 0.85f, 0.3f, 0.76f, aux()),
                    K ("PEAKS FM DRUM", 0.15f, 0.6f, 0.55f, 0.4f, 0.41f, pan (-0.35f)),
                    P ("PLAITS HI-HAT", 68, 0.5f, 0.65f, 0.18f, 0.76f, aux() + pan (0.2f)),
                    K ("PEAKS FM DRUM", 0.21f, 0.6f, 0.55f, 0.4f, 0.41f, pan (-0.2f)),
                    P ("PLAITS HI-HAT", 72, 0.4f, 0.7f, 0.1f, 0.71f, aux() + pan (0.25f)),
                    K ("PEAKS FM DRUM", 0.27f, 0.6f, 0.5f, 0.4f, 0.42f, pan (-0.05f) + cv ("pk_2", Lfo2, 0.3f)),
                    P ("PLAITS HI-HAT", 68, 0.5f, 0.6f, 0.55f, 0.60f, aux() + pan (0.2f)),
                    K ("PEAKS FM DRUM", 0.33f, 0.6f, 0.5f, 0.4f, 0.42f, pan (0.1f) + cv ("pk_2", Lfo2, 0.3f)),
                    K ("PEAKS FM DRUM", 0.39f, 0.6f, 0.45f, 0.4f, 0.44f, pan (0.25f) + cv ("pk_2", Lfo2, 0.3f)),
                    P ("PLAITS HI-HAT", 56, 0.85f, 0.45f, 0.85f, 0.57f, aux() + pan (-0.3f)),
                    K ("PEAKS FM DRUM", 0.46f, 0.6f, 0.45f, 0.4f, 0.43f, pan (0.35f)),
                    P ("PLAITS HI-HAT", 75, 0.2f, 0.65f, 0.75f, 0.40f, aux() + pan (0.35f)),
                }};
                kit.mod.lfo2 = { Sine, 0.25f, DrumClock, 2, 0.25f };
                kit.bus = { { "master_level", 0.81f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "SOLAR FLARE", "Hot and punchy: the Plaits kick driven hard, cracking snares, short metallic hats.", {}, {}, {} };
                kit.pads = {{
                    P ("PLAITS BASS DRUM", 31, 0.85f, 0.65f, 0.42f, 0.40f),
                    B ("BRAIDS DRUM", 80, 0.06f, 0.8f, 0.57f, pan (0.1f)),
                    K ("PEAKS SD", 0.65f, 0.4f, 0.8f, 0.35f, 0.79f),
                    P ("PLAITS NOISE", 74, 0.5f, 0.85f, 0.6f, 0.99f, Values { { "pl_decay", 0.1f } }),
                    B ("BRAIDS SNAR", 56, 0.6f, 0.8f, 0.66f),
                    K ("PEAKS BD", 1.0f, 0.8f, 0.7f, 0.35f, 0.54f, pan (-0.35f)),
                    B ("BRAIDS CYMB", 98, 0.9f, 0.2f, 1.00f, vca (3) + pan (0.2f)),
                    P ("PLAITS BASS DRUM", 42, 0.6f, 0.55f, 0.42f, 0.53f, pan (-0.2f)),
                    B ("BRAIDS CYMB", 102, 0.9f, 0.2f, 1.00f, vca (2) + pan (0.25f)),
                    P ("PLAITS BASS DRUM", 45, 0.6f, 0.55f, 0.42f, 0.51f, pan (-0.05f)),
                    B ("BRAIDS CYMB", 98, 0.9f, 0.25f, 0.93f, vca (7) + pan (0.2f)),
                    P ("PLAITS BASS DRUM", 48, 0.6f, 0.55f, 0.42f, 0.54f, pan (0.1f)),
                    P ("PLAITS BASS DRUM", 52, 0.6f, 0.55f, 0.42f, 0.54f, pan (0.25f)),
                    B ("BRAIDS CYMB", 72, 0.8f, 0.75f, 0.53f, vca (10) + pan (-0.3f)),
                    P ("PLAITS BASS DRUM", 55, 0.6f, 0.55f, 0.42f, 0.59f, pan (0.35f)),
                    P ("PLAITS HI-HAT", 74, 0.45f, 0.7f, 0.65f, 0.48f, pan (0.35f)),
                }};
                kit.bus = { { "master_level", 0.76f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "MORNING FOG", "Dark, low-passed and slow: the LPG colour turned down, smooth Woggle drift on every MORPH.", {}, {}, {} };
                kit.pads = {{
                    P ("PLAITS BASS DRUM", 29, 0.2f, 0.2f, 0.6f, 0.68f),
                    P ("PLAITS MODAL", 70, 0.4f, 0.2f, 0.2f, 0.81f, pan (0.1f)),
                    P ("PLAITS SNARE", 52, 0.35f, 0.25f, 0.5f, 0.95f, cv ("pl_morph", Smooth, 0.2f)),
                    P ("PLAITS PARTICLE", 66, 0.25f, 0.7f, 0.6f, 0.79f, Values { { "pl_decay", 0.2f }, { "pl_colour", 0.2f } }),
                    K ("PEAKS SD", 0.35f, 0.75f, 0.35f, 0.6f, 0.81f),
                    K ("PEAKS BD", 0.8f, 0.2f, 0.25f, 0.6f, 0.36f, pan (-0.35f)),
                    P ("PLAITS HI-HAT", 58, 0.35f, 0.25f, 0.2f, 0.74f, pan (0.2f) + cv ("pl_timbre", Smooth, 0.2f)),
                    P ("PLAITS BASS DRUM", 38, 0.1f, 0.2f, 0.65f, 0.61f, pan (-0.2f)),
                    P ("PLAITS HI-HAT", 60, 0.3f, 0.25f, 0.12f, 0.83f, pan (0.25f)),
                    P ("PLAITS BASS DRUM", 42, 0.1f, 0.2f, 0.62f, 0.65f, pan (-0.05f)),
                    P ("PLAITS HI-HAT", 58, 0.35f, 0.2f, 0.6f, 0.58f, pan (0.2f) + cv ("pl_morph", Smooth, 0.25f)),
                    P ("PLAITS BASS DRUM", 45, 0.1f, 0.2f, 0.6f, 0.71f, pan (0.1f)),
                    P ("PLAITS BASS DRUM", 49, 0.1f, 0.2f, 0.58f, 0.69f, pan (0.25f)),
                    P ("PLAITS NOISE", 72, 0.3f, 0.5f, 0.4f, 0.63f, Values { { "pl_decay", 0.7f }, { "pl_colour", 0.15f } } + pan (-0.3f) + cv ("pl_harm", Smooth, 0.3f)),
                    P ("PLAITS STRING", 57, 0.2f, 0.4f, 0.3f, 1.00f, pan (0.35f)),
                    P ("PLAITS HI-HAT", 64, 0.2f, 0.3f, 0.8f, 0.65f, aux() + pan (0.35f) + cv ("pl_morph", Smooth, 0.15f)),
                }};
                kit.mod.wbDiv = 2; kit.mod.wbSmooth = 0.85f; kit.mod.wbWoggle = 0.2f; kit.mod.wbBurst = 0.0f;
                kit.bus = { { "master_level", 0.75f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "CHAOS CHOIR", "Every pitch on a random voltage: S+H and Woggle Bug steps make each hit a new note.", {}, {}, {} };
                kit.pads = {{
                    P ("PLAITS BASS DRUM", 31, 0.5f, 0.45f, 0.5f, 0.66f, cv ("pl_note", Lfo1, 0.04f)),
                    B ("BRAIDS DRUM", 76, 0.15f, 0.6f, 0.54f, pan (0.1f) + cv ("b_pitch", Stepped, 0.25f)),
                    P ("PLAITS SNARE", 54, 0.55f, 0.45f, 0.42f, 0.83f, cv ("pl_note", Stepped, 0.12f)),
                    P ("PLAITS PARTICLE", 74, 0.5f, 0.85f, 0.72f, 1.00f, Values { { "pl_decay", 0.15f } } + cv ("pl_note", Woggle, 0.2f)),
                    B ("BRAIDS SNAR", 52, 0.5f, 0.6f, 0.76f, cv ("b_pitch", Lfo1, 0.15f)),
                    P ("PLAITS STRING", 45, 0.3f, 0.6f, 0.25f, 1.00f, pan (-0.35f) + cv ("pl_note", Stepped, 0.2f)),
                    P ("PLAITS HI-HAT", 64, 0.55f, 0.55f, 0.2f, 0.94f, pan (0.2f) + cv ("pl_note", Stepped, 0.2f)),
                    P ("PLAITS STRING", 50, 0.3f, 0.6f, 0.25f, 1.00f, pan (-0.2f) + cv ("pl_note", Stepped, 0.2f)),
                    B ("BRAIDS CYMB", 90, 0.7f, 0.45f, 1.00f, vca (4) + pan (0.25f) + cv ("b_pitch", Woggle, 0.2f)),
                    P ("PLAITS MODAL", 52, 0.5f, 0.5f, 0.3f, 0.75f, pan (-0.05f) + cv ("pl_note", Lfo1, 0.25f)),
                    P ("PLAITS HI-HAT", 64, 0.55f, 0.5f, 0.55f, 0.57f, pan (0.2f) + cv ("pl_note", Smooth, 0.15f)),
                    P ("PLAITS MODAL", 55, 0.5f, 0.5f, 0.3f, 0.74f, pan (0.1f) + cv ("pl_note", Lfo1, 0.25f)),
                    B ("BRAIDS BELL", 74, 0.45f, 0.5f, 0.83f, pan (0.25f) + cv ("b_pitch", Stepped, 0.3f)),
                    P ("PLAITS GRANULAR", 72, 0.6f, 0.7f, 0.4f, 0.62f, Values { { "pl_decay", 0.5f } } + pan (-0.3f) + cv ("pl_note", Woggle, 0.25f)),
                    P ("PLAITS MODAL", 62, 0.5f, 0.5f, 0.3f, 0.70f, pan (0.35f) + cv ("pl_note", Stepped, 0.3f)),
                    B ("BRAIDS BELL", 86, 0.6f, 0.4f, 0.49f, pan (0.35f) + cv ("b_pitch", Lfo2, 0.2f)),
                }};
                kit.mod.wbDiv = 8; kit.mod.wbWoggle = 0.75f; kit.mod.wbBurst = 0.2f;
                kit.mod.lfo1 = { SampleHold, 3.0f, DrumClock, 6, 0.0f };
                kit.mod.lfo2 = { SmoothRandom, 0.8f, Free, 4, 0.0f };
                kit.bus = { { "master_level", 0.62f } };
                k.push_back (kit);
            }
            //------------------------------------------------------------------
            {
                Kit kit { "ZENITH", "A bit of everything at full height: the best of all three modules in one kit.", {}, {}, {} };
                kit.pads = {{
                    K ("PEAKS BD", 0.5f, 0.6f, 0.55f, 0.5f, 0.49f),
                    B ("BRAIDS DRUM", 78, 0.1f, 0.65f, 0.57f, pan (0.1f)),
                    P ("PLAITS SNARE", 55, 0.6f, 0.5f, 0.42f, 0.86f),
                    P ("PLAITS PARTICLE", 74, 0.35f, 0.85f, 0.72f, 0.79f, Values { { "pl_decay", 0.14f } }),
                    B ("BRAIDS SNAR", 54, 0.5f, 0.65f, 0.72f),
                    P ("PLAITS BASS DRUM", 38, 0.2f, 0.45f, 0.55f, 0.56f, aux() + pan (-0.35f)),
                    P ("PLAITS HI-HAT", 66, 0.6f, 0.6f, 0.2f, 0.91f, pan (0.2f) + cv ("pl_timbre", Woggle, 0.2f)),
                    P ("PLAITS BASS DRUM", 42, 0.2f, 0.45f, 0.55f, 0.56f, aux() + pan (-0.2f)),
                    K ("PEAKS HI-HAT", 0.5f, 0.5f, 0.5f, 0.5f, 0.72f, pan (0.25f)),
                    K ("PEAKS FM DRUM", 0.28f, 0.45f, 0.5f, 0.45f, 0.43f, pan (-0.05f)),
                    P ("PLAITS HI-HAT", 66, 0.6f, 0.55f, 0.58f, 0.58f, pan (0.2f)),
                    K ("PEAKS FM DRUM", 0.34f, 0.45f, 0.5f, 0.45f, 0.43f, pan (0.1f)),
                    B ("BRAIDS KICK", 53, 0.45f, 0.5f, 0.63f, pan (0.25f)),
                    B ("BRAIDS CYMB", 68, 0.75f, 0.65f, 0.52f, vca (11) + pan (-0.3f)),
                    P ("PLAITS MODAL", 59, 0.35f, 0.45f, 0.28f, 0.76f, pan (0.35f)),
                    B ("BRAIDS BELL", 88, 0.65f, 0.3f, 0.54f, pan (0.35f) + cv ("b_timbre", Lfo1, 0.15f)),
                }};
                kit.mod.lfo1 = { Triangle, 0.2f, DrumClock, 1, 0.0f };
                kit.bus = { { "master_level", 0.86f } };
                k.push_back (kit);
            }
            return k;
        }();
        return kits;
    }
}
