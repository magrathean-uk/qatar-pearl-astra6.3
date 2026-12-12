# Waterfront: film two location sound bed

Original offline environmental foley bed for the second film: ten uninterrupted shots through The Pearl, 60 s. Synthesised from scratch in portable C++20 (`tools/film/Waterfront.cpp`, one file, standard library only). No samples, downloads, speech, music or engine. The car engine for shots 2 and 4, the final mix and mastering are the lead's.

## Reproduce
```
c++ -std=c++20 -O2 -ffp-contract=off tools/film/Waterfront.cpp -o pearl-waterfront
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
| 6-10.5 | bridge gate (engine: lead) | about 4 LU under its neighbours: lighter wind, water below, flagpole halyard tinks, distant traffic |
| 10.5-16 | aerial past the entrance mosque | wind, distant traffic passes and city hum, palms |
| 16-22 | tracking the LC300 (engine: lead) | about 4 LU under its neighbours; low end below 220 Hz cleared in the town bed; air rush and palms passing on the right rise with speed |
| 22-30 | Qanat at water level | dense laps and bubbles, more reflection; 25 to 29.3 s under the bridge: wind sheltered, early reflections at 17 to 33 ms and one slight deck resonance at 63/66.5 Hz, a car crossing overhead at 27.05 s |
| 30-35 | shop fronts and cafe | a close walker crossing left to right, a further one the other way, cups and glasses, a chair at 32.45 s, far voices, town |
| 35-41 | Marsa Malaz beach drone | small shore breaks every 5.4 to 7.6 s with wash fizz, a call and reply at 37.1 and 38.3 s, palms |
| 41-46.5 | moored marina yachts | hull slaps, lapping, rope creaks, fender rubs, halyard tinks, one far gull at 43.6 s |
| 46.5-52 | Venetian quay at low light | gentle canal laps, cafe clinks, a walker on the quay, a far chair, voices |
| 52-60 | rising 90 to 146 m at sunset | wind rising and brightening with height, marina detail thinning, a call and reply at 54.7 and 56 s, fade to digital silence over the last 1.4 s |

## Measured (12 Dec 2026, Hostman Linux lane and Mac, identical bytes)
- Integrated -24.0 LUFS (ffmpeg ebur128 agrees), LRA 5.2 LU, true peak -5.9 dBFS, sample peak -5.87 dBFS, ceiling never engaged, DC 0.
- L/R RMS -25.51 / -25.56 dB, correlation 0.30 (wide, not mono, not out of phase).
- Largest 100 ms step of 400 ms momentary loudness: 4.3 dB (a hull slap at 41 s); no breathing.
- High-frequency tone check (8192-point frames, 4 to 16 kHz, peak against local median): worst 24 dB, 4 of 343 frames over 20 dB, all single cafe clinks; no sustained tone or whistle.
- Per shot (LUFS): 1 -22.8, 2 -27.4, 3 -23.5, 4 -27.3, 5 -23.2, 6 -25.6, 7 -22.3, 8 -23.1, 9 -25.4, 10 -23.4.
- PCM hash `e6436a7446721c85` on both hosts.

## Caveats
- Synthesised, tuned by measurement and spectrogram, not by ear on monitors; the lead should listen before locking the mix. Gull calls are the riskiest element; they are in the life stem and can be ducked or dropped.
- The far voices are formant-shaped noise and buzz, unintelligible by construction; they are in the town stem if the lead wants none.
- Determinism across hosts relies on `-ffp-contract=off` and on the platform maths library; a different libm may change low bits (the hash would then differ, the levels not).
- Shot timing is fixed in the source (`CUTS`, `SHOT`); a re-edit means changing those arrays and re-rendering.
