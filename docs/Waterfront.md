# Waterfront: film two location sound bed

Original offline environmental foley bed for the second film: ten uninterrupted shots through The Pearl, 60 s. Synthesised from scratch in portable C++20 (`tools/film/Waterfront.cpp`, one file, standard library only). No samples, downloads, speech, music or engine. The car engine for shots 2 and 4, the final mix and mastering are the lead's.

## Reproduce
```
c++ -std=c++23 -O2 -ffp-contract=off tools/film/Waterfront.cpp -o pearl-waterfront
./pearl-waterfront soundtrack.wav --stems stems      # about 3 s on one core
```
- Output: 48 kHz stereo 24-bit PCM WAV, exactly 2,880,000 samples per channel (`--bits 16` for 16-bit).
- `--stems DIR` also writes `waterfront-air.wav`, `waterfront-water.wav`, `waterfront-life.wav`, `waterfront-town.wav` at the same gain; they sum to the master (the master only adds a soft -3 dBFS ceiling, which does not engage).
- `--target LUFS` changes the integrated loudness (default -24), `--seed N` gives another realisation of the random events, `--verbose` adds per-stem, per-shot loudness and the tonal-frame times.
- Prints a report: integrated loudness, peak, L/R RMS, correlation, largest 100 ms step of momentary loudness, a high-frequency tone check, per-shot loudness and an FNV-1a hash of the PCM.
- Check: `tests/check-waterfront.sh` (builds, renders twice and compares bytes, checks header and size, stems, loudness, peak, stereo, smoothness, fade and that shots 2 and 4 sit lower). `WATERFRONT_OUT=dir` keeps the files.

## Stems
| stem | contents |
|---|---|
| air | gusting wind (rumble, body, whoosh, faint hiss), palm and leaf rustle driven by the gusts, air rush and passing palms beside the LC300 |
| water | open lagoon wash with small-wave sparkle, wavelets lapping walls and hulls (shaped noise, slosh, Minnaert bubbles), bubble trickle, hull slaps with panel modes, the Marsa Malaz shore break, the Qanat bridge soffit reflections and deck resonance |
| life | distant gull calls and replies, soft footsteps on paving, cafe cups, saucers, glasses and spoons, a chair shifted on stone, mooring line creaks and fender rubs, halyard tinks on masts and the gate flagpole |
| town | distant city hum, distant cars with a slight Doppler sweep, a car crossing the Qanat bridge overhead (two deck-joint thumps), far-off unintelligible voices near the cafe and quay |

## Timeline
Each cut is a raised-cosine crossfade of 1 to 1.4 s, offset for J and L cuts; every layer's level is a blend of per-shot values, and discrete events take their level when they start and ring out naturally, so nothing chops.

| s | shot | bed |
|---|---|---|
| 0-6 | lagoon at first light, flying in | wide lagoon wash, intermittent gusts, a gull call at 2.2 s and a softer reply from the other side at 3.5 s, faint town |
| 6-11 | bridge gate (engine: lead) | 6 to 8 LU below adjoining shots, lighter wind, water below, flagpole halyard tinks, distant traffic |
| 11-16 | aerial past the entrance mosque | wind, distant traffic passes and city hum, palms |
| 16-22 | tracking the LC300 (engine: lead) | about 10 LU below adjoining shots, low end below 220 Hz cleared in the town bed; air rush and palms passing on the right rise with speed |
| 22-30 | Qanat at water level | dense laps and bubbles, more reflection; 25 to 29.3 s under the bridge: wind sheltered, early reflections at 17 to 33 ms and one slight deck resonance at 63/66.5 Hz, a car crossing overhead at 27.05 s |
| 30-35 | shop fronts and cafe | a close walker crossing left to right, a further one the other way, cups and glasses, a chair at 32.45 s, far voices, town |
| 35-41 | Marsa Malaz beach drone | small shore breaks every 5.4 to 7.6 s with wash fizz, a call and reply at 37.1 and 38.3 s, palms |
| 41-47 | moored marina yachts | hull slaps, lapping, rope creaks, fender rubs, halyard tinks, one far gull at 43.6 s |
| 47-52 | Venetian quay at low light | gentle canal laps, cafe clinks, a walker on the quay, a far chair, voices |
| 52-60 | rising 90 to 146 m at sunset | wind rising and brightening with height, marina detail thinning, a call and reply at 54.7 and 56 s, fade to digital silence over the last 1.4 s |


## Hostman measurement, 12 December 2026

The soundtrack leaves space below the two live engine recordings. A second pass softened the tableware and foliage and moved the shore sounds to the final cuts.

- Integrated loudness of -24.0 LUFS, loudness range 8.8 LU, true peak -6.6 dBFS. FFmpeg measured the stereo master before the engine tracks were added.
- Channel RMS -24.87 and -25.13 dB, correlation 0.306.
- Largest momentary change measured 1.79 dB at 16.3 s. None of the 343 high frequency windows exceeded the 20 dB limit.
- The ten shots measured -24.2, -30.2, -22.5, -32.5, -22.8, -25.0, -23.7, -23.2, -24.6 and -22.1 LUFS.
- With contraction disabled the two renders produced the same PCM, FNV-1a `3f4aeda47c48bc1c`. Different host maths libraries can change the lowest bits.

Voices are synthetic and carry no words. The gull calls and tableware are in the life stem. Change CUTS and SHOT in the source if the edit changes.
