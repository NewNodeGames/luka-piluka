# FM-1 Community Firmwares Automation & Interface Documentation

This directory contains the automated single-click tooling to clone, update, build, and document all 46 community firmwares for the M-VAVE FM-1 pocket synthesizer.

## Single-Click Execution

You can run the entire workflow in **one click**:

1. **Option 1 (Windows Explorer Double-Click)**:
   Double-click `build-all.cmd`. This automatically runs the PowerShell script with `-ExecutionPolicy Bypass` and keeps the terminal window open to display the results.

2. **Option 2 (PowerShell)**:
   Open a terminal in `/firmwares` and run:
   ```powershell
   .\build-firmwares.ps1
   ```

### What the Script Does Automatically

1. **Clones & Updates**: Loops through all 46 community repositories, clones any missing ones, fetches every branch (some builds come from `gh-pages`), switches to each repository's own default branch and fast-forwards it. Luka's own changes to a firmware (`patches/<id>/*.patch`) are taken off before the update and put back on after it.
2. **Generates / Retrieves Native Web WASM**:
   - Executes repo build instructions if compilation tools (`emcc`, `clang`, `wasi-sdk`, `zig`) are installed on the host.
   - Reliably extracts and verifies the official native web WebAssembly artifact produced by the repo's instructions (from repository paths, build branches, or release artifacts).
   - Places all 44 output WASM binaries in `firmwares/dist/`.
3. **Generates Full Interface Documentation**:
   - Dynamically reflects exported and imported WebAssembly functions from each binary.
   - Generates individual specification documents in `firmwares/docs/<firmware>.md`.
   - Generates the master catalog in `firmwares/INTERFACES.md`.
   - Generates the machine-readable metadata index in `firmwares/dist/manifest.json`.

---

## Repositories Covered (46 Firmwares)

| Firmware | Repository | Branch | Interface Style |
| :--- | :--- | :--- | :--- |
| **FMini-1** | [ruppert/fmini-1](https://github.com/ruppert/fmini-1) | `main` | `felucca` |
| **Melodee** | [keremimo/melodee](https://github.com/keremimo/melodee) | `main` | `melodee` |
| **Skiff** | [illuminus5/skiff](https://github.com/illuminus5/skiff) | `main` | `felucca` |
| **Felucca** | [hugelton/Felucca](https://github.com/hugelton/Felucca) | `main` | `felucca` |
| **AMB-1** | [charlesvestal/fm1-amb](https://github.com/charlesvestal/fm1-amb) | `main` | `x0x` |
| **OberVave** | [zvenson/obervave](https://github.com/zvenson/obervave) | `main` | `sim` |
| **GR!MM** | [GRiMMBIENT/grimm](https://github.com/GRiMMBIENT/grimm) | `main` | `asyncify` |
| **X0X** | [charlesvestal/fm1-x0x](https://github.com/charlesvestal/fm1-x0x) | `main` | `x0x` |
| **Niagara Drift** | [evanyerburgh/niagara-drift](https://github.com/evanyerburgh/niagara-drift) | `main` | `x0x` |
| **MONK-1** | [charlesvestal/fm1-monk](https://github.com/charlesvestal/fm1-monk) | `main` | `x0x` |
| **Loom** | [charlesvestal/fm1-loom](https://github.com/charlesvestal/fm1-loom) | `main` | `x0x` |
| **Mutable Dreams** | [kidbee85-beep/mutable-dreams](https://github.com/kidbee85-beep/mutable-dreams) | `main` | `dream` |
| **FRASIL** | [styvesgoupil/frasil](https://github.com/styvesgoupil/frasil) | `main` | `frasil` |
| **CoralFlower** | [FicusFicusov/CoralFlower](https://github.com/FicusFicusov/CoralFlower) | `main` | `coralflower` |
| **S1Vave** | [AndrewGG88/S1Vave](https://github.com/AndrewGG88/S1Vave) | `master` | `sim` |
| **ZEN-1** | [aceyprime/zen-1](https://github.com/aceyprime/zen-1) | `main` | `zen` |
| **Arctic Scream** | [PolarPatch/Arctic-scream-FM-1](https://github.com/PolarPatch/Arctic-scream-FM-1) | `main` | `asyncify` |
| **FiMba-1** | [jadamsowers/fm1-fimba](https://github.com/jadamsowers/fm1-fimba) | `main` | `x0x` |
| **Aisling** | [stephencummins/fm1-aisling](https://github.com/stephencummins/fm1-aisling) | `main` | `x0x` |
| **SATIE-1** | [OCKM-STUDIO/SATIE-1](https://github.com/OCKM-STUDIO/SATIE-1) | `main` | `x0x` |
| **Nachtfahrt** | [FartyPants/fm1-nachtfahrt](https://github.com/FartyPants/fm1-nachtfahrt) | `main` | `x0x` |
| **OG Synth** | [mikejohnsonbeats/OG-Synth-source](https://github.com/mikejohnsonbeats/OG-Synth-source) | `main` | `x0x` |
| **ATEK 303** | [animatek/FM1-Animatek](https://github.com/animatek/FM1-Animatek) | `main` | `x0x` |
| **JIANT** | [juanjiant-bit/JIANT](https://github.com/juanjiant-bit/JIANT) | `main` | `felucca` |
| **Golana** | [Gadlele/Golana](https://github.com/Gadlele/Golana) | `main` | `felucca` |
| **LOAF BREAKER** | [FLEXOR-R/loaf-breaker](https://github.com/FLEXOR-R/loaf-breaker) | `loaf` | `x0x` |
| **Blop** | [OSR-Experiment/OSR-1](https://github.com/OSR-Experiment/OSR-1) | `main` | `x0x` |
| **JAMTRACK** | [Philip-Bos/jamtrack-fm1](https://github.com/Philip-Bos/jamtrack-fm1) | `main` | `x0x` |
| **PERF-1** | [deamonSLINKY/PERF-1](https://github.com/deamonSLINKY/PERF-1) | `main` | `x0x` |
| **M-PYRE** | [HistoryOfSky/m-pyre](https://github.com/HistoryOfSky/m-pyre) | `main` | `mpyre` |
| **Chimera Vocal** | [shan-sherif/fm-1-chimera-vocal](https://github.com/shan-sherif/fm-1-chimera-vocal) | `main` | `x0x` |
| **Demake** | [InigoHernandez/demake-synth](https://github.com/InigoHernandez/demake-synth) | `main` | `demake` |
| **viscera** | [De-Pattern/viscera](https://github.com/De-Pattern/viscera) | `main` | `viscera` |
| **SLOOP 3** | [isod89/sloop3-fm1](https://github.com/isod89/sloop3-fm1) | `main` | none (no browser build) |
| **JamesOS** | [aarongrando/JamesOS](https://github.com/aarongrando/JamesOS) | `main` | none (no browser build) |
| **h1** | [jakehandy/h1](https://github.com/jakehandy/h1) | `main` | `x0x` (built here, see below) |
| **M-Vsynth2** | [bk40-home/M-Vsynth2](https://github.com/bk40-home/M-Vsynth2) | `main` | `wsim` |
| **JT-80x0** (formerly M-vance) | [bk40-home/M-vance](https://github.com/bk40-home/M-vance) | `main` | `wsim` |
| **Contagion** | [Kayman18/Contagion](https://github.com/Kayman18/Contagion) | `main` | `x0x` (built here, see below) |
| **FM-1 SID** | [joakimeriksson/fm1-sid](https://github.com/joakimeriksson/fm1-sid) | `main` | `x0x` (built here, see below) |
| **r10.groove** | [r10makesbeats/r10.groove](https://github.com/r10makesbeats/r10.groove) | `main` | `x0x` (built here: its `build.sh --web`) |
| **Tono** | [pietrobolcato/tono](https://github.com/pietrobolcato/tono) | `main` | `felucca` (built here, see below) |
| **Nano Freak** | [Virusiinstaller/nano-freak-fm1](https://github.com/Virusiinstaller/nano-freak-fm1) | `main` | `felucca` |
| **DUELL** | [oscillr/DUELL](https://github.com/oscillr/DUELL) | `main` | `felucca` (built here, see below) |
| **L/RRY** | [oscillr/LRRY](https://github.com/oscillr/LRRY) | `main` | `felucca` (its release's emulator zip) |
| **CLATTER Pocket** | [clickysteve/clatter-pocket](https://github.com/clickysteve/clatter-pocket) | `main` | `x0x` (built here, see below) |

### L/RRY: its release's emulator

L/RRY's site does not build its emulator: its Pages workflow unpacks `lrry-emulator-<version>.zip` from the newest release.
`extract-artifacts.mjs` does the same (type `release-zip`: the newest tag of the local clone, the zip read in Node, no unzip
tool). Its source build does not run at 0.3.1 (`tools/owner_sounds.py` names a sound its list no longer has).

### CLATTER Pocket: built here, on a host of Luka's own

CLATTER Pocket's site emulates the whole FM-1 running the device image; there is no native browser build. Its layers are
platform-free (the LXR-02 synthesis, `engine/`, `seq/`, `ui/`), and its FM-1 application is one file
(`firmware/fm1/replace/clatter_pocket_app.c`). [`builds/clatter-pocket/clatter_web.c`](builds/clatter-pocket/clatter_web.c)
drives them as that file does (the control poll, paint, LEDs, MIDI, the audio hook) and gives fm1-base's web interface, so
it plays as `x0x`; its four store sectors are a RAM flash kept as one saved object. [`builds/clatter-pocket/build.sh`](builds/clatter-pocket/build.sh)
compiles the FM-1 build's engine (the Makefile's packed variant, no FX bus) with `emcc`. The LXR firmware's additional
terms apply: it is a modified version of that firmware's sound engine, and not an Erica Synths or M-VAVE product.

### r10.groove, DUELL: built here, as their own scripts do

**r10.groove** is an fm1-base app (fm1-base a submodule): `build-firmwares.ps1` runs its own `build.sh --web` (fm1-base's web
emulator, with its Terminus font set). **DUELL**'s site builds its emulator from the committed sources in its Pages workflow
and publishes it only there; [`builds/DUELL-web.sh`](builds/DUELL-web.sh) does the same (`gen_only.py`, then
`duell/web/emu/build.sh` and its note test). Both need a recent `emcc`, and DUELL Python with Pillow and fontTools.

### Tono: built here, with a patch

Tono's site plays its release package in a whole-chip emulator; its own native browser emulator (`web/emu/felucca_web.c`)
is no longer built, and had fallen behind the firmware. [`patches/tono/`](patches/tono/) brings it up to date in two
places: the HAL's `fm1_audio_prepare` / `fm1_audio_start` (it had only `fm1_audio_init`), and the Tono edition's engine,
`src/amb_native.c`, included as `src/felucca.c` includes it. [`builds/tono-web.sh`](builds/tono-web.sh) runs its
generators as `ambplus/build.sh` would (`tools/build.py`'s `generate()` with `AMBPLUS=1`, no JieLi toolchain), then
`web/emu/build.sh` with `-DAMBPLUS=1`. Needs Python with Pillow and fontTools, and a recent `emcc`. Tono plays its
arrangement when PLAY is pressed.

### FM-1 SID: built here, on a host of Luka's own

FM-1 SID publishes no browser build: its own page emulates the whole FM-1. But it is also an **fm1-dock module**
(`dock/fm1sid_module.c`: all of the firmware behind fm1-dock's small module interface), and
[`builds/fm1-sid/fm1sid_web.c`](builds/fm1-sid/fm1sid_web.c) is a host for that interface which gives the page
fm1-base's web interface, so it plays as `x0x`, lights and saves included (its settings, and its songs in 16 slots of 3
banks). Nothing of fm1-sid is changed. [`builds/fm1-sid/build.sh`](builds/fm1-sid/build.sh) fetches what its
`tools/fetch_ext.sh` would: **reSID 0.16** (from the copy in Ubuntu's `sidplay-libs` 2.1.1 source, sha256 checked: the
script's own source, www.zimmers.net, may not be reachable), `m6502.h`, and **fm1-dock** (its headers) next to fm1-sid;
makes the assets, the comb tables and the tune pack (GoatTracker 2's ten example songs, as its own firmware carries);
and builds with `emcc`/`em++`. Two things a single-threaded host has to do differently: the app waits for the audio
interrupt in places (`fm1_delay_ms` spins on `ms()`), so the host's clock moves on when it is asked thousands of times in
a row; and the host's own file-scope names are all `w_`-prefixed, since C merges two `static` tentative definitions
of the same name (FM-1 SID's `last_draw` was one).

### Contagion: built here

Contagion is an fm1-base app (fm1-base copied into its repository) and publishes no browser build.
[`builds/Contagion-web.sh`](builds/Contagion-web.sh) runs its generators as its `build-firmware.sh` does, then fm1-base's
`tools/build.py app --web` (a recent `emcc`). Its copy of fm1-base leaves out the emulator's demo page, so `build.py` stops
once `app.wasm` is written; the script checks for the wasm and goes on. Without `emcc` the build already in
`dist/Contagion.wasm` stays. It has **no licence file** (its fm1-base copy is MPL-2.0).

### h1: built here, with a patch

h1 publishes no browser build, so the script builds one: `build.sh --web` in its repository (fm1-base's
`tools/build.py app --web`), which needs **Emscripten** (`emcc`, a recent one: Ubuntu's 3.1.6 is too old; `emsdk install latest`
works). Upstream h1 does not compile for the browser as it is: fm1-base's emulator (`base/web/emu/emu_web.c`) compiles
`app/app.c` into its own file and keeps its audio output in a global named `ring`, and h1's loop store has the same name.
[`patches/h1/0001-web-emulator-loop-ring-name.patch`](patches/h1/0001-web-emulator-loop-ring-name.patch) renames the loop store
`loop_ring`; nothing else changes, and the device build is unaffected. Without `emcc` the build already in `dist/h1.wasm`
stays. If an update to h1 stops the patch applying, the script warns: update the patch (or drop it, once h1 fixes the
name itself).

---

## Directory Structure

```
firmwares/
├── build-all.cmd                 # Double-clickable Windows launcher
├── build-firmwares.ps1           # Main PowerShell automation script
├── extract-artifacts.mjs         # Verified WASM artifact extraction & retrieval
├── generate-interface-docs.mjs   # WebAssembly reflection & markdown generator
├── INTERFACES.md                 # Master interface specification and comparison catalog (46 firmwares)
├── README.md                     # This documentation
├── docs/                         # Detailed interface specifications for all 46 firmwares
│   ├── Arctic-scream-FM-1.md
│   ├── CoralFlower.md
│   ├── Felucca.md
│   ├── fm1-aisling.md
│   ├── fm1-amb.md
│   ├── fm1-fimba.md
│   ├── fm1-loom.md
│   ├── fm1-monk.md
│   ├── fm1-nachtfahrt.md
│   ├── fm1-x0x.md
│   ├── fmini-1.md
│   ├── frasil.md
│   ├── grimm.md
│   ├── melodee.md
│   ├── mutable-dreams.md
│   ├── niagara-drift.md
│   ├── obervave.md
│   ├── S1Vave.md
│   ├── SATIE-1.md
│   ├── skiff.md
│   └── zen-1.md
├── builds/                       # Luka's own builds for firmwares with no browser build (Contagion, fm1-sid/, tono, DUELL, clatter-pocket/)
├── patches/                      # Luka's own changes to a firmware, applied after each update (h1, tono)
│   └── h1/*.patch
├── dist/                         # Web native WASM binaries & machine-readable manifest
│   ├── *.wasm (44 binaries)
│   └── manifest.json
└── [cloned repositories: 21 firmware source repos]
```
