# Joe BEQ

A 4-band parametric EQ (low shelf, two peaking bands, high shelf, plus output gain) with a live
response curve and a swamp look: mossy knobs, lily pads, drifting fireflies. VST3, works in FL Studio.

## Build (Windows)

You need: Visual Studio 2022 (Desktop C++ workload), CMake 3.22+, Git. Internet is needed once, to fetch JUCE.

    cmake -B build -G "Visual Studio 17 2022"
    cmake --build build --config Release

The VST3 is copied to `C:\Program Files\Common Files\VST3\` automatically
(run the terminal as Administrator, or copy `build\SwampEQ_artefacts\Release\VST3\Joe BEQ.vst3` yourself).

## Use in FL Studio

1. Options > Manage plugins > Find installed plugins (make sure your VST3 folder is scanned).
2. Add "Joe BEQ" to a mixer insert slot.

## Controls

Each band has Freq, Gain and Q. Double-click a knob to reset it. Gain range is +/-18 dB.
