#!/bin/sh
# Tono's browser build (pietrobolcato/tono: its site plays the release package in a whole-chip emulator, and its own
# native browser emulator, web/emu/, is no longer built). The Tono edition, as ambplus/build.sh builds it (AMBPLUS=1):
# its generators (tools/build.py's generate(), without the JieLi toolchain), then web/emu/build.sh with -DAMBPLUS=1.
# Needs patches/tono/ applied (build-firmwares.ps1 does), Python 3 with Pillow and fontTools, a recent Emscripten.
# web/emu/build.sh stops after the wasm, copying page files that are gone: only the wasm is wanted here.
set -eu
cd "$(dirname "$0")/../tono"
AMBPLUS=1 python3 -c "import sys; sys.argv = ['build.py']; sys.path.insert(0, 'tools'); import build; build.generate()"
rm -f build/emu/felucca.wasm
EMU_CFLAGS="-DAMBPLUS=1" sh web/emu/build.sh || true
[ -s build/emu/felucca.wasm ] || { echo "tono-web.sh: the emulator did not compile" >&2; exit 1; }
echo "tono-web.sh: build/emu/felucca.wasm ($(wc -c < build/emu/felucca.wasm) B)"
