# HANDOFF - TRAUERKLOSS (duduk: the approved player of WUESTENWIND, coloured by real duduks, all calculated)

## State (25.12.2026)
- Released as 1.0 (sound, look and the gold knobs are accepted). Card, manual and picture: homepage pull request #394, merged when the release has all files; the Discord post follows by itself from CHANGES.md.
- Independent check done before the release. Left as it is: the welcome card and the preset change (shared code, the same in all plugins); the wear of each knob is there but faint.

- 26.12.2026, branch `breath-control`: BREATH, wished by a player of breath controllers. `test` + `hold` until the owner has tried it. First plugin of a round: PUSTEKUCHEN, HEILIGS BLECHLE, WUESTENWIND, HEISSE LUFT, PEQUOD, HATSCHI, PETER MAIER follow, one Discord post for all. After the release: new panel picture on the homepage card, in the manual, on Discord, in P0RT4L.

## Code map
- BREATH: `breathe` and `controls` in the processor, `Players::blown` / `touchOnly` / `blow` in the engine, `Breath` on the panel. Not a parameter: a property `breath` of the project (-1 AUTO, -2 AFTERTOUCH, else the CC). AUTO is bit for bit 1.0. A chosen CC sets the breath absolutely (velocity does not count, below .16 it fades to silence); until it has moved once the velocity plays. CC 1 as breath: the wheel no longer makes the player wilder.
- `dsp/duduk.h` the engine, `dsp/measured.inc` its colours (`tools/table.py`). Engines 1 and 2 were given up: `tools/old`, `tools/recorded/breath.py`, only a yardstick.
- `src/PluginProcessor.*`: SPLIT = DUDUK from F#3, LOW from C#3, BASS below (`dudukFor`). DAM = a second player (`dam`, `holdTone`): starts with the first tone, stops 1.1 s after the last, at 0 nothing changes bit for bit. INIT = example 2.
- `src/Tears.h` the living water (no JUCE): drops in lanes between the knobs, the tear at the lips (falls with a sob or at the end of a line), waves in the heavy drop. `Rain` in the editor runs it on its own thread, only while somebody plays; a host that stops asking for sound counts as silence (`beat`).
- `src/PluginEditor.*` the panel, `src/Keys.h` places (written by `tears_assets.py`, never by hand), `src/TipsText.h`, `src/ManualText.h`.
- Pictures: `tools/design/tears.py` (Blender scene), a push to `art/...` renders `jobs.txt` in parts (about 7 minutes), then `python3 -W ignore tears_assets.py DIR ../../res/gui`.
- The row of knobs (26.12.2026, wished further apart): 118 from knob to knob, 144 over a groove, caps at 92 % (`KX`, `KF` in `tears.py` and `tears_assets.py`, `KNOB_F` in `Keys.h`). `art.yml` renders all jobs again.
- Knobs: `tools/design/gold.py` (gold, lapis, a tear of crystal). A cap comes round eight times, so 20 pictures over 45 degrees (`turns.jpg`) turn it while the light stands still; the tear has 37 pictures (`pointer.png`); `Control::make` melts one into the next and adds each knob's own wear.
- Test: `cmake -B build -DTK_TOOLS=ON`, target `tk_test`, `xvfb-run -a tk_test shots`; `paint_bench` = time per picture.

## What the owner wants
- Note changes like any woodwind, quick and precise: nothing leans, flicks or falls between notes. From PUSTEKUCHEN note for note: do not touch.
- Dry, woody, in the middle like a saxophone or an oboe; not lovely, not dull, not like any flute app. Untamed inside a held note, controlled, never twice alike. Plain keyboard, the mod wheel gives more.
- Knobs in an Arabian style, of gold and very lavish.
- Air behind the tone, warm, never hissing, no pitch in it.
- Examples: ONE file, say what is in it, single and bound tones, never an original recording.

## The engine: what is different from dsp/ney.h
- `sheet`: one measured row per key (`tools/table.py DIR`, wavs decoded from `res/notes`), `SLOPE` = how much faster than the tone each overtone grows. REED .5 = measured, more = the reed beats harder.
- `bloom` + `opens`: a held tone starts covered and opens by 5 dB (800 Hz) to 17 dB (top), the level stays (what the overtones gain, the whole gives back). Closes with every new note.
- `event`: no octave; the sob instead (kind 4): the lip lets go by a half tone and finds back slowly. Kind 3: the lip sags.
- Vibrato late, 5.5 Hz, about 35 cents, mostly in the overtones (`vg`). The ground tone hardly moves (`mids`, `quick`), the pitch hardly trembles (`JM`).
- `scoop`: found from below, only after a rest. `hush`: a fading tone makes room for the next; gaps up to 60 ms stay one breath.
- The pitch moves on every sample (`dinc`), steps would tick on so pure a tone.

## Measured (ours against recorded real tones)
- Overtones 1 to 9 in held tones: 0 -9 -9 -12 -20 -19 -20 -26 -24 (harder than real on purpose; at REED .5 0 -11 -16 -19 -34 -30 -36 -39 -40); real, by tone: 0 -6..-15 -14..-28 -14..-28 -30..-53 -29..-47 -17..-53 -29..-54 -23..-47.
- Tools: `tools/build.sh`, `demo.py OUT.wav`, `clicks.py`, `tuning.py` (1 cent), `recorded/inner.py`, `air.py`, `ref2.py`, `airlife.py`.

## Open
- LOW and BASS DUDUK are scaled, not measured (nothing recorded below F#3); nobody has heard them yet. DAM neither.
- `swtd-card.json` says what it is, for D4WN (common/card/README.md): INSTR, wind, MPE. Tried: D4WN shows it on INSTR with its colours.
- Name checked only by a short web search.
