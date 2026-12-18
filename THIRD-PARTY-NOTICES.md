# Third-party notices

Woggle Drum is licensed under the GNU Affero General Public License v3.0 or later (see `LICENSE`).
It is built on, and its binaries include, the following:

| Component | Used for | License |
|---|---|---|
| [Mutable Instruments Eurorack](https://github.com/pichenettes/eurorack) (Emilie Gillet) - `braids/`, `plaits/`, `peaks/` | The sound engines: Braids' five percussion shapes, Plaits' noise / percussion bank, Peaks' drum generators. Vendored **unmodified** in `ThirdParty/eurorack` (commit f4cfa76). | MIT (each file's header) |
| [stmlib](https://github.com/pichenettes/stmlib) (Emilie Gillet) - `dsp/`, `utils/` | DSP and utility code used by the modules. Vendored unmodified in `ThirdParty/eurorack/stmlib` (commit d18def8). | MIT (`ThirdParty/eurorack/stmlib/LICENSE`) |
| [JUCE](https://juce.com) 8 (fetched at build time) | Audio plug-in / app framework | AGPLv3 (Woggle Drum uses JUCE under the AGPLv3) |
| [VST 3 SDK](https://github.com/steinbergmedia/vst3sdk) (bundled with JUCE) | VST3 plug-in format | GPLv3 option of the SDK as bundled with JUCE 8.0.4; MIT from SDK 3.8 |
| [Orbitron](https://github.com/theleagueof/orbitron) - instanced as "Decu Display" Bold/Black | Display font | SIL Open Font License 1.1 (`Resources/Fonts/OFL-Orbitron.txt`) |
| [Share Tech Mono](https://fonts.google.com/specimen/Share+Tech+Mono) | Mono font | SIL Open Font License 1.1 (`Resources/Fonts/OFL-ShareTechMono.txt`) |

The Mutable Instruments code is compiled exactly as published, in the firmware's own desktop/test mode (`TEST`
defined). Two compiler shims are force-included rather than edited into the files (`Source/Engines/mi_compat.h`):
`<cstdio>` for Plaits' test-mode flash mock, and an empty `__attribute__` for MSVC.

The Woggle Bug modulation section is an original software interpretation of the behaviour of the Wiard /
Make Noise Wogglebug's control-voltage outputs; it contains no code or artwork from either.

Mutable Instruments, Braids, Plaits and Peaks are names of Mutable Instruments' modules; Wogglebug is a
module by Make Noise / Wiard. Woggle Drum is not affiliated with or endorsed by them. VST is a trademark of
Steinberg Media Technologies GmbH.
