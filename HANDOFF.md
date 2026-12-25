# HANDOFF - TRAUERKLOSS (duduk: the approved player of WUESTENWIND, coloured by real duduks, all calculated)

## State (25.12.2026)
- Sound engine 3, `dsp/duduk.h`. One listening example is out (single tones, a bound lament in HIJAZ, the same with small gaps), waiting for the verdict. No plugin, no panel, no PR yet.
- Engines 1 (computed, 23.12.) and 2 (recorded tones moved by a player, 24.12.) were given up: 1 did not convince, 2 is the way that was rejected on the ney for its note changes. Both only as a yardstick now: `tools/old`, `tools/recorded/breath.py`.
- If yes: plugin from WUESTENWIND 1.1 (processor, SCALE, SPLIT, test, workflows are already here with the right names), a DAM switch, own panel: close up, hot, dark, more detail, never a wide landscape.

## Next step after a yes
1. Copy src, CMakeLists, packaging, common, `ww_test` from WUESTENWIND main; namespace `tk`, code Trkl, `TK_TOOLS`.
2. DAM: second player on ROOT, starts with the first note, ends after the last, never seems to breathe. Solo only, no POLY (as decided for the ney).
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
- Overtones 1 to 9 in held tones: 0 -11 -16 -19 -34 -30 -36 -39 -40; real, by tone: 0 -6..-15 -14..-28 -14..-28 -30..-53 -29..-47 -17..-53 -29..-54 -23..-47.
- Tools: `tools/build.sh`, `demo.py OUT.wav`, `clicks.py`, `tuning.py` (1 cent), `recorded/inner.py`, `air.py`, `ref2.py`, `airlife.py`.

## Open
- LOW and BASS DUDUK are scaled, not measured (nothing recorded below F#3); nobody has heard them yet.
- Name checked only by a short web search.
