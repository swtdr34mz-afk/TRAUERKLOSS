# TRAUERKLOSS

A duduk plugin: the weeping double reed of Armenia, low and bass duduk included, and a second player who holds the root under your melody (DAM). Scales with quarter tones. Everything is calculated while you play, there are no samples inside.

VST3 for Windows, VST3 / AU / Standalone for Mac, VST3 / LV2 / Standalone for Linux.

![The panel](docs/panel.png)

Build it: `git clone --recursive`, then `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`.

## The measured duduk

The numbers in `dsp/measured.inc` were measured by `tools/table.py` on recordings of real duduks; no recording is part of the plugin:
"Duduk.wav" by juskiddink, played by Steen (CC BY 4.0, freesound.org/s/180004), "Duduk Armenian Sample Sound" by ethnictune (CC0, freesound.org/s/352572), "duduk-improvisation2" by SERGO.TEL (CC BY 3.0, Wikimedia Commons).

## The recorded tones (res/notes)

Only for measuring, they are not in the plugin.

Cut from "Duduk.wav" by juskiddink, played by Steen, https://freesound.org/people/juskiddink/sounds/180004/, licensed under CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/). Changed: cut into single tones, tuned, resampled to 48 kHz mono.
