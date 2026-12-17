# INFINITY POLY

Morphing poly synth by VOG Audio, ported from the Web Audio demo to C++ / JUCE 8.
Builds a standalone app and a VST3 plug-in for Windows, macOS (universal, plus AU) and Linux.

Look: skins Synthwave and Console Green (switchable from the Skin menu, saved with the session),
Machined aluminium knobs, Long-throw console fader, from the "INFINITY plug-in skins" design system.

## Build on GitHub (all three systems)

Push this folder to a GitHub repository, open **Actions > Build INFINITY POLY > Run workflow**,
and enter a version (for example `1.0.0`). Windows, macOS and Linux build side by side, run the
self-test, and publish one release with three zips. Pushing a tag like `v1.0.0` does the same.

## Build on your own computer

Needs CMake 3.22+ and a C++17 compiler (Visual Studio 2022, Xcode, or GCC/Clang).
JUCE is downloaded automatically.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

Linux also needs: `libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev
libxext-dev libfreetype6-dev libfontconfig1-dev libgl1-mesa-dev`.

Results are in `build/InfinityPoly_artefacts/Release/` (Standalone, VST3, and AU on macOS).

Add `-DPOLY_BUILD_TESTS=ON` to also build `PolySelfTest`, which plays chords at morph A and B,
checks the sound, checks that settings are saved, and saves a picture of the window in each skin.

## Sound (same as the web demo)

Per voice: osc1 (saw / square / triangle) + osc2 square at +0.5% detune, into a resonant
low-pass. Morph moves the cutoff from 800 Hz (A) to Cutoff B, resonance from 2 to 8 dB, and a
4 Hz filter LFO from 0 to 300 Hz depth. Envelope: 20 ms attack to 0.4, down to 0.25 by 300 ms,
400 ms release. 16 voices. A soft safety knee above 0.7 stops big chords from clipping.

Two changes from the demo: the "Osc1 Wave" and "Filter Cutoff Morph Range" controls were on the
web page but not connected to the sound; here they work (the second became **Cutoff B**,
default 4.5 kHz, the demo's fixed value).

## Files

- `Source/SynthVoice.h` voice: oscillators, filter, LFO, envelope
- `Source/PluginProcessor.*` parameters, MIDI, master volume, saved state
- `Source/PluginEditor.*` window, keyboard, computer keys
- `Source/Skin.h` skins, knob and fader drawing
- `tests/SelfTest.cpp` self-test
- `.github/workflows/build.yml` three-platform build and release
