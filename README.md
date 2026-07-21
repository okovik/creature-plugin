# CREATURE — vocal resynthesis effect

CREATURE is an insert vocal effect for the `xerces megaera` project. Record a
dry vocal clip in Ableton, place CREATURE after it, and continue changing or
automating the effect without modifying the original recording. It
does not attempt to copy SOPHIE's private signal chain. It turns the technique
demonstrated in the supplied reference—down-pitched, pitch-tracked vocoding—into
a playable instrument.

## Current prototype (0.1)

- conservative monophonic vocal pitch tracker;
- internal saw/pulse/sub/noise carrier;
- carrier transposition from -48 to +24 semitones;
- 8–64 logarithmic vocoder bands;
- independent spectral/formant displacement;
- separate consonant `Air` path;
- three high-Q `Glass` resonators;
- stereo micro-detuning;
- click-free envelope followers and output saturation;
- JUCE wrapper for AU and VST3.

The standalone DSP library has no third-party dependency. There is no standalone
application. The plugin wrapper requires
JUCE 8 and macOS/Xcode for AU builds.

## Quick DSP test

```sh
c++ -std=c++20 -O2 -Wall -Wextra -pedantic \
  src/CreatureDSP.cpp tests/CreatureDSPTest.cpp -Isrc -o creature_test
./creature_test
```

To render a 32-bit float WAV through the current reference preset:

```sh
c++ -std=c++20 -O2 src/CreatureDSP.cpp tools/RenderWav.cpp -Isrc -o creature_render
./creature_render input-f32.wav creature-output.wav
```

## macOS plugin build

Install Xcode, CMake and clone JUCE locally. Then:

```sh
cmake -S . -B build -G Xcode \
  -DCREATURE_BUILD_PLUGIN=ON \
  -DJUCE_PATH=/absolute/path/to/JUCE \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release
```

The first build deliberately uses JUCE's generic parameter editor. The custom
modular interface, external sidechain carrier, polyphonic choir, oversampling,
presets and commercial Developer ID notarization belong to the next milestones.

`.github/workflows/build-macos.yml` produces an ad-hoc signed universal AU/VST3
zip on a macOS runner. See `INSTALL-macOS.md` for installation and Ableton use.

## Reference reconstruction notes

The tutorial reference uses a vocal pitched down 12 semitones, Ableton Vocoder
in Pitch Tracking mode, a very low internal oscillator, a high band count,
low-frequency cleanup and downward formant adjustment. The author explicitly
presents it as an approximation, not SOPHIE's confirmed method.
