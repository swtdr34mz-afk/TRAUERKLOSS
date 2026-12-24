# HANDOFF - TRAUERKLOSS (duduk, all computed, no samples)

## State (24.12.2026)
- New way: RECORDED tones moved by a player (`tools/recorded/breath.py`), because the computed ney was rejected ("sounds terrible") and the computed duduk did not convince. One example is out (single tones, then a bound lament), waiting for the verdict. No plugin, no panel, no PR yet.
- If yes: port breath.py to C++ after `dsp/flow.h` of HEILIGS-BLECHLE (the approved live player), then plugin from WUESTENWIND (SCALE), DAM switch, own panel.
- `dsp/duduk.h` is the old computed engine.
- Examples: ONE file at a time, say what is in it, single and bound tones, never an original recording.

## The recorded player
- Tones: `res/notes/<midi>S<n>.flac` (keys 60 62 64-67 69 70, credit in the README must stay). To run: decode to wav, folder in `DUDUK_REF`; `room_c.cpp` needs HEILIGS-BLECHLE next to it (paths inside are the workspace's). `ref2.py` = note by note, `cmp.py` = tone over air.
- Measured on two private references of the owner (never in the repo): bound notes lose only 1-4 dB of breath; tone changes 20-45 ms like a finger on a hole (the standard, asked for by the owner; check `trans.py`), leaps touch a tone between; vibrato 5.5 Hz, only in the second half, 28-40 cents; inside a held tone the overtones above 2 kHz open by 12-20 dB while the level stays; keys mostly 57-67, long tones, long phrases.
- Tone and air are taken apart (comb over 11 waves), else opening the overtones lifts the hiss.
- Not recorded: below 60 and above 70 (stretched so far), so no real LOW or BASS yet.

## Code
- `dsp/duduk.h`: WUESTENWIND's player with its own instrument: SLOPE (overtones grow 2-4 times as fast as the loudness, measured), closed tube, `endless` = the dam. DUDUK (F#3 up), LOW DUDUK (C#3), BASS DUDUK (F#2).
- `dsp/measured.inc` is written by tools: `dissect.py DIR X.pkl` -> `extract.py X.pkl ../dsp/measured.inc` -> `match.py X.pkl 5`. `dsp/maqam.h`: scales, the same file as in WUESTENWIND.
- `tools/build.sh`, `demo.py [1-5]` (to /tmp/duduk/).
- Source: release v1.0.0 of github.com/funtasiaaudio/Neveria-Duduk ("Duduk Natural", "Duduk Armenian (Recorded Extracts)", "Duduk Improvisation (Recorded Extracts)"; raw float PCM, planar stereo, 44.1 kHz behind every name).

## Learned
- Take the air only from the cleanest recording, the others measure their own hiss.
- Fast wandering of the overtones (13 Hz) blurs them; slow (2 Hz) with a little 8 Hz is what the real one looks like.
- The loop must not correct what cannot be heard (above 10.5 kHz): limits in extract.py.

## Open
- Feedback on round 1. Not measured: everything below F#3 and above A#4, so also the BASS and LOW DUDUK (scaled).
- Then: plugin from WUESTENWIND (processor, SCALE, test), a DAM switch (starts with the first note, holds ROOT, ends after the last), own panel in the family's look.
- Name checked only by a short web search.
