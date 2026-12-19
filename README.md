# Woggle Drum
Braids // Plaits // Peaks + Woggle Bug

**Try it in your browser:** https://lexlongcoding.github.io/woggledrum/

A 16-pad drum synthesizer (JUCE, VST3 + Standalone) whose sounds are the **original Mutable Instruments
code**: Braids' percussion shapes, Plaits' noise and percussion bank, and Peaks' drum generators, all compiled
unmodified. A **Woggle Bug** random voltage generator and two LFOs can modulate any engine control.
Free and open source; see [License](#license).

**[Download the latest release](https://github.com/LexLongcoding/WoggleDrum/releases/latest)** (Windows + Linux, VST3 + Standalone) -
**[User manual (PDF)](docs/WoggleDrum-User-Manual.pdf)**

![Pad view](docs/images/view_pad.png)

## What's inside
- **16 pads, Groove Agent / General MIDI layout.** Pad 1 is note 36 (C1) at the bottom-left, up to pad 16 = 51
  (D#2). Each pad is named after its GM drum and sounds like it by default. The General MIDI pad layout also
  maps the other GM notes (35, 52-82) to the closest pad.
- **Any engine on any pad.** Right-click a pad, use the engine box in PAD VIEW or click the engine bar on a RACK
  VIEW strip:

  | Module | Engines |
  |---|---|
  | Braids | BELL, DRUM, KICK (808), CYMB, SNAR (808) |
  | Plaits | Granular, Noise, Particle, String, Modal, Bass Drum, Snare, Hi-Hat (OUT or AUX output) |
  | Peaks  | BD, SD (its drum mode), plus FM Drum and Hi-Hat (the other two drum generators in its code) |

- **All of each module's controls**, shown on the right in PAD VIEW:
  - **Braids:** PITCH, TIMBRE, COLOR, plus its settings menu: AD ATK/DEC, AD>FM, AD>TIMBRE, AD>COLOR,
    AD>VCA, BITS, RATE, SIGN, DRIFT.
  - **Plaits:** FREQ, HARMONICS, TIMBRE, MORPH, the FM / TIMBRE / MORPH attenuverters, LPG DECAY and COLOUR,
    OUT/AUX.
  - **Peaks:** the four knobs of a drum channel.

  Labels follow the model (e.g. Braids KICK's TIMBRE reads DECAY), with the panel name underneath.
- **Woggle Bug** (WOGGLE BUG view): the clock samples random voltages and sends out STEPPED, SMOOTH, WOGGLE
  (resonant, overshooting), BURST and CLOCK. Its controls are RATE, SMOOTH, WOGGLE and BURST, and it can sync
  to FREE / DAW / DRUM CLOCK at a division. The original module's audio-rate outputs are left out. There are
  also **two LFOs**: sine, triangle, ramp up/down, square, S+H and smooth random, each free or synced.
- **TRIG on every pad**: a pad can also play on its own from WB CLOCK, WB BURST or an LFO cycle (with SQUARE:
  its rising edge), with or without the sequencer, the DAW or MIDI. Set it with the TRIG box in PAD VIEW or from
  TRIGGER in a pad's right-click menu.
- **CV on every control**: each engine parameter, level and pan has its own CV source (any of the seven outputs)
  and depth. In PAD VIEW, click the CV chip under a knob; anywhere else, right-click a knob. A coloured dot on
  the knob ring shows where the CV has moved the value.
- **Sequencer** (SEQ VIEW): 16 patterns x 16 tracks x 32 steps (2 bars), **a separate length (1-32) for each track
  (polymeter)**, velocity, probability, rolls, nudge, swing, song mode, REC. It follows the DAW or runs on its
  own clock.
- **Patches**: INIT + 15 factory kits; save your own (`.wdpatch`). **Voice presets**: save and load one pad's
  sound (`.wdvoice`) without touching the rest of the kit or its level and pan; 254 factory voices from the kits. **MIDI learn** for pads and knobs. Pad
  layouts. **Multi-out**: one stereo output per pad.

| Pad | Note | Name | Default engine |
|---|---|---|---|
| 1 | 36 C1 | Kick | Plaits Bass Drum |
| 2 | 37 C#1 | Side Stick | Braids DRUM |
| 3 | 38 D1 | Snare | Plaits Snare |
| 4 | 39 D#1 | Hand Clap | Plaits Particle |
| 5 | 40 E1 | Snare 2 | Peaks SD |
| 6 | 41 F1 | Low Floor Tom | Peaks BD |
| 7 | 42 F#1 | Closed Hat | Plaits Hi-Hat |
| 8 | 43 G1 | High Floor Tom | Plaits Bass Drum |
| 9 | 44 G#1 | Pedal Hat | Braids CYMB |
| 10 | 45 A1 | Low Tom | Braids KICK |
| 11 | 46 A#1 | Open Hat | Plaits Hi-Hat |
| 12 | 47 B1 | Low-Mid Tom | Braids KICK |
| 13 | 48 C2 | Hi-Mid Tom | Plaits Bass Drum (AUX) |
| 14 | 49 C#2 | Crash | Braids CYMB |
| 15 | 50 D2 | High Tom | Plaits Modal |
| 16 | 51 D#2 | Ride | Plaits Hi-Hat (AUX) |

Closed Hat and Pedal Hat choke the Open Hat.

**Factory kits:** INIT, FIRST LIGHT, 808 DAWN, PEAKS PRESSURE, PLAITS LAB, WOGGLE MACHINE, BIT RISE, MODAL GARDEN,
GOLDEN HOUR, DUST AND GRAIN, METAL CHIMES, HORIZON FM, SOLAR FLARE, MORNING FOG, CHAOS CHOIR, ZENITH.

## The editor
Four views, switched with the tabs in the header: **RACK VIEW**, **PAD VIEW**, **SEQ VIEW** and **WOGGLE BUG**.
The header also holds the patch LCD and arrows, PAD LAYOUT, MIDI LEARN and the OUT level knob with meters.

| | |
|---|---|
| ![Rack view](docs/images/view_rack.png) | ![Woggle Bug view](docs/images/view_woggle.png) |
| ![Sequencer](docs/images/view_seq.png) | ![Pad view](docs/images/view_pad.png) |

## How the Mutable Instruments code is used
`ThirdParty/eurorack` holds the module sources exactly as published (MIT). `Source/Engines/*Module.cpp` drive
them the way the firmware does:
- **Braids:** `braids.cc`'s RenderBlock, at 96 kHz in 24-sample blocks.
- **Plaits:** one `plaits::Voice` with 16 KB of engine RAM, at 48 kHz in 12-sample blocks. The pad is a gate
  into TRIG, so the internal envelope and the low-pass gate behave as on the module.
- **Peaks:** `Configure` and `Process` with gate flags, at 48 kHz.

Each module renders at its own rate, and a windowed-sinc resampler converts to the host's rate. A 5 Hz DC
blocker follows each module, like an AC-coupled output.

## Getting builds
### Easiest: let GitHub build it
`.github/workflows/build.yml` builds Windows and Linux on every push (Actions tab -> the run -> Artifacts). To
publish a release: Actions -> *Build WoggleDrum* -> *Run workflow*, enter a version such as `v1.0.1`.

### Build it yourself
Requires CMake 3.22+, a C++17 compiler and internet access (JUCE is fetched on first configure).

**Windows** - Visual Studio 2022 or newer ("Desktop development with C++" plus the "C++ Clang tools for
Windows" component) and CMake. The build uses Visual Studio's Clang toolset, because MSVC's own compiler
rejects part of the (unmodified) Plaits code:

    cmake -B build -A x64 -T ClangCL
    cmake --build build --config Release

**Linux** (Debian/Ubuntu):

    sudo apt install build-essential cmake git libasound2-dev libjack-jackd2-dev \
        libfreetype6-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev \
        libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel

Output: `build/WoggleDrum_artefacts/Release/VST3/Woggle Drum.vst3` and `.../Standalone/`.

### Tests
- `Tests/engine_test.cpp`: every engine at 44.1 / 48 / 96 kHz, plus Woggle Bug / LFO clock lock (no JUCE; see
  the file for the one-line build).
- `Tests/sequencer_test.cpp`: sequencer timing.
- With `-DSYNTH_BUILD_BENCH=ON`: `SynthPaintBench` (screenshots, demo render, kit levels, real mouse clicks on
  every pad) and `SynthHostTest` (loads the VST3 like a DAW).

## License
Woggle Drum is free software under the **GNU Affero General Public License v3.0 or later** (`LICENSE`). It
uses JUCE under the AGPLv3 and the Mutable Instruments code under the MIT licence; see `THIRD-PARTY-NOTICES.md`.
Woggle Drum is not affiliated with Mutable Instruments, Make Noise or Wiard.
