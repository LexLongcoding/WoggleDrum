**Woggle Drum - Braids // Plaits // Peaks + Woggle Bug**: a 16-pad drum synthesizer built on the original,
unmodified Mutable Instruments Braids, Plaits and Peaks code, with a Woggle Bug and two LFOs to modulate every
engine control. VST3 + Standalone, Windows + Linux. Free and open source (AGPL-3.0-or-later).

## 1.2.2 - fix: patterns stop with the trigger key
- **Fixed: a pattern now stops when its trigger key's note ends.** Before, releasing a slot's trigger key
  (or the DAW's note ending) handed playback back to the selected pattern whenever SOURCE was INT or BOTH,
  so the sequence carried on with the DAW; with PLAY on it carried on too. Now a trigger key takes over: from
  the first key until the DAW stops, patterns play only while a key is held, and the note-off stops the pattern
  right there, including swung, rolled or shifted hits still to come. A key also switches PLAY off. With no
  trigger keys used, SOURCE INT / BOTH play the selected pattern with the DAW as before.

## 1.2.1 - fix: Braids CYMB drone
- **Braids CYMB no longer drones.** Picking CYMB for a pad plays it once as a preview, and on a pad with AD>VCA off
  (any pad switched over from another engine) that hit rang on for ever. CYMB now always plays through its AD
  envelope: AD DEC sets its length, and the AD>VCA switch isn't shown for it. Every factory CYMB sound already
  worked this way, so none of them change.

## 1.2.0 - pad triggers
- **TRIG on every pad**: a pad can play on its own from a gate source - **WB CLOCK** (every clock tick),
  **WB BURST** (every gate of a burst: ratchets and rolls) or **LFO 1 / LFO 2** (once per cycle; with SQUARE that
  is its rising edge). It plays whether or not the sequencer, the DAW or MIDI is running, and on top of them.
  Set it with the **TRIG** box next to VOICE PRESETS in PAD VIEW, or from **TRIGGER** in a pad's right-click menu
  (PAD VIEW and RACK VIEW). Triggered pads show their source on the pad (CLK, BRST, LFO1, LFO2) and are listed
  under the routings in WOGGLE BUG VIEW. TRIG is saved with patches (older patches load with it OFF) and is left
  alone by voice presets, like LEVEL and PAN. It is automatable and MIDI-learnable.
- **Browser edition**: the same TRIG, and the CLOCK RATE knob in WOGGLE BUG view can be dragged again (the
  rings drawn behind it were catching the mouse).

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
