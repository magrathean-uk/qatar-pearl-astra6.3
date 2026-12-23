# Venezia sound

Original location sound for the silent 60 s Venezia film. No samples, music, narration or voices: everything outside the four driving clips is synthesised in `tools/film/VeneziaSound.cpp` (portable C++23, no dependencies).

## Use

```
bash tools/film/score-venezia.sh /absolute/path/to/shots [fps, default 30]
```

Writes `shots/venezia.wav` (48 kHz, 16-bit PCM stereo, exactly 2,880,000 frames) and `shots/venezia-report.txt`. The binary is built in a temporary directory under `$CLEAN_DEV_BUILDS` (or `$TMPDIR`) and removed. Nothing else in the shots directory is read or changed; the film is not muxed. `VENEZIA_STEMS=dir` also writes `venezia-ambience.wav` and `venezia-vehicles.wav` there.

Inputs: `slip-<fps>.wav`, `pass-<fps>.wav`, `nobili-<fps>.wav`, `disc-<fps>.wav` (48 kHz 16-bit PCM, mono or stereo, extra RIFF chunks allowed). Durations are fixed (8, 6, 9, 6 s) whatever the frame rate; a clip more than one video frame off, missing, or at another rate stops the run with exit 3. The static shots' capture audio (bay, watch, aft, runnel, alhambra) is never opened.

## Timeline

| s | shot | sound |
|---|---|---|
| 0-7 | bay | crane rising over the park pond: two jets left and right and a far one, each receding as the camera climbs, single heavier splashes, palms in gusts, distant town and passing cars, sparrows, a collared dove, a bulbul |
| 7-13 | watch | at the waterline: low rolling water close to the lens, small laps and bubbles, laps off the island edge ahead, traffic rising towards the road |
| 13-21 | slip | simulator cabin clip; outside air and town through closed glass underneath |
| 21-27 | pass | simulator clip heard from the kerb: the LC300 approaches from about 29 m to 8 m (level, air low-pass and a drift right follow the geometry); street, footsteps on paving, a cup on a saucer under the cafe awning |
| 27-36 | nobili | simulator cabin clip; under the stone footbridge (2.6-4.3 s into the clip) soffit reflections and a slight lift of the outside sound |
| 36-42 | disc | simulator clip heard from the crane about 21 m back (low-passed, bearing left at the end); garden air, leaves, sparrows, a dove |
| 42-48 | aft | marina: lapping, hull slaps, mooring lines working, rope knocks, halyard tinks, fender rub, one distant gull |
| 48-54 | runnel | low along the tiled channel: 14 arcing jets either side passing the moving camera (level and pan from geometry), shallow running water and bubbles, the dark fountain ahead growing, plaza life without voices |
| 54-60 | alhambra | low over the basin: the tiered fountain at about 9 m, its single splashes, four small basin jets close by, plaza footsteps, cups, a cart over paving joints, sparrows |

Driving clips start on the first sample of their shot (offsets 624000, 1008000, 1296000, 1728000). Their own half-second swell-in is lifted back to the settled level (at most +12 dB, gone by 0.6 s), and each ends on a short tail mirrored about its last sample (0.12 s, 0.3 s after disc) so car-to-car cuts have no gap. Ambience changes on equal-power crossfades around each cut with J and L offsets (0.16-0.45 s). The programme starts with 0.15 s of digital silence and fades in by 1.4 s; it fades out from 58.2 s and the last 0.15 s are digital silence.

## Levels

Each scene is built from layers; each layer is rendered alone, measured (BS.1770 gated over its shot) and set to a stated loudness relative to the scene, then the scene and each driving clip are set to their shot targets (ambience -24 to -21 LUFS on the static shots, -32 under the cabin, driving clips -22 to -19), all before one programme gain to -19 LUFS integrated. A soft ceiling starts at -4 dBFS and cannot pass -2.6 dBFS. Ambience is high-passed at 55 Hz so the clips carry the low end. Events are Poisson processes with their own seeds, so nothing repeats on a loop.

Pilot dry run (copy of the four film23Test WAVs, 30 fps): -19.0 LUFS integrated, sample peak -3.6 dBFS, ffmpeg true peak -3.6 dBFS, LRA 5.5 LU, largest momentary step 3.1 dB per 100 ms, shots -22.7 / -21.3 / -17.0 / -18.6 / -17.5 / -18.3 / -20.8 / -19.8 / -19.7 LUFS. Renders in about 2 s.

## Checks

`bash tests/check-veneziasound.sh` (Linux and Mac, no assets): builds with warnings as errors, makes synthetic simulator clips with a marker 2 s in (`tests/VeneziaSoundTest.cpp`), runs `score-venezia.sh`, and checks size and header, -20 to -18 LUFS, peak, head and tail silence, cut steps, stereo balance, that every marker lands within 1 ms of its shot offset, byte-identical re-render, that loud static-shot WAVs do not change a byte, a 24 fps set, and refusal of a missing clip or 44.1 kHz.

## Limits

The vehicle clips are the simulator's cabin mix; the exterior shots (pass, disc) get perspective from filtering and level, not a separate exterior engine model. Output is deterministic per platform; glibc and Apple libm may differ in the last bits, so hashes are not compared across platforms.
