#!/bin/sh
# CLATTER Pocket's browser build for Luka (clickysteve/clatter-pocket: its site emulates the whole FM-1 running the
# device image; it publishes no native browser build). The FM-1 build's engine (the Makefile's packed variant: the
# LXR-02 synthesis without the FX bus, packed tables), its sequencer and panel, on Luka's host (clatter_web.c, here):
#   firmwares/clatter-pocket/build/web/clatter.wasm
# Needs a recent Emscripten (emcc). Run from anywhere.
# SPDX-License-Identifier: GPL-3.0-only
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../clatter-pocket"
O=build/web
rm -rf "$O" && mkdir -p "$O/obj"

# the Makefile's PACKED_SRC, with its DSP_CFLAGS (and LIBM_RENAMES for libm.c: emcc's C library has the mem* functions).
# The firmware's ITCM/DTCM section attributes become inert annotations, as the Makefile does on macOS.
LXR_SRC=$(find lxr/upstream/Core/Src -name '*.c' ! -name MidiParser.c | sort)
LXR_FX="lxr/upstream/Core/Src/Soundengine/FxBus.c $(ls lxr/upstream/Core/Src/Soundengine/DSPAudio/FX/*.c 2>/dev/null)"
SKIP=" $(echo $LXR_FX) lxr/upstream/Core/Src/Soundengine/DSPAudio/wavetable.c lxr/upstream/Core/Src/Soundengine/DSPAudio/transientTables.c lxr/upstream/Core/Src/Soundengine/MIDI/ParameterArray.c"
DSP="-O3 -ffast-math -freciprocal-math -ffp-contract=off -ffreestanding -fno-builtin -w -Dsection=annotate \
  -Ilxr/shim -Ilxr/shim/libc -Ilxr/upstream/Core/Inc -Iengine"
RENAMES="-Dmemset=lxr_unused_memset -Dmemcpy=lxr_unused_memcpy -Dmemmove=lxr_unused_memmove \
  -D__extendhfsf2=lxr_unused_extendhfsf2 -D__truncsfhf2=lxr_unused_truncsfhf2"
i=0
for f in $LXR_SRC lxr/bridge/lxr_params.c lxr/bridge/libm.c engine/pocket_lxr.c engine/fx_off.c \
         engine/lxr_tables_packed.c engine/lxr_tables_unpack.c engine/pocket_param_table.c; do
    case " $SKIP " in *" $f "*) continue;; esac
    extra=; [ "$f" = lxr/bridge/libm.c ] && extra=$RENAMES
    i=$((i + 1)); emcc $DSP $extra -c "$f" -o "$O/obj/dsp$i.o"
done

# the sequencer and the panel (the Makefile's SEQ and PANEL, without its fake flash: the host has the flash), and the host
HOST="-O2 -std=c11 -w -Iengine -Iui -Iseq"
for f in seq/pocket_seq.c seq/pocket_gen.c seq/pocket_kit.c ui/pocket_panel.c ui/pocket_midi.c ui/pocket_store.c \
         ui/pocket_history.c "$HERE/clatter_web.c"; do
    i=$((i + 1)); emcc $HOST -c "$f" -o "$O/obj/app$i.o"
done
emcc -O2 --no-entry -sSTANDALONE_WASM -sFILESYSTEM=0 -sSTACK_SIZE=1048576 -sINITIAL_MEMORY=33554432 \
    -o "$O/clatter.wasm" "$O"/obj/*.o -lm
echo "build.sh: $PWD/$O/clatter.wasm ($(wc -c < "$O/clatter.wasm") B)"
