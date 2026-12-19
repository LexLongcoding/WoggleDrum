// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Loads the built VST3 the way a DAW does - scan, instantiate, play, delete the
// instance, unload the library, shut JUCE down - and checks every step returns. Guards against "the host
// can't close" bugs (e.g. JUCE objects destroyed at library unload).
//   ./SynthHostTest "<path to Woggle Drum.vst3>"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cstdio>
// (The editor is not opened here: embedding a plug-in window needs a real desktop. SynthPaintBench creates,
// paints and destroys the editor in-process.)

int main (int argc, char** argv)
{
    if (argc < 2) { std::printf ("usage: SynthHostTest <plugin.vst3>\n"); return 2; }
    {
        juce::ScopedJuceInitialiser_GUI gui;
        for (int round = 0; round < 3; ++round)   // open and close the plug-in several times, like a session reload
        {
            juce::VST3PluginFormat format;
            juce::OwnedArray<juce::PluginDescription> found;
            format.findAllTypesForFile (found, argv[1]);
            if (found.isEmpty()) { std::printf ("FAIL: no plug-in found\n"); return 1; }
            juce::String error;
            auto instance = format.createInstanceFromDescription (*found[0], 48000.0, 512, error);
            if (instance == nullptr) { std::printf ("FAIL: %s\n", error.toRawUTF8()); return 1; }
            instance->enableAllBuses();
            instance->prepareToPlay (48000.0, 512);
            juce::AudioBuffer<float> buf (instance->getTotalNumOutputChannels(), 512);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (10, 36, (juce::uint8) 110), 0);
            midi.addEvent (juce::MidiMessage::noteOn (10, 49, (juce::uint8) 110), 100);
            for (int i = 0; i < 50; ++i) { instance->processBlock (buf, midi); midi.clear(); }
            std::printf ("round %d: %s, %d outputs, latency %d, played\n", round + 1, instance->getName().toRawUTF8(),
                         instance->getTotalNumOutputChannels(), instance->getLatencySamples());

            // TRIG: with KICK's trigger on WB CLOCK the pad plays by itself - no MIDI, transport stopped
            if (round == 0)
            {
                auto peakOf = [&] (int blocks)
                {
                    float peak = 0.0f;
                    for (int i = 0; i < blocks; ++i) { instance->processBlock (buf, midi); peak = juce::jmax (peak, buf.getMagnitude (0, 512)); }   // any output: enableAllBuses() puts each pad on its own
                    return peak;
                };
                juce::AudioProcessorParameter* trig = nullptr;
                for (auto* p : instance->getParameters())
                    if (p->getName (64) == "Kick Trigger Source") trig = p;
                if (trig == nullptr) { std::printf ("FAIL: no Kick Trigger Source parameter\n"); return 1; }
                peakOf (400);                                   // let the test hits ring out
                const float quiet = peakOf (100);
                trig->setValueNotifyingHost (0.25f);                // normalised 1 of 0..4: WB CLOCK
                const float loud = peakOf (200);                // ~2 s: the clock ticks several times
                trig->setValueNotifyingHost (0.0f);
                std::printf ("TRIG WB CLOCK: peak %.4f with no MIDI (was %.4f)\n", loud, quiet);
                if (! (loud > 0.05f && quiet < 0.01f)) { std::printf ("FAIL: TRIG didn't play the pad\n"); return 1; }

                // Braids CYMB on a pad whose AD>VCA is off (KICK starts on Plaits): one hit must die away, not drone
                juce::AudioProcessorParameter *engine = nullptr, *advca = nullptr;
                for (auto* p : instance->getParameters())
                {
                    if (p->getName (64) == "Kick Engine") engine = p;
                    if (p->getName (64) == "Kick Braids AD > VCA") advca = p;
                }
                if (engine == nullptr || advca == nullptr) { std::printf ("FAIL: no Kick Engine / AD > VCA parameter\n"); return 1; }
                peakOf (400);
                engine->setValueNotifyingHost (3.0f / 16.0f);   // BRAIDS CYMB (index 3 of 0..16)
                advca->setValueNotifyingHost (0.0f);
                peakOf (2);
                midi.addEvent (juce::MidiMessage::noteOn (10, 36, (juce::uint8) 110), 0);
                const float hit = peakOf (1);
                midi.clear();
                peakOf (280);                                   // ~3 s
                const float tail = peakOf (50);
                engine->setValueNotifyingHost (engine->getDefaultValue());
                std::printf ("BRAIDS CYMB, AD>VCA off: hit %.4f, after 3 s %.5f\n", hit, tail);
                if (! (hit > 0.01f && tail < 0.001f)) { std::printf ("FAIL: CYMB drones\n"); return 1; }
            }
            std::fflush (stdout);
            instance->releaseResources();
            instance.reset();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
        }
        std::printf ("instances deleted, shutting JUCE down\n");
    }
    std::printf ("PASS: host closed cleanly\n");
    return 0;
}
