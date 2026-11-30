#!/bin/sh
# FM-1 SID's browser build for Luka (joakimeriksson/fm1-sid publishes none: its page emulates the whole FM-1).
# Its fm1-dock module (dock/fm1sid_module.c: all of the firmware) on Luka's own host (fm1sid_web.c, here), with
# the tunes its own firmware carries (dock/build_solo.sh's: GoatTracker 2's example songs, Dojo first):
#   firmwares/fm1-sid/build/web/fm1sid.wasm
# Needs Python 3, a C compiler (cc), a recent Emscripten (emcc), git and curl. Fetches what fm1-sid's
# tools/fetch_ext.sh would, where it is not there yet: reSID 0.16 (Dag Lem) from the copy bundled in Ubuntu's
# sidplay-libs 2.1.1 source (its sha256 checked: www.zimmers.net, fetch_ext.sh's source, may not be reachable),
# floooh's m6502.h; and fm1-dock (the module interface: hb_module.h, hb_fm1.h) next to fm1-sid. Run from anywhere.
# SPDX-License-Identifier: GPL-3.0-only
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../fm1-sid"
DOCK="${FM1_DOCK:-$PWD/../fm1-dock}"
O=build/web
mkdir -p "$O" ext/chips

# --- what fm1-sid's tools/fetch_ext.sh fetches (the parts the firmware needs)
if [ ! -d ext/resid-0.16 ]; then
    T=$(mktemp -d)
    curl -sSfL -o "$T/sl.tgz" http://archive.ubuntu.com/ubuntu/pool/universe/s/sidplay-libs/sidplay-libs_2.1.1.orig.tar.gz
    echo "e9a24ada48215a46d2c232a70c5601bc9505e997f120e8f2ba3713e09e28d1f9  $T/sl.tgz" | sha256sum -c --quiet
    tar xzf "$T/sl.tgz" -C "$T" sidplay-libs-2.1.1/resid
    grep -q "AM_INIT_AUTOMAKE(resid, 0.16)" "$T/sidplay-libs-2.1.1/resid/configure.in"
    mv "$T/sidplay-libs-2.1.1/resid" ext/resid-0.16
    rm -rf "$T"
    # (fetch_ext.sh's own edits: the wave tables as constants, in flash on the FM-1)
    sed -E -i -e 's/static reg8 wave(6581|8580)([PST_]+)\[\];/static const unsigned char wave\1\2[];/' \
        -e 's/^( +)reg8\* wave(__ST|_P_T|_PS_|_PST);/\1const unsigned char* wave\2;/' ext/resid-0.16/wave.h
    for f in ext/resid-0.16/wave6581*.cc ext/resid-0.16/wave8580*.cc; do
        sed -i 's/^reg8 WaveformGenerator::wave/const unsigned char WaveformGenerator::wave/' "$f"
    done
fi
[ -f ext/chips/m6502.h ] || curl -sSfL -o ext/chips/m6502.h https://raw.githubusercontent.com/floooh/chips/master/chips/m6502.h
if [ -d "$DOCK/.git" ]; then git -C "$DOCK" pull -q --ff-only || echo "build.sh: fm1-dock not updated" >&2
else git clone -q --depth 1 https://github.com/joakimeriksson/fm1-dock.git "$DOCK"; fi

# --- what fm1-sid's dock/build_solo.sh makes before it builds
python3 firmware/gen_assets.py "$O/assets.h"
cc -O2 -Isrc -o "$O/combtab" tools/combtab.c
"$O/combtab" > "$O/sid_comb.h"
if [ $# -eq 0 ]; then
    set -- tunes/goattracker/dojo.sng tunes/goattracker/unleash.sng tunes/goattracker/sanction.sng \
           tunes/goattracker/consultant.sng tunes/goattracker/transylvanian.sng tunes/goattracker/hyperspace.sng \
           tunes/goattracker/sixpack.sng tunes/goattracker/ghosttrackers.sng tunes/goattracker/everlasting.sng \
           tunes/goattracker/cabrinigreen.sng
fi
python3 dock/mkpack.py "$O/pack.c" "$@"

# --- the build: module.cfg's sources and flags, on the host here
INC="-Idock -Isrc -Iplayer -Iext/chips -I$O -I$DOCK/firmware/dock -I$DOCK/modules/lib"
CF="-O2 -ffp-contract=off -DSID_COMB_CONST -w"
rm -f "$O/fm1sid.wasm" "$O"/*.o
for f in sid voice wave envelope filter extfilt pot wave6581_PST wave6581_PS_ wave6581_P_T wave6581__ST \
         wave8580_PST wave8580_PS_ wave8580_P_T wave8580__ST; do
    em++ $CF -fno-exceptions -fno-rtti -Iext/resid-0.16 -c ext/resid-0.16/$f.cc -o "$O/resid_$f.o"
done
em++ $CF -fno-exceptions -fno-rtti -c dock/resid_glue.cc -o "$O/resid_glue.o"
emcc $CF $INC -c "$HERE/fm1sid_web.c" -o "$O/fm1sid_web.o"
for f in src/sid.c src/sidsynth.c player/psid.c player/gt2.c player/gt2edit.c "$O/pack.c"; do
    emcc $CF $INC -c "$f" -o "$O/$(basename "$f" .c).o"
done
emcc -O2 --no-entry -sSTANDALONE_WASM -sFILESYSTEM=0 -sSTACK_SIZE=1048576 -sINITIAL_MEMORY=33554432 \
    -o "$O/fm1sid.wasm" "$O"/*.o
echo "build.sh: $PWD/$O/fm1sid.wasm ($(wc -c < "$O/fm1sid.wasm") B)"
