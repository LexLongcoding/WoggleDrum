// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engines/PadEngine.h"
#include "Engines/EngineCatalog.h"
#include "Modulation.h"
#include "VoicePresets.h"
#include "DspUtils.h"
#include "Product.h"
#include <vector>
#include "PadMap.h"
#include "NoteMap.h"
#include "Parameters.h"
#include "PatchManager.h"
#include "Sequencer.h"
#include <array>
#include <atomic>

class SynthProcessor : public juce::AudioProcessor
{
public:
    SynthProcessor();
    ~SynthProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    static BusesProperties makeBuses();
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return Product::name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    // Not exposed to the host - see PluginProcessor.cpp.
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    PatchManager patches { apvts };

    //==============================================================================
    // Pad (note) MIDI learn - used by the editor on the message thread. Lock-free.
    NoteMap noteMap;

    void armLearn (int pad)          { learnCcParam.store (-1); learnPad.store (pad); }   // -1 cancels
    int  getArmedPad() const         { return learnPad.load(); }
    int  getLearnCount() const       { return learnCount.load(); }
    int  getLastLearnedNote() const  { return lastLearnedNote.load(); }
    int  getHitCount (int pad) const { return hitCount[static_cast<size_t> (pad)].load (std::memory_order_relaxed); }
    void auditionPad (int pad);

    //==============================================================================
    // Knob (CC) MIDI learn. Params are addressed by their index in Params::specs.
    static int paramIndexForId (const juce::String& id);

    void armCcLearn (int paramIndex)    { learnPad.store (-1); learnCcParam.store (paramIndex); }   // -1 cancels
    int  getArmedCcParam() const        { return learnCcParam.load(); }
    int  getCcLearnCount() const        { return ccLearnCount.load(); }
    int  getLastLearnedCc() const       { return lastLearnedCc.load(); }
    int  ccForParam (int paramIndex) const;          // -1 if none
    void clearCcForParam (int paramIndex);
    void clearAllCcs();

    void cancelAllLearning()            { learnPad.store (-1); learnCcParam.store (-1); learnSlot.store (-1); }

    //==============================================================================
    // Step sequencer (SEQ VIEW). Ported from Dzira: 16 pattern slots x 16 tracks (one per pad) x 64 steps,
    // locked to the DAW's transport, with the synth's own clock (PLAY) while the DAW is stopped.
    dseq::Sequencer sequencer;

    // Sequencer parameters: automatable, saved with the project, NOT part of patches (patches are sounds).
    static constexpr const char* seqSourceId = "seq_source";   // 0 Internal, 1 MIDI, 2 Both
    static constexpr const char* seqTempoId  = "seq_tempo";    // own clock tempo, 40-300 BPM
    static constexpr const char* seqSyncId   = "seq_sync";     // own clock follows the DAW's tempo if it reports one
    static juce::String seqMuteId (int track);                 // "seq_mute_kick" ...
    static juce::String seqSoloId (int track);
    static const char* trackKey (int track);                   // "kick", "snare", ... (PadMap order)

    // Pattern trigger keys: each slot has its own MIDI note (unique; taking another slot's key swaps them).
    // Holding the key plays that slot in sync with the host. Defaults 84-99 (C5-D#6, middle C = C3), clear of every pad layout.
    static constexpr int firstSlotKey = 84;
    int  getSlotKey (int slot) const    { return slotKeys[static_cast<size_t> (slot)].load(); }
    int  slotForNote (int note) const noexcept;
    void assignSlotKey (int slot, int note);   // also takes the note away from any pad
    void resetSlotKeys();
    void armSlotLearn (int slot)        { learnPad.store (-1); learnCcParam.store (-1); learnSlot.store (slot); }   // -1 cancels
    int  getArmedSlot() const           { return learnSlot.load(); }
    void assignPadNote (int pad, int note)   // a pad takes this note (from any trigger key, too)
    {
        for (auto& k : slotKeys)
            if (k.load() == note) k.store (-1);
        noteMap.learn (note, pad);
    }

    std::atomic<bool> playRequested { false };    // PLAY: run on the own clock while the DAW is stopped
    std::atomic<bool> uiFreeRunning { false };    // true while that clock runs
    std::atomic<double> uiTempo { 120.0 };        // tempo in use
    std::atomic<bool> uiHostTempoKnown { false };
    std::atomic<bool> recEnabled { false };       // REC: played pads are written into the playing pattern
    std::atomic<int> recordedHits { 0 };          // bumped on each recorded hit
    std::atomic<uint32_t> rollShots { 0 };        // live roll pressed while nothing plays: one hit per bit

    void markStateChanged();                      // tells the host the project changed (patterns aren't parameters)

    juce::ValueTree patternsToTree() const;
    void patternsFromTree (const juce::ValueTree&);

    // Pattern files (.wdpat, message thread). A pattern SET holds all 16 slots + the song; a single
    // PATTERN file holds one slot and loads into whichever slot you pick. Named saves go to
    // getPatternFolder(), like patches; the editor shows the set's name and a * when it has changed.
    static juce::File getPatternFolder();
    static constexpr const char* patternFileExtension = ".wdpat";
    struct PatternFileInfo { juce::File file; juce::String name; bool single = false; };
    static std::vector<PatternFileInfo> listPatternFiles();
    static juce::File patternFileFor (const juce::String& name) { return getPatternFolder().getChildFile (name).withFileExtension (patternFileExtension); }
    bool savePatternSet (const juce::File&);                 // all slots + song; becomes the current set
    bool saveSinglePattern (int slot, const juce::File&);    // one slot
    enum class PatternLoad { Failed, Set, Single };
    PatternLoad loadPatternFile (const juce::File&, int slotForSingle);   // a set replaces everything
    void newPatternSet();                                    // clear every slot and the song
    juce::String getPatternSetName() const   { return patternSetName; }
    bool patternsModified() const;
    void markPatternsSaved();                                // current contents = what's on disk

    //==============================================================================
    // Meters for the editor (peak, linear unless noted).
    float getMeter (int channel) const  { return meters[static_cast<size_t> (channel & 1)].load (std::memory_order_relaxed); }
    float getPadPeak (int pad) const    { return padPeaks[static_cast<size_t> (pad)].load (std::memory_order_relaxed); }
    float getPadVelocity (int pad) const { return padVelocity[static_cast<size_t> (pad)].load (std::memory_order_relaxed); }
    uint32_t getOwnOutputMask() const   { return ownOutputMask.load (std::memory_order_relaxed); }   // pads on their own outputs

    //==============================================================================
    // Engines and modulation (editor side)
    int  getPadEngine (int pad) const;                              // the pad's assigned engine (Engines::all index)
    void setPadEngine (int pad, int engine);                        // message thread: assign (host-notified)
    juce::Colour padColour (int pad) const;                         // by module: Braids / Plaits / Peaks
    int  getPadTrigger (int pad) const;                             // the pad's TRIG source (Mod::Trigger)
    void setPadTrigger (int pad, int trigger);                      // message thread (host-notified)
    float getModulatedValue (int pad, int slot) const               // 0-1 (normalised), as last played, -1 if none
    {
        return modView[static_cast<size_t> (pad)][static_cast<size_t> (slot)].load (std::memory_order_relaxed);
    }
    const Mod::Engine& getModulation() const { return mod; }
    bool isPadSounding (int pad) const { return padSounding[static_cast<size_t> (pad)].load (std::memory_order_relaxed); }

    //==============================================================================
    // Voice presets (message thread): a pad's engine, controls and CV routings, without LEVEL and PAN.
    // Factory voices come from VoicePresets::factory(); your own are .wdvoice files in getVoiceFolder().
    void applyVoice (int pad, const Kits::Voice&, const juce::String& name);
    Kits::Voice captureVoice (int pad) const;
    static juce::File getVoiceFolder();
    static constexpr const char* voiceFileExtension = ".wdvoice";
    struct VoiceFile { juce::File file; juce::String name; };
    static std::vector<VoiceFile> listUserVoices();
    bool saveUserVoice (int pad, const juce::String& name);          // overwrites a voice of the same name
    bool loadUserVoice (int pad, const juce::File&);
    static bool userVoiceExists (const juce::String& name);
    std::array<juce::String, PadMap::numPads> voicePresetName;        // last voice loaded per pad (display only)

    // Editor state saved with the session (message thread only).
    int   uiView  = 1;       // 0 = rack view, 1 = pad view, 2 = seq view, 3 = woggle view
    int   uiBar   = 0;       // bar shown in the seq view (0-1)
    float uiScale = 0.8f;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateVoiceParams();
    PadEngine::Settings resolvePad (int pad);                         // knob + CV for each control (audio thread)
    float resolved (int pad, int slot);                               // one control, real units
    template <typename Fire>
    void handleMidi (const juce::MidiMessage& m, int pos, int numSamples, dseq::Sequencer::Source source, Fire& fire);
    void queueHit (int pos, int pad, float velocity, int numSamples);
    void addEvent (int pos, int pad, float velocity);
    void resetAllVoices();
    void handleController (int cc, int value);
    void triggerPad (int pad, float velocity);
    float pv (int index) const { return raw[static_cast<size_t> (index)]->load(); }
    static int indexFor (const char* prefix, const char* suffix);
    void buildIndexTable();

    juce::String ccMapToString() const;
    void ccMapFromString (const juce::String&);

    static constexpr const char* noteMapProperty = "padNoteMap";
    static constexpr const char* ccMapProperty   = "ccMap";
    static constexpr const char* uiViewProperty  = "uiView";
    static constexpr const char* uiScaleProperty = "uiScale";
    static constexpr const char* uiBarProperty   = "uiBar";
    static constexpr const char* slotKeysProperty = "slotKeys";
    static constexpr const char* sequencerTag    = "Sequencer";
    static constexpr const char* patternSetProperty = "patternSetName";
    static constexpr const char* patternSetModifiedProperty = "patternSetModified";
    juce::String patternContent() const;
    static void patternFromTree (const juce::ValueTree& patternNode, dseq::Pattern&);     // the patterns + song, without view state (for "modified")
    juce::String patternSetName, patternSnapshot;
    bool patternsForcedModified = false;
    static constexpr const char* patchNameProperty = "patchName";
    static constexpr const char* patchModifiedProperty = "patchModified";
    static constexpr int numCcs = 120;    // CC 120-127 are channel-mode messages, never mapped

    std::vector<juce::RangedAudioParameter*> paramList;
    std::vector<std::atomic<float>*> raw;

    // per pad and control: the parameter, its CV source and depth (indices in Params::specs, -1 none)
    struct SlotIx { int value = -1, cvSource = -1, cvDepth = -1; };
    std::array<std::array<SlotIx, Params::numPadSlots>, PadMap::numPads> slotIx {};
    struct ModIx { int wbRate, wbSync, wbDiv, wbSmooth, wbWoggle, wbBurst;
                   std::array<int, 5> lfo1, lfo2; } mx {};
    struct BusIx { int level, protect; } bx {};

    std::atomic<int> learnPad { -1 }, learnCount { 0 }, lastLearnedNote { -1 };
    std::atomic<int> learnCcParam { -1 }, ccLearnCount { 0 }, lastLearnedCc { -1 };
    std::atomic<int> learnSlot { -1 };
    std::array<std::atomic<int>, dseq::kPatternSlots> slotKeys;
    std::array<int8_t, 128> noteHolds {};   // audio thread: slot each held note started (-1 none)
    std::atomic<float>* seqSource = nullptr;
    std::atomic<float>* seqTempo = nullptr;
    std::atomic<float>* seqSync = nullptr;
    std::array<std::atomic<float>*, dseq::kSeqTracks> seqMutes {}, seqSolos {};
    double currentRate = 44100.0, hostBpm = 120.0, freePpq = 0.0;
    bool hostTempoKnown = false, wasTransportPlaying = false, freeRunning = false;
    std::array<std::atomic<int>, numCcs> ccToParam;
    std::array<std::atomic<int>, PadMap::numPads> hitCount {};
    std::array<std::atomic<bool>, PadMap::numPads> pendingAudition {};
    std::array<std::atomic<float>, 2> meters {};

    // Voices: one engine per pad (Braids, Plaits and Peaks inside; the pad plays its assigned one)
    std::array<std::unique_ptr<PadEngine>, PadMap::numPads> engines;
    std::array<float, PadMap::numPads> padVel {}, choke {}, lastGainL {}, lastGainR {};
    std::array<bool, PadMap::numPads> choking {};
    std::array<std::array<std::atomic<float>, Params::numPadSlots>, PadMap::numPads> modView {};
    std::array<std::atomic<bool>, PadMap::numPads> padSounding {};
    std::vector<float> mono;
    Mod::Engine mod;
    Mod::Timing modTiming;
    static constexpr int controlBlock = 32;   // modulation / control rate: every 32 samples at most
    static constexpr float trigVelocity = 0.85f;   // hits from a pad's TRIG source (as an editor click)

    // per-pad render buffers (stereo) and the room send
    std::array<std::vector<float>, PadMap::numPads * 2> padBuf;
    std::array<bool, PadMap::numPads> padUsed {};
    void renderPads (int start, int end) noexcept;
    std::array<std::atomic<float>, PadMap::numPads> padPeaks {}, padVelocity {};
    std::atomic<uint32_t> ownOutputMask { 0 };

    // hits for the current block, and hits the engine delayed past its end
    struct Event   { int pos; int pad; float velocity; };
    struct Pending { juce::int64 time; int pad; float velocity; };
    std::array<Event, 256> events {};
    std::array<Pending, 64> pending {};
    int numEvents = 0, numPending = 0;
    juce::int64 sampleClock = 0;
    int blockCapacity = 0;
    void ensureCapacity (int n);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthProcessor)
};
