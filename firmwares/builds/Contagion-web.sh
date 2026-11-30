#!/bin/sh
# Contagion's browser build (Kayman18/Contagion publishes none): its own generators, as its
# build-firmware.sh runs them, then fm1-base's web emulator (base/tools/build.py app --web).
# fm1-base's copy in Contagion leaves out the emulator's demo page (base/web/emu/index.html), so
# build.py stops after app.wasm is written, on the page; only the wasm is wanted here.
# Needs Node, Python 3 and a recent Emscripten (emcc). Run from anywhere.
set -eu
cd "$(dirname "$0")/../Contagion"
node tools/generate_presets.cjs ALL reference/factory-sysex
node tools/generate-matrix.cjs
node tools/generate_preset_status.cjs
python3 tools/pack_factory.py ALL
python3 tools/pack_eq.py
python3 tools/make_wave_cache.py
printf '/* Set by build-firmware.sh. */\n#define VC_VOICES_BUILD %s\n' 8 > engine/voice_count.h
rm -f app/build/emu/app.wasm
python3 base/tools/build.py app --web || true
[ -s app/build/emu/app.wasm ] || { echo "Contagion-web.sh: the emulator did not compile" >&2; exit 1; }
echo "Contagion-web.sh: app/build/emu/app.wasm ($(wc -c < app/build/emu/app.wasm) B)"
