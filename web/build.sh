#!/usr/bin/env bash
# Builds web/out/index.html: Woggle Drum in the browser, one self-contained page (no server code, no CDN
# except the Google fonts). Needs clang 18 with the wasm32 target, wasm-ld, and the WASI sysroot + libc++
# (Debian/Ubuntu: apt install clang lld wasi-libc libc++-18-dev-wasm32 libclang-rt-18-dev-wasm32).
#   web/build.sh            then open web/out/index.html (or copy it to lexlongcoding.github.io/woggledrum/)
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=web/out; OBJ=$OUT/obj; mkdir -p "$OBJ"
CXX=${CXX:-clang++}
FL=(--target=wasm32-wasi --sysroot=/usr -isystem /usr/include/wasm32-wasi/c++/v1 -isystem /usr/include/wasm32-wasi
    -O2 -fno-exceptions -fno-rtti -std=c++17)
objs=()
# the Mutable Instruments code, unmodified, as the plugin builds it (TEST mode + the compat shim)
for f in $(find ThirdParty/eurorack -name '*.cc' | sort) Source/Engines/PadEngine.cpp Source/Engines/BraidsModule.cpp \
         Source/Engines/PlaitsModule.cpp Source/Engines/PeaksModule.cpp; do
    o=$OBJ/$(echo "$f" | tr / _).o
    "$CXX" "${FL[@]}" -DTEST -include Source/Engines/mi_compat.h -Wno-macro-redefined -I ThirdParty/eurorack -I Source -c "$f" -o "$o"
    objs+=("$o")
done
for f in Source/Parameters.cpp Source/Kits.cpp web/wd_web.cpp; do
    o=$OBJ/$(echo "$f" | tr / _).o
    "$CXX" "${FL[@]}" -I Source -c "$f" -o "$o"
    objs+=("$o")
done
"$CXX" "${FL[@]}" -mexec-model=reactor -Wl,--strip-all -Wl,--initial-memory=33554432 -Wl,-z,stack-size=262144 \
    "${objs[@]}" -lc++ -lc++abi -o $OUT/woggledrum.wasm

# parameter table, engines and kits straight from the plugin's sources
c++ -std=c++17 -O1 -I Source web/dump_meta.cpp Source/Parameters.cpp Source/Kits.cpp -o $OBJ/dump_meta
$OBJ/dump_meta > $OUT/meta.json

python3 - <<'PY'
import base64, json
out = 'web/out'
wasm = base64.b64encode(open(f'{out}/woggledrum.wasm', 'rb').read()).decode()
html = f'''<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Woggle Drum // Braids - Plaits - Peaks + Woggle Bug</title>
<meta name="description" content="Woggle Drum in your browser: the original Mutable Instruments Braids, Plaits and Peaks code on 16 pads, with a Woggle Bug and two LFOs to modulate every control.">
<link rel="preconnect" href="https://fonts.googleapis.com"><link rel="preconnect" href="https://fonts.gstatic.com" crossorigin><link href="https://fonts.googleapis.com/css2?family=Orbitron:wght@500;700;800&family=Share+Tech+Mono&family=Inter:wght@400;600&display=swap" rel="stylesheet">
<style>{open('web/lib/ui_kit.css').read()}
{open('web/app.css').read()}</style></head>
<body><div id="app"></div>
<script>
// Woggle Drum - browser edition. Source: https://github.com/LexLongcoding/WoggleDrum (web/). AGPL-3.0-or-later;
// the sound engines are Mutable Instruments' Braids, Plaits and Peaks (MIT), compiled unmodified to WebAssembly.
const WASM = "{wasm}";
const WORKLET = {json.dumps(open('web/lib/worklet.js').read())};
const META = {open(f'{out}/meta.json').read().strip()};
{open('web/lib/ui_kit.js').read()}
{open('web/app.js').read()}
</script></body></html>
'''
open(f'{out}/index.html', 'w').write(html)
print(f'wrote {out}/index.html ({len(html)//1024} KB)')
PY
