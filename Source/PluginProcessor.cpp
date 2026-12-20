// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::String noteText (float v)
    {
        const int n = juce::roundToInt (v);
        const int cents = juce::roundToInt ((v - static_cast<float> (n)) * 100.0f);
        auto t = juce::MidiMessage::getMidiNoteName (n, true, true, 3);
        if (cents != 0) t << (cents > 0 ? " +" : " ") << cents << "c";
        return t;
    }

    juce::AudioParameterFloatAttributes attributesFor (const Params::Spec& spec)
    {
        using U = Params::Unit;
        auto a = juce::AudioParameterFloatAttributes().withAutomatable (spec.automatable);
        switch (spec.unit)
        {
            case U::Time:
                return a.withLabel ("s")
                    .withStringFromValueFunction ([] (float v, int)
                    {
                        return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms"
                                        : juce::String (v, 2) + " s";
                    })
                    .withValueFromStringFunction ([] (const juce::String& t)
                    {
                        const float v = t.getFloatValue();
                        return t.containsIgnoreCase ("ms") ? v / 1000.0f : v;
                    });
            case U::Hz:
                return a.withLabel ("Hz")
                    .withStringFromValueFunction ([] (float v, int)
                    {
                        return v < 20.0f ? juce::String (v, v < 1.0f ? 2 : 1) + " Hz" : juce::String (juce::roundToInt (v)) + " Hz";
                    })
                    .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
            case U::Semitones:
                return a.withLabel ("st")
                    .withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " st"; })
                    .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
            case U::Note:
                return a.withLabel ("")
                    .withStringFromValueFunction ([] (float v, int) { return noteText (v); })
                    .withValueFromStringFunction ([] (const juce::String& t)
                    {
                        // a number (MIDI note) or a note name ("C2", "F#1")
                        if (t.containsOnly ("0123456789.-+ ")) return t.getFloatValue();
                        for (int n = 0; n < 128; ++n)
                            if (juce::MidiMessage::getMidiNoteName (n, true, true, 3).equalsIgnoreCase (t.trim()))
                                return static_cast<float> (n);
                        return t.getFloatValue();
                    });
            case U::Pan:
                return a.withLabel ("")
                    .withStringFromValueFunction ([] (float v, int)
                    {
                        const int pc = juce::roundToInt (std::abs (v) * 100.0f);
                        return pc == 0 ? juce::String ("C") : juce::String (pc) + (v < 0.0f ? " L" : " R");
                    })
                    .withValueFromStringFunction ([] (const juce::String& t)
                    {
                        const float v = t.getFloatValue() / 100.0f;
                        return t.containsIgnoreCase ("L") ? -v : v;
                    });
            case U::Choice:
            {
                const auto* names = spec.choices;
                const int n = spec.numChoices;
                return a.withLabel ("")
                    .withStringFromValueFunction ([names, n] (float v, int)
                    {
                        const int i = juce::jlimit (0, juce::jmax (0, n - 1), juce::roundToInt (v));
                        return names != nullptr ? juce::String (names[i]) : juce::String (i);
                    })
                    .withValueFromStringFunction ([names, n] (const juce::String& t)
                    {
                        for (int i = 0; i < n && names != nullptr; ++i)
                            if (t.trim().equalsIgnoreCase (names[i])) return static_cast<float> (i);
                        return t.getFloatValue();
                    });
            }
            case U::Toggle:
                return a.withLabel ("")
                    .withStringFromValueFunction ([] (float v, int) { return juce::String (v >= 0.5f ? "ON" : "OFF"); })
                    .withValueFromStringFunction ([] (const juce::String& t)
                    {
                        return t.trim().equalsIgnoreCase ("on") || t.getFloatValue() >= 0.5f ? 1.0f : 0.0f;
                    });
            case U::Integer:
                return a.withLabel ("")
                    .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)); })
                    .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
            case U::Ratio:
                return a.withLabel (":1")
                    .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + ":1"; })
                    .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
            case U::Bipolar:
            case U::Depth:
                return a.withLabel ("%")
                    .withStringFromValueFunction ([] (float v, int)
                    {
                        const int pc = juce::roundToInt (v * 100.0f);
                        return (pc > 0 ? "+" : "") + juce::String (pc) + "%";
                    })
                    .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() / 100.0f; });
            case U::Decibels:
                return a.withLabel ("dB")
                    .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB"; })
                    .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
            case U::Milliseconds:
                return a.withLabel ("ms")
                    .withStringFromValueFunction ([] (float v, int) { return v < 10.0f ? juce::String (v, 1) + " ms" : juce::String (juce::roundToInt (v)) + " ms"; })
                    .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
            case U::Width:
                return a.withLabel ("%")
                    .withStringFromValueFunction ([] (float v, int) { return v < 0.005f ? juce::String ("MONO") : juce::String (juce::roundToInt (v * 100.0f)) + "%"; })
                    .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() / 100.0f; });
            case U::Percent:
                break;
        }
        return a.withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; })
            .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() / 100.0f; });
    }

    bool isStepped (Params::Unit u)
    {
        return u == Params::Unit::Integer || u == Params::Unit::Toggle || u == Params::Unit::Choice;
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout SynthProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& s : Params::specs)
    {
        juce::NormalisableRange<float> range (s.min, s.max);
        if (s.centre > 0.0f)
            range.setSkewForCentre (s.centre);
        if (isStepped (s.unit))
            range.interval = 1.0f;
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { s.id, s.version }, s.name,
                                                                 range, s.def, attributesFor (s)));
    }

    // Sequencer (not in Params::specs, so patches and knob CC learn leave them alone)
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { seqSourceId, 1 }, "Seq Source",
                                                              juce::StringArray { "Internal", "MIDI", "Both" }, 2));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { seqTempoId, 1 }, "Seq Tempo",
                                                             juce::NormalisableRange<float> (40.0f, 300.0f, 1.0f), 120.0f,
                                                             juce::AudioParameterFloatAttributes().withLabel ("BPM")));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { seqSyncId, 1 }, "Seq Sync Tempo", true));
    for (int t = 0; t < dseq::kSeqTracks; ++t)
    {
        const juce::String name (PadMap::names[static_cast<size_t> (t)]);
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { seqMuteId (t), 1 }, "Seq Mute " + name, false));
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { seqSoloId (t), 1 }, "Seq Solo " + name, false));
    }
    return layout;
}

const char* SynthProcessor::trackKey (int track)
{
    return PadMap::keys[static_cast<size_t> (juce::jlimit (0, dseq::kSeqTracks - 1, track))];
}

juce::String SynthProcessor::seqMuteId (int track) { return juce::String ("seq_mute_") + trackKey (track); }
juce::String SynthProcessor::seqSoloId (int track) { return juce::String ("seq_solo_") + trackKey (track); }

int SynthProcessor::paramIndexForId (const juce::String& id)
{
    return Params::indexOf (id.toStdString());
}

SynthProcessor::SynthProcessor()
    : AudioProcessor (makeBuses()),
      apvts (*this, nullptr, "DRUMSYNTH", createLayout())
{
    paramList.resize (static_cast<size_t> (Params::numParams));
    raw.resize (static_cast<size_t> (Params::numParams));
    for (int i = 0; i < Params::numParams; ++i)
    {
        paramList[static_cast<size_t> (i)] = apvts.getParameter (Params::specs[static_cast<size_t> (i)].id);
        raw[static_cast<size_t> (i)] = apvts.getRawParameterValue (Params::specs[static_cast<size_t> (i)].id);
    }
    buildIndexTable();
    for (int pad = 0; pad < PadMap::numPads; ++pad)
    {
        engines[static_cast<size_t> (pad)] = PadEngine::create (0x2f6b1a37u * static_cast<uint32_t> (pad + 1));
        for (auto& m : modView[static_cast<size_t> (pad)]) m.store (-1.0f);
    }
    choke.fill (1.0f);
    for (auto& c : ccToParam)
        c.store (-1);

    seqSource = apvts.getRawParameterValue (seqSourceId);
    seqTempo  = apvts.getRawParameterValue (seqTempoId);
    seqSync   = apvts.getRawParameterValue (seqSyncId);
    for (int t = 0; t < dseq::kSeqTracks; ++t)
    {
        seqMutes[static_cast<size_t> (t)] = apvts.getRawParameterValue (seqMuteId (t));
        seqSolos[static_cast<size_t> (t)] = apvts.getRawParameterValue (seqSoloId (t));
    }
    for (int s = 0; s < dseq::kPatternSlots; ++s)
        slotKeys[static_cast<size_t> (s)].store (firstSlotKey + s);
    noteHolds.fill (-1);
    markPatternsSaved();   // empty patterns count as "not modified"
}

void SynthProcessor::ensureCapacity (int n)
{
    if (n <= blockCapacity) return;
    blockCapacity = n;
    for (auto& b : padBuf) b.assign (static_cast<size_t> (n), 0.0f);
    mono.assign (static_cast<size_t> (n), 0.0f);
}

void SynthProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    blockCapacity = 0;
    ensureCapacity (juce::jmax (1, samplesPerBlock));
    for (auto& e : engines)
    {
        e->prepare (currentRate);
        e->reset();
    }
    choke.fill (1.0f);
    choking.fill (false);
    lastGainL.fill (0.0f);
    lastGainR.fill (0.0f);
    mod.reset();
    numPending = 0;
    updateVoiceParams();
}

// Multi-out (as in Dzira): the main stereo output, then one stereo output per pad, off until switched on in
// the DAW. A pad whose output is on plays only there: dry (no room send, no bus processing), through OUTPUT LEVEL.
juce::AudioProcessor::BusesProperties SynthProcessor::makeBuses()
{
    auto buses = BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true);
    for (const char* name : PadMap::names)
        buses = buses.withOutput (name, juce::AudioChannelSet::stereo(), false);
    return buses;
}

bool SynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()
        || ! layouts.getMainInputChannelSet().isDisabled())
        return false;
    for (int b = 1; b < layouts.outputBuses.size(); ++b)   // each pad's own output: off, stereo or mono
    {
        const auto& set = layouts.outputBuses.getReference (b);
        if (! set.isDisabled() && set != juce::AudioChannelSet::stereo() && set != juce::AudioChannelSet::mono())
            return false;
    }
    return true;
}

void SynthProcessor::updateVoiceParams()
{
    // raw[] holds each parameter's atomic value, looked up once in the constructor, so nothing here allocates
    // or searches on the audio thread. The pads' own controls are read per control block (resolvePad).
    auto ip = [this] (int i) { return juce::roundToInt (pv (i)); };
    Mod::WoggleBug::Params w;
    w.rateHz = pv (mx.wbRate); w.sync = ip (mx.wbSync); w.division = ip (mx.wbDiv);
    w.smooth = pv (mx.wbSmooth); w.woggle = pv (mx.wbWoggle); w.burst = pv (mx.wbBurst);
    auto lfo = [&] (const std::array<int, 5>& ix)
    {
        Mod::Lfo::Params l;
        l.shape = ip (ix[0]); l.rateHz = pv (ix[1]); l.sync = ip (ix[2]); l.division = ip (ix[3]); l.phase = pv (ix[4]);
        return l;
    };
    mod.setParams (w, lfo (mx.lfo1), lfo (mx.lfo2));

}

int SynthProcessor::indexFor (const char* prefix, const char* suffix)
{
    const int i = paramIndexForId (juce::String (prefix) + "_" + suffix);
    jassert (i >= 0);   // every parameter used here must exist in Params::specs
    return juce::jmax (0, i);
}

void SynthProcessor::buildIndexTable()
{
    for (int pad = 0; pad < PadMap::numPads; ++pad)
    {
        for (int slot = 0; slot < Params::numPadSlots; ++slot)
            slotIx[static_cast<size_t> (pad)][static_cast<size_t> (slot)] = { Params::padParamIndex (pad, slot),
                                                                             Params::cvSourceIndex (pad, slot),
                                                                             Params::cvDepthIndex (pad, slot) };
    }
    mx.wbRate = indexFor ("wb", "rate"); mx.wbSync = indexFor ("wb", "sync"); mx.wbDiv = indexFor ("wb", "div");
    mx.wbSmooth = indexFor ("wb", "smooth"); mx.wbWoggle = indexFor ("wb", "woggle"); mx.wbBurst = indexFor ("wb", "burst");
    for (int l = 0; l < 2; ++l)
    {
        auto& a = l == 0 ? mx.lfo1 : mx.lfo2;
        const char* pre = l == 0 ? "lfo1" : "lfo2";
        a = { indexFor (pre, "shape"), indexFor (pre, "rate"), indexFor (pre, "sync"), indexFor (pre, "div"), indexFor (pre, "phase") };
    }
    bx = { indexFor ("master", "level"), indexFor ("master", "protect") };
}

//==============================================================================
void SynthProcessor::resetAllVoices()
{
    for (auto& e : engines) e->reset();
    choke.fill (1.0f);
    choking.fill (false);
    numPending = 0;
}

// Handles one MIDI message at sample `pos` of the current block. Note-ons on a pattern trigger key hold
// that slot in the sequencer; other note-ons become trigger events (possibly dropped or delayed by the
// Bio-Neural Engine). `fire` is the sequencer's hit callback (a late trigger key can catch a step).
template <typename Fire>
void SynthProcessor::handleMidi (const juce::MidiMessage& m, int pos, int numSamples,
                                         dseq::Sequencer::Source source, Fire& fire)
{
    if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        resetAllVoices();
        numEvents = 0;
        sequencer.allKeysUp();
        noteHolds.fill (-1);
        return;
    }

    if (m.isController())
    {
        handleController (m.getControllerNumber(), m.getControllerValue());
        return;
    }

    if (m.isNoteOff())
    {
        // undo exactly what this note's note-on did, even if the keys changed in between
        auto& hold = noteHolds[static_cast<size_t> (m.getNoteNumber())];
        if (hold >= 0)
            sequencer.keyUp (hold);
        hold = -1;
        return;
    }

    if (! m.isNoteOn())
        return;

    const int note = m.getNoteNumber();

    // Trigger key learn: the next note becomes the slot's key (and doesn't start it playing).
    if (const int slot = learnSlot.exchange (-1); slot >= 0)
    {
        assignSlotKey (slot, note);
        lastLearnedNote.store (note);
        learnCount.fetch_add (1);
        return;
    }

    // Pad learn: the first note after a pad is armed gets assigned to it.
    const int armed = learnPad.exchange (-1);
    if (armed >= 0)
    {
        for (auto& k : slotKeys)                 // a pad takes the note from a trigger key
            if (k.load() == note) k.store (-1);
        noteMap.learn (note, armed);
        lastLearnedNote.store (note);
        learnCount.fetch_add (1);
    }

    if (const int slot = slotForNote (note); slot >= 0)
    {
        noteHolds[static_cast<size_t> (note)] = static_cast<int8_t> (slot);
        sequencer.keyDown (slot, pos, currentRate, fire);
        playRequested = false;   // the key takes over from PLAY: its note-off stops the pattern
        return;
    }

    const int pad = noteMap.padForNote (note);
    if (pad < 0 || (source == dseq::Sequencer::SourceInternal && armed < 0))
        return;   // SOURCE = Internal: pads play from the sequencer only

    queueHit (pos, pad, m.getFloatVelocity(), numSamples);
    if (recEnabled.load (std::memory_order_relaxed) && sequencer.recordHit (pad, pos, static_cast<uint8_t> (m.getVelocity())))
        recordedHits.fetch_add (1, std::memory_order_relaxed);
}

void SynthProcessor::queueHit (int pos, int pad, float velocity, int numSamples)
{
    addEvent (juce::jlimit (0, juce::jmax (0, numSamples - 1), pos), pad, velocity);
}

void SynthProcessor::addEvent (int pos, int pad, float vel)
{
    if (numEvents < static_cast<int> (events.size()))
        events[static_cast<size_t> (numEvents++)] = { pos, pad, vel };
}

void SynthProcessor::handleController (int cc, int value)
{
    if (cc < 0 || cc >= numCcs)
        return;

    // Knob learn: the first CC after a knob is armed gets assigned to it.
    const int armed = learnCcParam.exchange (-1);
    if (armed >= 0 && armed < Params::numParams)
    {
        for (auto& c : ccToParam)                  // a knob listens to one CC
            if (c.load() == armed) c.store (-1);
        ccToParam[static_cast<size_t> (cc)].store (armed);
        lastLearnedCc.store (cc);
        ccLearnCount.fetch_add (1);
    }

    const int idx = ccToParam[static_cast<size_t> (cc)].load();
    if (idx >= 0 && idx < Params::numParams)
        paramList[static_cast<size_t> (idx)]->setValueNotifyingHost (static_cast<float> (value) / 127.0f);
}

int SynthProcessor::ccForParam (int paramIndex) const
{
    for (int cc = 0; cc < numCcs; ++cc)
        if (ccToParam[static_cast<size_t> (cc)].load() == paramIndex)
            return cc;
    return -1;
}

void SynthProcessor::clearCcForParam (int paramIndex)
{
    for (auto& c : ccToParam)
        if (c.load() == paramIndex) c.store (-1);
}

void SynthProcessor::clearAllCcs()
{
    for (auto& c : ccToParam) c.store (-1);
}

//==============================================================================
// One control of a pad in real units: the knob plus its CV (source x depth), added in the knob's 0-1 range
// like a CV input summed with the knob on the module.
float SynthProcessor::resolved (int pad, int slot)
{
    const auto& ix = slotIx[static_cast<size_t> (pad)][static_cast<size_t> (slot)];
    const float value = pv (ix.value);
    float out = value;
    if (ix.cvSource >= 0)
    {
        const int source = juce::roundToInt (pv (ix.cvSource));
        float norm = -1.0f;
        if (source > 0)
        {
            auto* p = paramList[static_cast<size_t> (ix.value)];
            norm = juce::jlimit (0.0f, 1.0f, p->convertTo0to1 (value) + pv (ix.cvDepth) * mod.value (source));
            out = p->convertFrom0to1 (norm);
        }
        modView[static_cast<size_t> (pad)][static_cast<size_t> (slot)].store (norm, std::memory_order_relaxed);
    }
    if (isStepped (Params::specs[static_cast<size_t> (ix.value)].unit))
        out = std::round (out);
    return out;
}

PadEngine::Settings SynthProcessor::resolvePad (int pad)
{
    using namespace Params;
    PadEngine::Settings s;
    s.engine = juce::jlimit (0, Engines::numEngines - 1, juce::roundToInt (pv (slotIx[static_cast<size_t> (pad)][Engine].value)));
    auto r = [this, pad] (int slot) { return resolved (pad, slot); };
    auto i = [this, pad] (int slot) { return juce::roundToInt (resolved (pad, slot)); };
    switch (Engines::get (s.engine).family)
    {
        case Engines::Family::Braids:
            s.braidsPitch = juce::jlimit (0, 16383, juce::roundToInt (r (BPitch) * 128.0f));
            s.braidsTimbre = juce::jlimit (0, 32767, juce::roundToInt (r (BTimbre) * 32767.0f));
            s.braidsColor = juce::jlimit (0, 32767, juce::roundToInt (r (BColor) * 32767.0f));
            s.adAttack = juce::jlimit (0, 15, i (BAttack));
            s.adDecay = juce::jlimit (0, 15, i (BDecay));
            s.adFm = juce::jlimit (0, 15, i (BAdFm));
            s.adTimbre = juce::jlimit (0, 15, i (BAdTimbre));
            s.adColor = juce::jlimit (0, 15, i (BAdColor));
            s.adVca = i (BAdVca) > 0;
            s.bits = juce::jlimit (0, 6, i (BBits));
            s.rate = juce::jlimit (0, 6, i (BRate));
            s.signature = juce::jlimit (0, 4, i (BSign));
            s.drift = juce::jlimit (0, 4, i (BDrift));
            break;
        case Engines::Family::Plaits:
            s.note = r (PNote);
            s.harmonics = r (PHarm);
            s.timbre = r (PTimbre);
            s.morph = r (PMorph);
            s.fmAmount = r (PFm);
            s.timbreAmount = r (PTimbreMod);
            s.morphAmount = r (PMorphMod);
            s.decay = r (PDecay);
            s.lpgColour = r (PColour);
            s.aux = i (POut) > 0;
            break;
        case Engines::Family::Peaks:
            for (int k = 0; k < 4; ++k)
                s.peaks[k] = static_cast<uint16_t> (juce::jlimit (0, 65535, juce::roundToInt (r (K1 + k) * 65535.0f)));
            break;
    }
    return s;
}

void SynthProcessor::triggerPad (int pad, float vel)
{
    if (pad < 0 || pad >= PadMap::numPads)
        return;

    hitCount[static_cast<size_t> (pad)].fetch_add (1, std::memory_order_relaxed);
    padVelocity[static_cast<size_t> (pad)].store (vel, std::memory_order_relaxed);

    // the hi-hat choke group, as in GM kits: closed and pedal hat cut the open hat
    if (pad == PadMap::ClosedHat || pad == PadMap::PedalHat)
        choking[PadMap::OpenHat] = engines[PadMap::OpenHat]->isActive();

    const auto p = static_cast<size_t> (pad);
    padVel[p] = vel;
    choke[p] = 1.0f;
    choking[p] = false;
    engines[p]->setSettings (resolvePad (pad));
    engines[p]->trigger();
}

int SynthProcessor::getPadEngine (int pad) const
{
    return juce::jlimit (0, Engines::numEngines - 1,
                         juce::roundToInt (raw[static_cast<size_t> (slotIx[static_cast<size_t> (pad)][Params::Engine].value)]->load()));
}

void SynthProcessor::setPadEngine (int pad, int engine)
{
    if (pad < 0 || pad >= PadMap::numPads) return;
    if (auto* p = paramList[static_cast<size_t> (slotIx[static_cast<size_t> (pad)][Params::Engine].value)])
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (juce::jlimit (0, Engines::numEngines - 1, engine))));
        p->endChangeGesture();
    }
}

int SynthProcessor::getPadTrigger (int pad) const
{
    if (pad < 0 || pad >= PadMap::numPads) return Mod::TrigOff;
    return juce::jlimit (0, Mod::numTriggers - 1,
                         juce::roundToInt (raw[static_cast<size_t> (slotIx[static_cast<size_t> (pad)][Params::Trig].value)]->load()));
}

void SynthProcessor::setPadTrigger (int pad, int trigger)
{
    if (pad < 0 || pad >= PadMap::numPads) return;
    if (auto* p = paramList[static_cast<size_t> (slotIx[static_cast<size_t> (pad)][Params::Trig].value)])
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (juce::jlimit (0, Mod::numTriggers - 1, trigger))));
        p->endChangeGesture();
    }
}

juce::Colour SynthProcessor::padColour (int pad) const
{
    switch (Engines::get (getPadEngine (pad)).family)
    {
        case Engines::Family::Braids: return juce::Colour (0xffef8a62);   // coral
        case Engines::Family::Plaits: return juce::Colour (0xfff2c25c);   // gold
        case Engines::Family::Peaks:  return juce::Colour (0xff8fb8e8);   // morning sky
    }
    return juce::Colours::white;
}

//==============================================================================
// Voice presets
void SynthProcessor::applyVoice (int pad, const Kits::Voice& v, const juce::String& name)
{
    if (pad < 0 || pad >= PadMap::numPads) return;
    auto set = [this] (int index, float value)
    {
        if (index < 0) return;
        const auto& spec = Params::specs[static_cast<size_t> (index)];
        if (auto* p = paramList[static_cast<size_t> (index)])
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (spec.min, spec.max, value)));
            p->endChangeGesture();
        }
    };
    const auto& pps = Params::padParams();
    for (int slot = 0; slot < Params::numPadSlots; ++slot)
    {
        if (slot == Params::Level || slot == Params::Pan || slot == Params::Trig) continue;   // your mix (and triggering) stays
        const auto& pp = pps[static_cast<size_t> (slot)];
        set (Params::padParamIndex (pad, slot), Kits::valueIn (v, pp.suffix, pp.def));
        if (pp.modulatable)
        {
            set (Params::cvSourceIndex (pad, slot), Kits::valueIn (v, std::string (pp.suffix) + "_cvs", 0.0f));
            set (Params::cvDepthIndex (pad, slot), Kits::valueIn (v, std::string (pp.suffix) + "_cvd", 0.5f));
        }
    }
    voicePresetName[static_cast<size_t> (pad)] = name;
}

Kits::Voice SynthProcessor::captureVoice (int pad) const
{
    Kits::Voice v;
    v.engine = Engines::get (getPadEngine (pad)).name;
    const auto& pps = Params::padParams();
    auto value = [this] (int index) { return raw[static_cast<size_t> (index)]->load(); };
    for (int slot = 1; slot < Params::numPadSlots; ++slot)
    {
        if (slot == Params::Level || slot == Params::Pan || slot == Params::Trig) continue;
        const auto& pp = pps[static_cast<size_t> (slot)];
        v.values.emplace_back (pp.suffix, value (Params::padParamIndex (pad, slot)));
        if (pp.modulatable)
        {
            v.values.emplace_back (std::string (pp.suffix) + "_cvs", value (Params::cvSourceIndex (pad, slot)));
            v.values.emplace_back (std::string (pp.suffix) + "_cvd", value (Params::cvDepthIndex (pad, slot)));
        }
    }
    return v;
}

juce::File SynthProcessor::getVoiceFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile (Product::folderName).getChildFile ("Voices");
}

std::vector<SynthProcessor::VoiceFile> SynthProcessor::listUserVoices()
{
    std::vector<VoiceFile> out;
    auto files = getVoiceFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + voiceFileExtension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0; });
    for (const auto& f : files)
        out.push_back ({ f, f.getFileNameWithoutExtension().toUpperCase() });
    return out;
}

bool SynthProcessor::userVoiceExists (const juce::String& name)
{
    return getVoiceFolder().getChildFile (PatchManager::sanitiseName (name) + voiceFileExtension).existsAsFile();
}

bool SynthProcessor::saveUserVoice (int pad, const juce::String& rawName)
{
    const auto name = PatchManager::sanitiseName (rawName);
    if (name.isEmpty() || pad < 0 || pad >= PadMap::numPads) return false;
    const auto v = captureVoice (pad);
    juce::XmlElement xml ("WoggleDrumVoice");
    xml.setAttribute ("name", name);
    xml.setAttribute ("version", 1);
    xml.setAttribute ("engine", juce::String (v.engine));
    for (const auto& [suffix, value] : v.values)
    {
        auto* p = xml.createNewChildElement ("Param");
        p->setAttribute ("id", juce::String (suffix));
        p->setAttribute ("value", static_cast<double> (value));
    }
    const auto folder = getVoiceFolder();
    if (! folder.createDirectory() || ! xml.writeTo (folder.getChildFile (name + voiceFileExtension)))
        return false;
    voicePresetName[static_cast<size_t> (pad)] = name;
    return true;
}

bool SynthProcessor::loadUserVoice (int pad, const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName ("WoggleDrumVoice"))
        return false;
    Kits::Voice v;
    v.engine = xml->getStringAttribute ("engine").toStdString();
    if (Engines::indexOf (v.engine.c_str()) < 0)
        return false;
    for (auto* p : xml->getChildWithTagNameIterator ("Param"))
        v.values.emplace_back (p->getStringAttribute ("id").toStdString(), static_cast<float> (p->getDoubleAttribute ("value")));
    applyVoice (pad, v, xml->getStringAttribute ("name", file.getFileNameWithoutExtension()).toUpperCase());
    return true;
}

int SynthProcessor::slotForNote (int note) const noexcept
{
    if (note < 0)
        return -1;
    for (int s = 0; s < dseq::kPatternSlots; ++s)
        if (slotKeys[static_cast<size_t> (s)].load (std::memory_order_relaxed) == note)
            return s;
    return -1;
}

void SynthProcessor::assignSlotKey (int slot, int note)
{
    if (slot < 0 || slot >= dseq::kPatternSlots)
        return;
    note = juce::jlimit (-1, 127, note);
    const int old = slotKeys[static_cast<size_t> (slot)].load();
    for (int s = 0; s < dseq::kPatternSlots; ++s)
        if (s != slot && note >= 0 && slotKeys[static_cast<size_t> (s)].load() == note)
            slotKeys[static_cast<size_t> (s)].store (old);   // swap with the slot that had this key
    slotKeys[static_cast<size_t> (slot)].store (note);
    noteMap.clearNote (note);   // keys stay unique: the note no longer plays a pad
}

void SynthProcessor::resetSlotKeys()
{
    for (int s = 0; s < dseq::kPatternSlots; ++s)
        slotKeys[static_cast<size_t> (s)].store (-1);
    for (int s = 0; s < dseq::kPatternSlots; ++s)
        assignSlotKey (s, firstSlotKey + s);
}

void SynthProcessor::markStateChanged()
{
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

void SynthProcessor::auditionPad (int pad)
{
    if (pad >= 0 && pad < PadMap::numPads)
        pendingAudition[static_cast<size_t> (pad)].store (true);
}

//==============================================================================
// Each pad renders into its own stereo buffer (so it can go to its own output, feed the room send and be
// metered); silent pads cost nothing.
void SynthProcessor::renderPads (int start, int end) noexcept
{
    // in control blocks of up to 32 samples: the modulation sources advance, then every sounding pad reads its
    // controls (knob + CV) and renders. Level and pan glide across the block (no zipper noise).
    for (int pos = start; pos < end;)
    {
        const int n = juce::jmin (controlBlock, end - pos);
        mod.advance (modTiming, pos, n);
        // TRIG: pads played by a gate source (Woggle Bug CLOCK / BURST, an LFO cycle), on their own
        for (int p = 0; p < PadMap::numPads; ++p)
            if (const int trig = juce::roundToInt (pv (slotIx[static_cast<size_t> (p)][Params::Trig].value)); trig > 0 && mod.fired (trig))
                triggerPad (p, trigVelocity);
        for (int p = 0; p < PadMap::numPads; ++p)
        {
            const auto ps = static_cast<size_t> (p);
            float* l = padBuf[ps * 2].data() + pos;
            float* r = padBuf[ps * 2 + 1].data() + pos;
            auto& e = *engines[ps];
            if (! e.isActive())
            {
                std::fill (l, l + n, 0.0f);
                std::fill (r, r + n, 0.0f);
                lastGainL[ps] = lastGainR[ps] = 0.0f;
                continue;
            }
            padUsed[ps] = true;
            e.setSettings (resolvePad (p));
            float* m = mono.data() + pos;
            e.render (m, n);

            const float level = resolved (p, Params::Level);
            const float pan = juce::jlimit (-1.0f, 1.0f, resolved (p, Params::Pan));
            const float angle = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;   // equal power
            const float g = level * level * padVel[ps] * 2.0f;
            const float gl = g * std::cos (angle), gr = g * std::sin (angle);
            const float dl = (gl - lastGainL[ps]) / static_cast<float> (n), dr = (gr - lastGainR[ps]) / static_cast<float> (n);
            float cl = lastGainL[ps], cr = lastGainR[ps];
            float ck = choke[ps];
            const bool ch = choking[ps];
            for (int i = 0; i < n; ++i)
            {
                cl += dl; cr += dr;
                if (ch) ck *= 0.9985f;   // ~30 ms choke
                l[i] = m[i] * cl * ck;
                r[i] = m[i] * cr * ck;
            }
            lastGainL[ps] = gl; lastGainR[ps] = gr;
            choke[ps] = ck;
            if (ch && ck < 1.0e-4f)
            {
                e.reset();
                choking[ps] = false;
                choke[ps] = 1.0f;
            }
        }
        pos += n;
    }
}

void SynthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    updateVoiceParams();

    const int numSamples = buffer.getNumSamples();
    ensureCapacity (numSamples);   // host sent more than it promised: grow (rare)
    padUsed.fill (false);

    float* left  = buffer.getWritePointer (0);
    float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    // the pads' own outputs that the DAW has switched on (multi-out)
    std::array<int, PadMap::numPads> ownBus {};
    ownBus.fill (-1);
    for (int pad = 0; pad < PadMap::numPads; ++pad)
        if (auto* bus = getBus (false, pad + 1); bus != nullptr && bus->isEnabled() && bus->getNumberOfChannels() > 0)
        {
            const int ch = getChannelIndexInProcessBlockBuffer (false, pad + 1, 0);
            if (ch >= 2 && ch < buffer.getNumChannels())
                ownBus[static_cast<size_t> (pad)] = pad + 1;
        }
    {
        uint32_t mask = 0;
        for (int pad = 0; pad < PadMap::numPads; ++pad) if (ownBus[static_cast<size_t> (pad)] > 0) mask |= 1u << pad;
        ownOutputMask.store (mask, std::memory_order_relaxed);
    }

    // 1) gather this block's hits: pads clicked in the editor (at the start of the block), sequencer steps,
    //    MIDI note-ons, and delayed hits now due
    numEvents = 0;
    for (size_t p = 0; p < pendingAudition.size(); ++p)
        if (pendingAudition[p].exchange (false))
            addEvent (0, static_cast<int> (p), 0.85f);
    dseq::Sequencer::Transport transport;
    if (auto* host = getPlayHead())
    {
        if (auto position = host->getPosition())
        {
            if (auto bpm = position->getBpm(); bpm && *bpm > 0.0)
            {
                hostBpm = *bpm;
                hostTempoKnown = true;
            }
            transport.playing = position->getIsPlaying();
            if (auto ppq = position->getPpqPosition())
                transport.ppq = *ppq;
            else
                transport.playing = false;
            transport.looping = position->getIsLooping();
            if (auto loop = position->getLoopPoints())
            {
                transport.loopStart = loop->ppqStart;
                transport.loopEnd = loop->ppqEnd;
            }
        }
    }

    // tempo: the DAW's while it plays (to stay on its bars); otherwise the DAW's if SYNC is on and it
    // reports one, else the own TEMPO
    const bool syncTempo = seqSync->load() > 0.5f;
    const double tempo = (transport.playing || (syncTempo && hostTempoKnown)) ? hostBpm : static_cast<double> (seqTempo->load());
    transport.ppqPerSample = tempo / 60.0 / currentRate;
    uiTempo = tempo;
    uiHostTempoKnown = hostTempoKnown;
    modTiming.sampleRate = currentRate;
    modTiming.dawPlaying = transport.playing;
    modTiming.dawPpq = transport.ppq;
    modTiming.dawBpm = hostTempoKnown ? hostBpm : static_cast<double> (seqTempo->load());

    // DAW start or stop takes over from the PLAY button; stopping also ends pattern play
    const bool hostPlaying = transport.playing;
    if (hostPlaying != wasTransportPlaying)
    {
        if (! hostPlaying)
        {
            sequencer.allKeysUp();
            noteHolds.fill (-1);
        }
        playRequested = false;
    }
    wasTransportPlaying = hostPlaying;

    // DAW stopped: run on the own clock while PLAY is on or a trigger key is held, from step 1 each time
    bool freeRun = false;
    if (! hostPlaying)
    {
        const bool play = playRequested.load();
        if (play || sequencer.hasHeldKeys())
        {
            if (! freeRunning)
                freePpq = 0.0;
            freeRun = true;
            transport.playing = true;
            transport.ppq = freePpq;
            transport.looping = false;
            transport.freeRunning = true;
            transport.playSelected = play;
            freePpq += numSamples * transport.ppqPerSample;
        }
    }
    freeRunning = freeRun;
    uiFreeRunning = freeRun;
    modTiming.drumRunning = transport.playing;
    modTiming.drumPpq = transport.ppq;
    modTiming.drumBpm = tempo;

    const auto source = static_cast<dseq::Sequencer::Source> (juce::jlimit (0, 2, juce::roundToInt (seqSource->load())));
    uint32_t muteMask = 0, soloMask = 0;
    for (int t = 0; t < dseq::kSeqTracks; ++t)
    {
        if (seqMutes[static_cast<size_t> (t)]->load (std::memory_order_relaxed) > 0.5f) muteMask |= 1u << t;
        if (seqSolos[static_cast<size_t> (t)]->load (std::memory_order_relaxed) > 0.5f) soloMask |= 1u << t;
    }
    if (soloMask != 0)
        muteMask |= ~soloMask;   // any track soloed: only soloed tracks play (sequencer only, like mute)
    sequencer.beginBlock (transport, numSamples, source, muteMask);

    // live roll pressed while nothing plays: one hit each
    if (const auto shots = rollShots.exchange (0); shots != 0 && ! transport.playing)
        for (int t = 0; t < dseq::kSeqTracks; ++t)
            if ((shots >> t) & 1u)
                queueHit (0, t, 100.0f / 127.0f, numSamples);

    auto fire = [this, numSamples] (int sample, int track, uint8_t velocity)
    {
        queueHit (sample, track, static_cast<float> (velocity) / 127.0f, numSamples);
    };

    int seqPos = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, juce::jmax (0, numSamples - 1), meta.samplePosition);
        if (at > seqPos)   // steps strictly before this event, then the event (so a key at a step's sample catches it)
        {
            sequencer.run (seqPos, at, fire);
            seqPos = at;
        }
        handleMidi (meta.getMessage(), at, numSamples, source, fire);
    }
    sequencer.run (seqPos, numSamples, fire);
    if (sequencer.songFinished.exchange (false) && freeRun)
        playRequested = false;   // a song's END stops the own clock

    for (int i = 0; i < numPending;)
    {
        auto& p = pending[static_cast<size_t> (i)];
        if (p.time < sampleClock + numSamples)
        {
            addEvent (static_cast<int> (juce::jmax<juce::int64> (0, p.time - sampleClock)), p.pad, p.velocity);
            p = pending[static_cast<size_t> (--numPending)];
        }
        else ++i;
    }

    // 2) sort by position (small list - insertion sort)
    for (int i = 1; i < numEvents; ++i)
        for (int j = i; j > 0 && events[static_cast<size_t> (j - 1)].pos > events[static_cast<size_t> (j)].pos; --j)
            std::swap (events[static_cast<size_t> (j - 1)], events[static_cast<size_t> (j)]);

    // 3) render, triggering each hit at its exact sample
    int pos = 0;
    for (int e = 0; e < numEvents; ++e)
    {
        const auto& ev = events[static_cast<size_t> (e)];
        renderPads (pos, ev.pos);
        triggerPad (ev.pad, ev.velocity);
        pos = ev.pos;
    }
    renderPads (pos, numSamples);
    sampleClock += numSamples;
    for (int pad = 0; pad < PadMap::numPads; ++pad)
        padSounding[static_cast<size_t> (pad)].store (engines[static_cast<size_t> (pad)]->isActive(), std::memory_order_relaxed);

    // 4) mix: pads on their own outputs go there (dry); the rest into the main output, then LEVEL and the
    //    output protection (a soft limiter)
    const float master = pv (bx.level);
    const bool protect = pv (bx.protect) > 0.5f;
    for (int pad = 0; pad < PadMap::numPads; ++pad)
    {
        const auto ps = static_cast<size_t> (pad);
        const float* pl = padBuf[ps * 2].data();
        const float* pr = padBuf[ps * 2 + 1].data();
        float peak = 0.0f;
        if (padUsed[ps])
            for (int i = 0; i < numSamples; ++i) peak = juce::jmax (peak, std::abs (pl[i]), std::abs (pr[i]));
        padPeaks[ps].store (juce::jmax (peak, padPeaks[ps].load (std::memory_order_relaxed) * 0.8f), std::memory_order_relaxed);

        if (const int b = ownBus[ps]; b > 0)
        {
            const int ch0 = getChannelIndexInProcessBlockBuffer (false, b, 0);
            const bool stereo = getBus (false, b)->getNumberOfChannels() > 1;
            float* d0 = buffer.getWritePointer (ch0);
            float* d1 = stereo ? buffer.getWritePointer (getChannelIndexInProcessBlockBuffer (false, b, 1)) : nullptr;
            for (int i = 0; i < numSamples; ++i)
            {
                const float l = pl[i] * master;
                const float r = pr[i] * master;
                if (d1 != nullptr) { d0[i] = protect ? Dsp::softLimit (l, 0.89f) : l; d1[i] = protect ? Dsp::softLimit (r, 0.89f) : r; }
                else d0[i] = protect ? Dsp::softLimit (0.5f * (l + r), 0.89f) : 0.5f * (l + r);
            }
            continue;
        }
        if (! padUsed[ps]) continue;
        for (int i = 0; i < numSamples; ++i)
        {
            left[i] += pl[i];
            if (right != nullptr) right[i] += pr[i];
        }
    }
    for (float* d : { left, right })
    {
        if (d == nullptr) continue;
        for (int i = 0; i < numSamples; ++i)
        {
            const float x = d[i] * master;
            d[i] = protect ? Dsp::softLimit (x, 0.89f) : x;
        }
    }

    meters[0].store (buffer.getMagnitude (0, 0, numSamples), std::memory_order_relaxed);
    meters[1].store (buffer.getMagnitude (buffer.getNumChannels() > 1 ? 1 : 0, 0, numSamples), std::memory_order_relaxed);
}

// Patches are NOT exposed to the host as programs. Cubase re-sends program 0 on
// transport stop and loop restart, which reloaded INIT over whatever patch was
// picked in the synth's own browser. With a single program JUCE creates no VST3
// program-change parameter, so the host has nothing to send. Patches are chosen
// in the plugin's browser; DAW presets still work because they save the full state.
int SynthProcessor::getNumPrograms()                        { return 1; }
int SynthProcessor::getCurrentProgram()                     { return 0; }
const juce::String SynthProcessor::getProgramName (int)     { return Product::name; }

void SynthProcessor::setCurrentProgram (int)
{
    // Ignore host program changes (some hosts still call this with 0, e.g. on load).
}

juce::AudioProcessorEditor* SynthProcessor::createEditor()
{
    return new SynthEditor (*this);
}

//==============================================================================
juce::String SynthProcessor::ccMapToString() const
{
    juce::StringArray items;
    for (int cc = 0; cc < numCcs; ++cc)
    {
        const int idx = ccToParam[static_cast<size_t> (cc)].load();
        if (idx >= 0 && idx < Params::numParams)
            items.add (juce::String (cc) + "=" + Params::specs[static_cast<size_t> (idx)].id);
    }
    return items.joinIntoString (",");
}

void SynthProcessor::ccMapFromString (const juce::String& text)
{
    clearAllCcs();
    for (const auto& item : juce::StringArray::fromTokens (text, ",", ""))
    {
        const int cc = item.upToFirstOccurrenceOf ("=", false, false).getIntValue();
        const int idx = paramIndexForId (item.fromFirstOccurrenceOf ("=", false, false));
        if (cc >= 0 && cc < numCcs && idx >= 0 && item.containsChar ('='))
            ccToParam[static_cast<size_t> (cc)].store (idx);   // unknown IDs (renamed params) are dropped
    }
}

void SynthProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty (noteMapProperty, juce::String (noteMap.toString()), nullptr);
    state.setProperty (ccMapProperty, ccMapToString(), nullptr);
    state.setProperty (uiViewProperty, uiView, nullptr);
    state.setProperty (uiScaleProperty, uiScale, nullptr);
    state.setProperty (patchNameProperty, patches.getCurrentName(), nullptr);
    state.setProperty (patchModifiedProperty, patches.isModified(), nullptr);
    state.setProperty (uiBarProperty, uiBar, nullptr);
    state.setProperty (patternSetProperty, patternSetName, nullptr);
    state.setProperty (patternSetModifiedProperty, patternsModified(), nullptr);
    {
        juce::StringArray keys;
        for (int s = 0; s < dseq::kPatternSlots; ++s)
            keys.add (juce::String (getSlotKey (s)));
        state.setProperty (slotKeysProperty, keys.joinIntoString (","), nullptr);
    }
    state.appendChild (patternsToTree(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);

            const auto mapText = state.getProperty (noteMapProperty).toString();
            if (mapText.isEmpty() || ! noteMap.fromString (mapText.toStdString()))
                noteMap.applyLayout (NoteMap::Layout::GeneralMidi);   // older sessions / bad data
            ccMapFromString (state.getProperty (ccMapProperty).toString());
            uiView  = juce::jlimit (0, 3, static_cast<int> (state.getProperty (uiViewProperty, 1)));
            uiBar   = juce::jlimit (0, dseq::kSeqBars - 1, static_cast<int> (state.getProperty (uiBarProperty, 0)));

            // sequencer: patterns + song (older sessions have none: empty patterns), trigger keys
            auto seqTree = state.getChildWithName (sequencerTag);
            patternsFromTree (seqTree);
            state.removeChild (seqTree, nullptr);
            patternSetName = state.getProperty (patternSetProperty).toString();
            markPatternsSaved();
            patternsForcedModified = static_cast<bool> (state.getProperty (patternSetModifiedProperty, false));
            for (int s = 0; s < dseq::kPatternSlots; ++s)
                slotKeys[static_cast<size_t> (s)].store (firstSlotKey + s);
            if (state.hasProperty (slotKeysProperty))
            {
                const auto keys = juce::StringArray::fromTokens (state.getProperty (slotKeysProperty).toString(), ",", "");
                for (int s = 0; s < dseq::kPatternSlots && s < keys.size(); ++s)
                    slotKeys[static_cast<size_t> (s)].store (juce::jlimit (-1, 127, keys[s].getIntValue()));
            }
            uiScale = juce::jlimit (0.5f, 1.25f, static_cast<float> (state.getProperty (uiScaleProperty, 0.8f)));

            const auto patchName = state.getProperty (patchNameProperty).toString();
            const bool patchModified = state.getProperty (patchModifiedProperty, patchName.isEmpty());

            for (auto* p : { noteMapProperty, ccMapProperty, uiViewProperty, uiScaleProperty,
                             patchNameProperty, patchModifiedProperty, uiBarProperty, slotKeysProperty,
                             patternSetProperty, patternSetModifiedProperty })
                state.removeProperty (p, nullptr);
            apvts.replaceState (state);
            patches.restoreSession (patchName, patchModified);   // after replaceState, which marks "modified"
        }
}

//==============================================================================
// Patterns: only slots that differ from empty; steps as hex pairs (velocity, probability), like Dzira.
juce::ValueTree SynthProcessor::patternsToTree() const
{
    juce::ValueTree seq (sequencerTag);
    seq.setProperty ("selected", sequencer.selectedSlot.load(), nullptr);
    {
        // song: entries as hex bytes (00-0f = pattern, fe = LOOP, ff = END), trailing ENDs left out
        const int end = sequencer.songEnd();
        juce::String song;
        for (int i = 0; i < juce::jmin (end + 1, dseq::kSongLength); ++i)
            song << juce::String::toHexString (static_cast<int> (static_cast<uint8_t> (sequencer.song[static_cast<size_t> (i)].load()))).paddedLeft ('0', 2);
        seq.setProperty ("song", song, nullptr);
        seq.setProperty ("songMode", sequencer.songMode.load(), nullptr);
        seq.setProperty ("rollRate", sequencer.rollRate.load(), nullptr);
    }
    for (int slot = 0; slot < dseq::kPatternSlots; ++slot)
    {
        const auto& p = sequencer.patterns[static_cast<size_t> (slot)];
        if (p.isEmpty())
            continue;

        juce::ValueTree pat ("Pattern");
        pat.setProperty ("slot", slot, nullptr);
        pat.setProperty ("swing", static_cast<int> (p.shuffle.load()), nullptr);
        juce::StringArray lengths;
        int swingMask = 0;
        for (int t = 0; t < dseq::kSeqTracks; ++t)
        {
            lengths.add (juce::String (static_cast<int> (p.length[t].load())));
            if (p.swing[t].load()) swingMask |= 1 << t;

            juce::String steps;
            bool anyStep = false;
            for (int st = 0; st < dseq::kSeqSteps; ++st)
            {
                anyStep = anyStep || p.velocity[t][st].load() != 0 || p.probability[t][st].load() != 100;
                steps << juce::String::toHexString (static_cast<int> (p.velocity[t][st].load())).paddedLeft ('0', 2)
                      << juce::String::toHexString (static_cast<int> (p.probability[t][st].load())).paddedLeft ('0', 2);
            }
            if (anyStep)
                pat.setProperty (trackKey (t), steps, nullptr);

            // roll + shift: one hex pair per step, (roll << 4) | (shift + 7); only if any is set
            juce::String timing;
            bool anyTiming = false;
            for (int st = 0; st < dseq::kSeqSteps; ++st)
            {
                const int r = p.roll[t][st].load(), sh = p.shift[t][st].load();
                anyTiming = anyTiming || r != 0 || sh != 0;
                timing << juce::String::toHexString ((r << 4) | (sh + dseq::kMaxShift)).paddedLeft ('0', 2);
            }
            if (anyTiming)
                pat.setProperty (juce::String (trackKey (t)) + "_timing", timing, nullptr);
        }
        pat.setProperty ("lengths", lengths.joinIntoString (","), nullptr);
        if (swingMask != (1 << dseq::kSeqTracks) - 1)
            pat.setProperty ("swingTracks", swingMask, nullptr);   // only written when a track has swing off
        seq.appendChild (pat, nullptr);
    }
    return seq;
}

void SynthProcessor::patternsFromTree (const juce::ValueTree& seq)
{
    for (auto& p : sequencer.patterns)
        p.clear();
    sequencer.clearSong();
    sequencer.songMode = false;
    if (! seq.isValid())
        return;

    sequencer.selectedSlot = juce::jlimit (0, dseq::kPatternSlots - 1, static_cast<int> (seq.getProperty ("selected", 0)));
    if (seq.hasProperty ("song"))
    {
        const auto song = seq.getProperty ("song").toString();
        for (int i = 0; i < dseq::kSongLength; ++i)
        {
            int8_t e = dseq::kSongEnd;
            if ((i + 1) * 2 <= song.length())
            {
                const int b = song.substring (i * 2, i * 2 + 2).getHexValue32();
                e = b < dseq::kPatternSlots ? static_cast<int8_t> (b) : (b == 0xfe ? dseq::kSongLoop : dseq::kSongEnd);
            }
            sequencer.song[static_cast<size_t> (i)] = e;
        }
    }
    sequencer.songMode = static_cast<bool> (seq.getProperty ("songMode", false));
    sequencer.rollRate = juce::jlimit (0, dseq::kLiveRollRates - 1, static_cast<int> (seq.getProperty ("rollRate", 5)));

    for (const auto& pat : seq)
    {
        if (! pat.hasType ("Pattern"))
            continue;
        const int slot = static_cast<int> (pat.getProperty ("slot", -1));
        if (slot >= 0 && slot < dseq::kPatternSlots)
            patternFromTree (pat, sequencer.patterns[static_cast<size_t> (slot)]);
    }
}

void SynthProcessor::patternFromTree (const juce::ValueTree& pat, dseq::Pattern& p)
{
    p.clear();
    p.shuffle = static_cast<uint8_t> (juce::jlimit (0, 127, static_cast<int> (pat.getProperty ("swing", 0))));
    const int swingMask = static_cast<int> (pat.getProperty ("swingTracks", (1 << dseq::kSeqTracks) - 1));
    const auto lengths = juce::StringArray::fromTokens (pat.getProperty ("lengths").toString(), ",", "");
    for (int t = 0; t < dseq::kSeqTracks; ++t)
    {
        p.swing[t] = ((swingMask >> t) & 1) != 0;
        if (t < lengths.size())
            p.length[t] = static_cast<uint8_t> (juce::jlimit (1, dseq::kSeqSteps, lengths[t].getIntValue()));
        const auto steps = pat.getProperty (trackKey (t)).toString();
        for (int st = 0; st < dseq::kSeqSteps && (st + 1) * 4 <= steps.length(); ++st)
        {
            p.velocity[t][st] = static_cast<uint8_t> (juce::jlimit (0, 127, steps.substring (st * 4, st * 4 + 2).getHexValue32()));
            p.probability[t][st] = static_cast<uint8_t> (juce::jlimit (0, 100, steps.substring (st * 4 + 2, st * 4 + 4).getHexValue32()));
        }
        const auto timing = pat.getProperty (juce::String (trackKey (t)) + "_timing").toString();
        for (int st = 0; st < dseq::kSeqSteps && (st + 1) * 2 <= timing.length(); ++st)
        {
            const int b = timing.substring (st * 2, st * 2 + 2).getHexValue32();
            p.roll[t][st] = static_cast<uint8_t> (juce::jlimit (0, dseq::kRollOptions - 1, b >> 4));
            p.shift[t][st] = static_cast<int8_t> (juce::jlimit (-dseq::kMaxShift, dseq::kMaxShift, (b & 15) - dseq::kMaxShift));
        }
    }
}

juce::File SynthProcessor::getPatternFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile (Product::folderName).getChildFile ("Patterns");
}

std::vector<SynthProcessor::PatternFileInfo> SynthProcessor::listPatternFiles()
{
    std::vector<PatternFileInfo> out;
    auto files = getPatternFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + patternFileExtension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0; });
    for (const auto& f : files)
    {
        // a single pattern says so in its root tag; read just enough of the file to find out
        const auto head = f.loadFileAsString().substring (0, 300);
        out.push_back ({ f, f.getFileNameWithoutExtension().toUpperCase(), head.contains ("kind=\"pattern\"") });
    }
    return out;
}

juce::String SynthProcessor::patternContent() const
{
    auto tree = patternsToTree();
    tree.removeProperty ("selected", nullptr);   // picking a slot isn't a change to the patterns
    return tree.toXmlString();
}

bool SynthProcessor::patternsModified() const
{
    return patternsForcedModified || patternContent() != patternSnapshot;
}

void SynthProcessor::markPatternsSaved()
{
    patternSnapshot = patternContent();
    patternsForcedModified = false;
}

bool SynthProcessor::savePatternSet (const juce::File& file)
{
    file.getParentDirectory().createDirectory();
    auto xml = patternsToTree().createXml();
    if (xml == nullptr || ! xml->writeTo (file))
        return false;
    patternSetName = file.getFileNameWithoutExtension().toUpperCase();
    markPatternsSaved();
    return true;
}

bool SynthProcessor::saveSinglePattern (int slot, const juce::File& file)
{
    if (slot < 0 || slot >= dseq::kPatternSlots)
        return false;
    // the set format with one pattern in it, marked as a single pattern
    auto full = patternsToTree();
    juce::ValueTree one (sequencerTag);
    one.setProperty ("kind", "pattern", nullptr);
    for (const auto& pat : full)
        if (static_cast<int> (pat.getProperty ("slot", -1)) == slot)
            one.appendChild (pat.createCopy(), nullptr);
    file.getParentDirectory().createDirectory();
    auto xml = one.createXml();
    return xml != nullptr && xml->writeTo (file);
}

SynthProcessor::PatternLoad SynthProcessor::loadPatternFile (const juce::File& file, int slotForSingle)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (sequencerTag))
        return PatternLoad::Failed;
    const auto tree = juce::ValueTree::fromXml (*xml);

    if (tree.getProperty ("kind").toString() == "pattern")
    {
        // one pattern: into the chosen slot, the rest stays
        if (slotForSingle < 0 || slotForSingle >= dseq::kPatternSlots)
            return PatternLoad::Failed;
        static dseq::Pattern loaded;   // decoded off to the side (large; message thread only), then copied in
        loaded.clear();
        if (tree.getNumChildren() > 0)
            patternFromTree (tree.getChild (0), loaded);
        sequencer.patterns[static_cast<size_t> (slotForSingle)].copyFrom (loaded);
        return PatternLoad::Single;
    }

    const int keepSelected = sequencer.selectedSlot.load();
    patternsFromTree (tree);
    sequencer.selectedSlot = keepSelected;
    patternSetName = file.getFileNameWithoutExtension().toUpperCase();
    markPatternsSaved();
    return PatternLoad::Set;
}

void SynthProcessor::newPatternSet()
{
    const int keepSelected = sequencer.selectedSlot.load();
    patternsFromTree ({});
    sequencer.selectedSlot = keepSelected;
    patternSetName.clear();
    markPatternsSaved();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SynthProcessor();
}
