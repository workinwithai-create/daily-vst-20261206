# Resonant Aftertouch Strings

**Today’s Instrument: Resonant Aftertouch Strings**  
A polyphonic live-oriented string synthesizer that uses channel aftertouch for expressive vibrato and filter modulation, and the sustain pedal for natural note holding, designed for cinematic performances.

## Build Notes

Requires CMake 3.22+ and a C++20 compiler.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Artefacts will be in `build/ResonantAftertouchStrings_artefacts/Release/`.

- VST3: `VST3/ResonantAftertouchStrings.vst3`
- Standalone: `Standalone/ResonantAftertouchStrings`

JUCE 8 is fetched automatically via FetchContent.

GitHub Actions builds Release VST3 + Standalone on macOS and Windows, packages them as zips, and attaches them to a GitHub Release.

## Features

- Channel aftertouch modulates filter cutoff and vibrato depth
- Sustain pedal (CC64) holds notes naturally
- ADSR envelope, lowpass filter, safety limiter
- APVTS parameter smoothing and state save/load
- Dark cinematic UI
