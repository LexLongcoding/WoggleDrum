**Woggle Drum - Braids // Plaits // Peaks + Woggle Bug**: a 16-pad drum synthesizer built on the original,
unmodified Mutable Instruments Braids, Plaits and Peaks code, with a Woggle Bug and two LFOs to modulate every
engine control. VST3 + Standalone, Windows + Linux. Free and open source (AGPL-3.0-or-later).

## 1.1.0 - voice presets
- **Voice presets**: save and load a single pad's sound (engine, every control and its CV routings) without touching
  the rest of the kit. Loading keeps the pad's LEVEL and PAN. Open the menu with **VOICE PRESETS** in PAD VIEW, by
  clicking a strip's name in RACK VIEW, or from **Voice presets...** in a pad's right-click menu.
- **254 factory voices**: every pad of every factory kit, sorted into KICKS, SNARES, CLAPS, SIDE STICKS, TOMS, HATS
  and CYMBALS.
- **Your voices** are `.wdvoice` files in the Voices folder (save, delete, open folder). PAD VIEW shows the voice
  last loaded on the pad.
- **Browser edition** at https://lexlongcoding.github.io/woggledrum/ (same engines, compiled to WebAssembly), with
  voice presets kept in the browser and `.wdvoice` / `.wdpatch` export and import shared with the plugin.

## 1.0.0 - first release
- **16 assignable pads** laid out like Groove Agent / the General MIDI drum map (pad 1 = note 36 / C1). Each pad
  plays any of **17 engines**: Braids BELL, DRUM, KICK, CYMB, SNAR; Plaits Granular, Noise, Particle, String,
  Modal, Bass Drum, Snare, Hi-Hat (OUT or AUX); Peaks BD, SD, FM Drum, Hi-Hat. Choose from the pad's right-click
  menu, the engine box in PAD VIEW or the engine bar on each RACK VIEW strip.
- **Every module control**: Braids PITCH, TIMBRE, COLOR and its settings (AD envelope + routings, AD>VCA, BITS,
  RATE, SIGN, DRFT); Plaits FREQ, HARMONICS, TIMBRE, MORPH, the three attenuverters, LPG decay and colour,
  OUT/AUX; Peaks' four knobs. Engines run at their own rates (96 / 48 kHz) and are resampled to the host's.
- **Woggle Bug** (control outputs only): STEPPED, SMOOTH, WOGGLE, BURST and CLOCK, with RATE, SMOOTH, WOGGLE and
  BURST. Plus **two LFOs** (sine, triangle, ramps, square, S+H, smooth random). Each runs free or syncs to the
  DAW or to the drum machine's clock.
- **A CV input on every control**: a source and a depth per parameter (the CV chip in PAD VIEW, or right-click any
  knob). WOGGLE BUG VIEW lists every routing in the kit.
- **Sequencer** from Dark Skies / Decu6000 with **per-track length (polymeter)**, song mode, rolls, swing, REC.
- **INIT + 15 factory kits**, every pad level-matched. Patch saving, MIDI learn for pads and knobs, pad layouts,
  multi-out (one stereo output per pad).
- Sunrise look: twilight sky to ember glow; each module has its colour (Braids coral, Plaits gold, Peaks sky).
