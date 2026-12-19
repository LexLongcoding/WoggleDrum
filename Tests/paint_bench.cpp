// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Editor screenshots + paint cost + an offline demo render (no DAW needed).
//   cmake -B build -DSYNTH_BUILD_BENCH=ON && cmake --build build --target SynthPaintBench
//   ./SynthPaintBench <output folder>
// Writes view_rack.png, view_pad.png, view_seq.png, view_master.png, demo_loop.wav (a 4-bar pattern
// played by the internal sequencer through the whole bus) and prints the paint times.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    out.createDirectory();

    SynthProcessor p;
    p.setPlayConfigDetails (0, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512);

    // MIDI notes and clicked pads must play whether the DAW is stopped or playing (SOURCE = BOTH, the default)
    {
        struct FakeHost : juce::AudioPlayHead
        {
            bool playing = false; double ppq = 0.0;
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo i; i.setBpm (128.0); i.setIsPlaying (playing); i.setPpqPosition (ppq); i.setTimeInSamples ((juce::int64) (ppq * 22500));
                return i;
            }
        } host;
        p.setPlayHead (&host);
        auto silence = [&p] { for (int i = 0; i < 400; ++i) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p.processBlock (b, m); } };
        auto run = [&] (bool playing, bool midi, int pad)
        {
            silence();
            host.playing = playing;
            juce::MidiBuffer m;
            if (midi) m.addEvent (juce::MidiMessage::noteOn (10, PadMap::firstNote + pad, (juce::uint8) 110), 10);
            else p.auditionPad (pad);
            double peak = 0.0;
            for (int i = 0; i < 20; ++i)
            {
                juce::AudioBuffer<float> b (2, 512);
                p.processBlock (b, m); m.clear();
                if (playing) host.ppq += 512.0 / 22500.0;
                peak = juce::jmax (peak, (double) b.getMagnitude (0, 512));
            }
            host.playing = false;
            return peak;
        };
        for (bool playing : { false, true })
            for (bool midi : { true, false })
            {
                const double pk = run (playing, midi, PadMap::Snare);
                std::printf ("%s %s %s -> peak %.3f\n", pk > 0.05 ? "PASS" : "FAIL", midi ? "MIDI note" : "clicked pad",
                             playing ? "(DAW playing)" : "(DAW stopped)", pk);
            }
        p.setPlayHead (nullptr);
        silence();
    }

    // a demo pattern in slot 1: polymetric hats (length 7 / 5 / 11), 32-step kick + snare, toms and clap
    auto& pat = p.sequencer.patterns[0];
    using namespace PadMap;
    for (int t = 0; t < numPads; ++t) pat.length[t] = 32;
    for (int s : { 0, 6, 10, 16, 22, 26 }) pat.velocity[Kick][s] = 110;
    for (int s : { 4, 12, 20, 28 }) pat.velocity[Snare][s] = 100;
    pat.velocity[Snare2][31] = 70; pat.roll[Snare2][31] = 2;
    for (int s = 2; s < 32; s += 4) pat.velocity[OpenHat][s] = 85;
    for (int s = 0; s < 7; ++s) pat.velocity[ClosedHat][s] = (s % 2 == 0) ? 100 : 60;
    pat.length[ClosedHat] = 7;
    pat.velocity[Ride][0] = 80; pat.velocity[Ride][3] = 70; pat.length[Ride] = 5;
    pat.velocity[PedalHat][1] = 70; pat.velocity[PedalHat][5] = 60; pat.velocity[PedalHat][8] = 80; pat.length[PedalHat] = 11;
    pat.velocity[Crash][0] = 100;
    pat.velocity[LowTom][26] = 100; pat.velocity[LowMidTom][27] = 95; pat.velocity[HiMidTom][29] = 100; pat.velocity[HighTom][30] = 90;
    pat.velocity[LowFloorTom][24] = 100; pat.velocity[HighFloorTom][25] = 100;
    pat.velocity[SideStick][14] = 90; pat.velocity[Clap][12] = 100; pat.velocity[Clap][28] = 100;
    pat.shuffle = 20;

    // render 4 bars at 128 BPM on the own clock (PLAY)
    {
        p.playRequested = true;
        auto* tempo = p.apvts.getParameter ("seq_tempo");
        tempo->setValueNotifyingHost (tempo->convertTo0to1 (128.0f));
        if (auto* sync = p.apvts.getParameter ("seq_sync")) sync->setValueNotifyingHost (0.0f);
        const int total = (int) (48000.0 * 60.0 / 128.0 * 16.0 + 48000.0 * 2.0);
        juce::AudioBuffer<float> all (2, total), block (2, 512);
        juce::MidiBuffer midi;
        double peak = 0.0;
        const auto t0 = juce::Time::getHighResolutionTicks();
        for (int pos = 0; pos < total; pos += 512)
        {
            const int n = juce::jmin (512, total - pos);
            juce::AudioBuffer<float> b (2, n);
            if (pos > (int) (48000.0 * 60.0 / 128.0 * 16.0)) p.playRequested = false;
            p.processBlock (b, midi);
            for (int c = 0; c < 2; ++c) all.copyFrom (c, pos, b, c, 0, n);
            peak = juce::jmax (peak, (double) b.getMagnitude (0, n));
        }
        const double secs = (double) (juce::Time::getHighResolutionTicks() - t0) / (double) juce::Time::getHighResolutionTicksPerSecond();
        std::printf ("demo: %d samples, peak %.3f, rendered in %.2f s (%.1f%% of real time)\n", total, peak, secs, 100.0 * secs / (total / 48000.0));
        juce::WavAudioFormat wav;
        auto file = out.getChildFile ("demo_loop.wav");
        file.deleteFile();
        if (auto stream = std::unique_ptr<juce::OutputStream> (file.createOutputStream()))
            if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), 48000.0, 2, 24, {}, 0)))
            {
                stream.release();
                w->writeFromAudioSampleBuffer (all, 0, total);
            }
    }

    // every factory kit: play the demo pattern for 2 bars, check level and sanity
    {
        int problems = 0;
        for (int k = 0; k < (int) p.patches.getEntries().size(); ++k)
        {
            if (! p.patches.getEntries()[(size_t) k].factory) continue;
            p.patches.load (k);
            p.reset();
            const bool calibrate = juce::SystemStats::getEnvironmentVariable ("KIT_CALIBRATE", {}).isNotEmpty();
            float kitLevel = p.apvts.getRawParameterValue ("master_level")->load();
            if (calibrate)   // measure unprotected at unity, print the level that stages this kit
            {
                p.apvts.getParameter ("master_protect")->setValueNotifyingHost (0.0f);
                p.apvts.getParameter ("master_level")->setValueNotifyingHost (1.0f);
            }
            p.playRequested = true;
            double peak = 0.0, sum = 0.0; long n = 0; bool bad = false;
            const int total = (int) (48000.0 * 60.0 / 128.0 * 8.0);
            for (int pos = 0; pos < total; pos += 512)
            {
                juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
                p.processBlock (b, m);
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < 512; ++i)
                    {
                        const float v = b.getSample (c, i);
                        bad |= ! std::isfinite (v);
                        peak = juce::jmax (peak, (double) std::abs (v)); sum += v * v; ++n;
                    }
            }
            p.playRequested = false;
            for (int i = 0; i < 200; ++i) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p.processBlock (b, m); }
            const double rmsDb = 10.0 * std::log10 (sum / (double) n + 1e-12);
            if (calibrate)
            {
                const double lv = juce::jlimit (0.25, 1.0, juce::jmin (0.89 / peak, std::pow (10.0, (-14.0 - rmsDb) / 20.0)));
                std::printf ("CAL %s|%.2f\n", p.patches.getEntries()[(size_t) k].name.toRawUTF8(), lv);
                juce::ignoreUnused (kitLevel);
            }
            const bool flag = bad || peak > 0.985 || rmsDb < -30.0;
            problems += flag ? 1 : 0;
            std::printf ("%s kit %-22s peak %.3f  rms %6.1f dB\n", flag ? "!!" : "  ",
                         p.patches.getEntries()[(size_t) k].name.toRawUTF8(), peak, rmsDb);
        }
        std::printf ("kits checked, %d flagged\n", problems);
        p.patches.load (0);
    }

    // pad loudness per kit (KIT_PADCAL=1): each pad alone, velocity 100, bus effects off
    if (juce::SystemStats::getEnvironmentVariable ("KIT_PADCAL", {}).isNotEmpty())
    {
        for (int k = 0; k < (int) p.patches.getEntries().size(); ++k)
        {
            if (! p.patches.getEntries()[(size_t) k].factory) continue;
            p.patches.load (k);
            p.apvts.getParameter ("master_protect")->setValueNotifyingHost (0.0f);
            p.apvts.getParameter ("master_level")->setValueNotifyingHost (1.0f);
            for (int pad = 0; pad < PadMap::numPads; ++pad)
            {
                for (int i = 0; i < 300; ++i) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p.processBlock (b, m); }
                juce::MidiBuffer m;
                m.addEvent (juce::MidiMessage::noteOn (10, PadMap::firstNote + pad, (juce::uint8) 100), 0);
                double peak = 0.0, sum = 0.0; long n = 0;
                for (int i = 0; i < 19; ++i)   // ~200 ms
                {
                    juce::AudioBuffer<float> b (2, 512);
                    p.processBlock (b, m); m.clear();
                    for (int c = 0; c < 2; ++c)
                        for (int j = 0; j < 512; ++j) { const float v = b.getSample (c, j); peak = juce::jmax (peak, (double) std::abs (v)); sum += v * v; ++n; }
                }
                const float level = p.apvts.getRawParameterValue (Params::padId (pad, "level"))->load();
                std::printf ("PADCAL|%s|%d|%.4f|%.2f|%.3f\n", p.patches.getEntries()[(size_t) k].name.toRawUTF8(), pad, peak,
                             10.0 * std::log10 (sum / (double) n + 1e-12), level);
            }
        }
        return 0;
    }

    // voice presets: a factory voice into a pad, saved as a file, loaded into another pad - same sound, mix kept
    {
        const auto& f = VoicePresets::factory();
        int fi = -1;
        for (int i = 0; i < (int) f.size(); ++i) if (f[(size_t) i].name == "WOGGLE MACHINE // SNARE") fi = i;
        auto val = [&p] (int pad, const char* sfx) { return p.apvts.getRawParameterValue (Params::padId (pad, sfx))->load(); };
        const float levelBefore = val (PadMap::LowTom, "level"), panBefore = val (PadMap::LowTom, "pan");
        p.applyVoice (PadMap::Snare, f[(size_t) juce::jmax (0, fi)].voice, "TEST");
        const bool saved = p.saveUserVoice (PadMap::Snare, "BENCH TEST VOICE");
        const auto file = SynthProcessor::getVoiceFolder().getChildFile (juce::String ("BENCH TEST VOICE") + SynthProcessor::voiceFileExtension);
        const bool loaded = p.loadUserVoice (PadMap::LowTom, file);
        int diffs = 0;
        for (const auto& pp : Params::padParams())
        {
            const std::string sx (pp.suffix);
            if (sx == "level" || sx == "pan") continue;
            if (std::abs (val (PadMap::Snare, pp.suffix) - val (PadMap::LowTom, pp.suffix)) > 1e-4f) ++diffs;
            if (pp.modulatable)
                for (const char* cv : { "_cvs", "_cvd" })
                    if (std::abs (val (PadMap::Snare, (sx + cv).c_str()) - val (PadMap::LowTom, (sx + cv).c_str())) > 1e-4f) ++diffs;
        }
        const bool mixKept = val (PadMap::LowTom, "level") == levelBefore && val (PadMap::LowTom, "pan") == panBefore;
        std::printf ("%s voice presets: %d factory voices, save %d, load %d, %d differences, level/pan kept %d\n",
                     fi >= 0 && saved && loaded && diffs == 0 && mixKept ? "PASS" : "FAIL", (int) f.size(), saved, loaded, diffs, mixKept);
        file.deleteFile();
        p.patches.load (0);
        for (auto& v : p.voicePresetName) v.clear();
    }

    // trigger some pads so meters / glow show something, then screenshot each view
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    ed->setSize (Theme::designWidth, Theme::designHeight);
    auto* editor = dynamic_cast<SynthEditor*> (ed.get());
    for (int k = 0; k < (int) p.patches.getEntries().size(); ++k)   // a kit with CV routings, to show them
        if (p.patches.getEntries()[(size_t) k].name == "WOGGLE MACHINE") p.patches.load (k);
    editor->selectPad (PadMap::Snare);
    p.voicePresetName[PadMap::Snare] = "WOGGLE MACHINE // SNARE";
    p.setPadTrigger (PadMap::Snare, Mod::TrigClock);       // TRIG: shown in the pad panel, the tiles and the routings
    p.setPadTrigger (PadMap::ClosedHat, Mod::TrigBurst);
    const char* names[] = { "view_rack.png", "view_pad.png", "view_seq.png", "view_woggle.png" };
    for (int v = 0; v < 4; ++v)
    {
        editor->showView (v);
        for (int i = 0; i < 60; ++i)   // a few frames: let the tube warm up, scopes fill
        {
            juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
            if (i == 0) { p.playRequested = true; }
            p.processBlock (b, m);
            juce::MessageManager::getInstance()->runDispatchLoopUntil (5);
            editor->tickView();
        }
        const auto t0 = juce::Time::getHighResolutionTicks();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const double ms = (double) (juce::Time::getHighResolutionTicks() - t0) * 1000.0 / (double) juce::Time::getHighResolutionTicksPerSecond();
        std::printf ("%-16s full paint %.1f ms\n", names[v], ms);
        juce::PNGImageFormat png;
        auto f = out.getChildFile (names[v]);
        f.deleteFile();
        if (auto s = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            png.writeImageToStream (img, *s);
    }
    p.playRequested = false;

    // MIDI learn overlay on the pad view
    {
        editor->showView (1);
        editor->setLearnMode (true);
        for (int i = 0; i < 5; ++i) { juce::MessageManager::getInstance()->runDispatchLoopUntil (5); editor->tickView(); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat png;
        auto f = out.getChildFile ("learn_mode.png");
        f.deleteFile();
        if (auto s = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            png.writeImageToStream (img, *s);
        editor->setLearnMode (false);
    }

    // a real mouse click on each rack strip's note bar and each pad tile must play its voice
    {
        std::vector<PadControl*> controls;
        std::function<void (juce::Component*)> collect = [&] (juce::Component* c)
        {
            if (auto* pc = dynamic_cast<PadControl*> (c)) controls.push_back (pc);
            for (auto* ch : c->getChildren()) collect (ch);
        };
        int ok = 0, total = 0;
        for (int v : { 0, 1 })   // rack view (note bars), pad view (tiles)
        {
            editor->showView (v);
            controls.clear();
            collect (ed.get());
            for (auto* pc : controls)
            {
                if (! pc->isShowing() && ! pc->isVisible()) continue;
                for (int i = 0; i < 300; ++i) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p.processBlock (b, m); }
                auto src = juce::Desktop::getInstance().getMainMouseSource();
                const auto pos = pc->getLocalBounds().getCentre().toFloat();
                juce::MouseEvent e (src, pos, juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                    pc, pc, juce::Time::getCurrentTime(), pos, juce::Time::getCurrentTime(), 1, false);
                pc->mouseDown (e);
                double peak = 0.0;
                for (int i = 0; i < 80; ++i) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p.processBlock (b, m); peak = juce::jmax (peak, (double) b.getMagnitude (0, 512)); }
                ++total; ok += peak > 0.01 ? 1 : 0;
                if (peak <= 0.01) std::printf ("FAIL click on %s (%s) silent\n", PadMap::names[(size_t) pc->getPad()], v == 0 ? "rack" : "pad view");
            }
        }
        std::printf ("%s mouse clicks: %d of %d pads / note bars played their voice\n", ok == total && total > 0 ? "PASS" : "FAIL", ok, total);
    }
    ed.reset();
    return 0;
}
