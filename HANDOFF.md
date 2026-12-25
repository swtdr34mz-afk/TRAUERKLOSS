# HANDOFF - TRAUERKLOSS (duduk: the approved player of WUESTENWIND, coloured by real duduks, all calculated)

## State (25.12.2026)
- Sound engine 3, `dsp/duduk.h`. Example 1: "too soft, too tame". Since then harder and wilder (`beating`: a reed that slams, `bite`: the tongue, more and deeper sobs, throat); example 2 is out, waiting for the verdict. No plugin, no PR yet.
- Panel: first picture of the new look (`docs/panel-draft.jpg`) is out, waiting for the verdict (`tools/design/tears.py` = the scene, `tears_draft.py` = writing, values and glow on top).
- Engines 1 (computed) and 2 (recorded tones) were given up: `tools/old`, `tools/recorded/breath.py`, only a yardstick.

## The panel (idea: a tear in the night; WUESTENWIND is dry and hot, this one is wet and cold)
- One close picture, 1500 x 960: on dark lacquered wood the big reed (bound with cord), from whose lips a heavy drop has fallen = the disc of the scales (24 small drops around it are the quarter tones); below, across the whole width, the duduk itself with the 12 knobs in its finger holes: REED WOOD AIR WARM | LIFE SLIDE VIB RATE | DAM ROOM SIZE VOLUME.
- The bridle on the reed slides to DUDUK, LOW or BASS (`STOPS`). DAM at 0 = off. Switches (SCALE, WHITE KEYS, SPLIT, MPE) are drops that light up.
- One light colour, ice blue (water with light in it). Light: a barred window upper left and a candle at the right; both stand in every drop.
- Live, planned: drops grow with the breath and run down, the heavy drop trembles with the vibrato, the tear at the lip falls with a sob. As in WUESTENWIND on its own thread, nothing while nobody plays.
- Water: `Film` = height field, `gathered` = the light it gathers on the wood (caustics, worked out beside Blender). `python3 tears.py OUT 100 110 look` takes about 20 minutes on 2 cores; crops: `x y w h suffix`.

## Next step after a yes
1. Copy src, CMakeLists, packaging, common, `ww_test` from WUESTENWIND main; namespace `tk`, code Trkl, `TK_TOOLS`. Final pictures at 200 % (split over jobs), bridle and knobs as parts of their own.
2. DAM: second player on ROOT, starts with the first note, ends after the last, never seems to breathe. Solo only, no POLY.
3. PR with `test` + `hold` (Windows only). Release only after the owner's word.

## What the owner wants
- Note changes like any woodwind, quick and precise: nothing leans, flicks or falls between notes. From PUSTEKUCHEN note for note: do not touch.
- Dry, woody, in the middle like a saxophone or an oboe; not lovely, not dull, not like any flute app. Untamed inside a held note, controlled, never twice alike. Plain keyboard, the mod wheel gives more.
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
- LOW and BASS DUDUK are scaled, not measured (nothing recorded below F#3); nobody has heard them yet.
- Name checked only by a short web search.
