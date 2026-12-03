#!/bin/sh
# DUELL's browser build (oscillr/DUELL), as its Pages workflow makes it from the committed sources: gen_only.py, then
# duell/web/emu/build.sh (EMU_PREVIEW=0) and its own note test. Its site publishes it there only, not in the repository.
# Needs Python 3 with Pillow and fontTools, a recent Emscripten (its CI pins 6.0.13), Node.
set -eu
cd "$(dirname "$0")/../DUELL"
python3 gen_only.py
cd duell
rm -f build/emu/duell.wasm
EMU_PREVIEW=0 sh web/emu/build.sh
node web/emu/note_test.mjs build/emu/duell.wasm
