# Firmware Interface Specification: FM-1 SID

> **Repository**: [joakimeriksson/fm1-sid](https://github.com/joakimeriksson/fm1-sid)  
> **Author**: Joakim Eriksson  
> **License**: GPL-3.0-only (parts BSD-2-Clause, GPL-2.0-or-later)  
> **Interface Family**: `none (no browser build: its page emulates the FM-1)`  
> **Source Shim**: `-`  
> **Build Instructions**: `make firmware (device package: web/sidplayer.fwsc)`  
> **Binary Artifact**: `dist/fm1-sid.wasm` (0.0 KB, SHA-256: `...`)  

## Overview

A Commodore 64 SID player and tracker: plays SID tunes (all of HVSC from its page) through reSID, and writes songs in a GoatTracker-style editor. Its browser page runs the device package in the fm1-emu emulator, so there is no browser build for Luka to play.

## Architectural Summary

| Attribute | Details |
| :--- | :--- |
| **Interface Family** | `none (no browser build: its page emulates the FM-1)` |
| **Linear Memory** | WebAssembly Linear Memory (32-bit pointers) |
| **Clock Model** | AudioWorklet frame pull; host calls render per audio block (128 frames / 2.9 ms) |
| **Sample Rate** | 44,100 Hz stereo interleaved or split float32 arrays |
| **Display Resolution** | 240 x 240 pixels (RGB565 in device byte order) |
| **Exported Functions** | 0 exported WebAssembly functions |
| **Imported Symbols** | None (self-contained) |

## Exported Interface Functions

*Build pending. Run the build script to generate `fm1-sid.wasm`.*

## Integration with FM-1 Adapter Player

To play this native build in the web client, `ui/web/native-worklet.js` interfaces with these exports:
1. **Audio Loop**: Invokes audio render function every 128 frames, passing output to Web Audio graph.
2. **UI Updates**: Polls framebuffer and screen draw revisions every 16–33 ms to update HTML5 canvas.
3. **Controls Dispatch**: Dispatches button masks, rotary encoder steps, and MIDI messages from user gestures.
4. **State Persistence**: Serializes flash NOR or object storage buffers into IndexedDB when writing settles.

