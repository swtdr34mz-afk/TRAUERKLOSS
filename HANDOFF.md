# HANDOFF - TRAUERKLOSS (duduk, all computed, no samples)

## State (23.12.2026)
- PARKED after listening round 1: does not convince yet. Winds and strings come first. Before going on, ask what was missing.
- Sound core only, listening round 1 is out (5 examples, no. 5 = real / ours in turn). No plugin, no panel, no PR yet.
- Second of three: WUESTENWIND (ney, has plugin + panel + SCALE), TRAUERKLOSS, then ZUPFKUCHEN (oud).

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
