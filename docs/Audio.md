# Cabin audio: Land Cruiser 300

Original real-time synthesis of what the driver hears inside a closed Land Cruiser 300 (3.5 L twin turbo V6, 10 speed automatic) on The Pearl. No samples or downloaded assets. Source: `src/AppAudio.hpp` (portable C++23, header only). Check: `tests/check-sound.sh` (`tests/SoundTest.cpp`, builds with `src/Motion.cpp` and `src/Map.cpp`).

## Data flow
- `SoundScene` (simulation thread) is built once from the map: every `highway` way split into segments on a 40 m grid with its mapped surface, width and bridge flag. `update(motion)` runs once per 120 Hz simulation step and returns an `audio::State`: rpm, accelerator after the pedal filter, speed, gear, surface, deck, span overhead and ceiling height, deck joint count, collision count and closing speed, and up to three traffic voices.
- `SoundParameters` passes the latest State to the audio callback through relaxed atomics (`store`, `snapshot`). No locks or allocation.
- `audio::Generator::render(state, left, right, n)` makes 48 kHz stereo float. Controls update every 32 samples at absolute sample positions, so output depends only on the State sequence, never on callback size (tested: one 96000 frame call equals calls of 471, 512, 1, 37 and 4096 frames).
- Live: `AVAudioSourceNode` calls `render` with one snapshot per callback (mono fallback if the format ever arrives with one buffer). Offline WAV: one simulation step, then exactly 400 samples from that step's State, so audio and video stay in step and the file is deterministic.
- The legacy `sample(speed, throttle, surface, passing, pitch, pan, l, r)` call still works (tools/native-test.sh uses it).

## Model
- Engine: crank cycle phase (two revolutions) driven by Motion's rpm, glided over 45 ms so shifts and kickdowns never jump in pitch. Harmonics of the cycle by Chebyshev recurrence: third engine order (V6 firing) dominant, 1.5 order bank imbalance, 0.5/1/2 orders, sixth and ninth with load. Each harmonic passes a second order cabin transmission corner (150 to 500 Hz, rising with load and rpm), and below 28 Hz is cut. Six firing pulses per cycle with per-cylinder amplitude variation drive low-passed combustion noise and intake roar. Turbo: boost builds above ~1300 rpm with load (spool .6 s, bleed .25 s), heard only as faint band noise near 3 to 4 kHz, plus a short bypass breath on a sharp lift. No steady tone above the engine orders, so no whine.
- Shift: a gear change gives a 140 ms torque dip (35 % of load), the rpm glide does the rest. Overrun (closed throttle above 1100 rpm while moving) drops level 30 % and darkens the upper orders.
- Rolling: road rumble (band near 95 Hz) and tyre roar (band 380 Hz + 9 Hz per m/s), partly correlated left and right for width. Level grows as speed^1.35. Paving stones: a jittered train of block joint impacts every 21 cm modulating the roar, plus more rumble. Concrete and loose ground have their own weights; leaving the mapped carriageway reads as kerb or verge. Random road imperfections give soft body thumps about every 2 to 10 m.
- Bridge decks (mapped `bridge` ways where the car is above .8 m): a hollow 82 Hz deck resonance and expansion joints at both ends and every 30 m. Each joint is two thumps, front axle then rear axle one wheelbase (2.85 m) later.
- Spans overhead: Motion's own deck heights, queried at the level 7 m above the car. A span 3 to 14 m up gives one darker reflection per ear at 2 x ceiling / 343 s (about 30 ms under a 5 m deck) of the road, thump and traffic sound, plus 25 % more rolling noise. Nothing else (walls, buildings) is treated as a reflector; those are not reliable in the scene data.
- Wind: A-pillar and mirror noise (band 600 Hz + 18 Hz per m/s) and a faint hiss above 3 kHz, level speed^2.3, slow random gusts. Negligible below 50 km/h.
- Traffic: up to three cars within 70 m, kept in stable slots while they live; a car must be more than twice as loud to take a slot, and a slot fades out before changing hands. Each car is tyre band noise plus a low hum, Doppler shifted from the closing speed, equal-power panned by azimuth, with up to .62 ms interaural delay, darker far ear and rear shading.
- Collision: Motion's hit count and closing speed give a body thud and a short crunch.
- Output: DC blocker, master +6 dB, soft knee above -4.4 dBFS and a -1 dBFS ceiling. 250 ms fade in from silence. The engine never stops in the simulation, so idle is always faintly present (`State.running` fades it if a future engine-off is added).

## Measured (tests/check-sound.sh, 12 Dec 2026, Mac host)
Ungated BS.1770 loudness, 50 ms windows 25 ms apart for the largest level step. Steady figures skip the first .5 s.

| scenario | peak dBFS | LUFS | largest step dB |
|---|---|---|---|
| idle 750 rpm | -31.1 | -41.6 | 0.86 |
| 50 km/h, 1300 rpm, 6th | -22.2 | -31.8 | 1.34 |
| 120 km/h, 1650 rpm, 10th | -13.4 | -21.8 | 0.76 |
| full load 4500 rpm, 2nd | -7.3 | -16.8 | 0.76 |
| upshift 3rd to 4th, 3200 to 2300 rpm at 80 % load | -12.7 | -22.2 | 1.92 |
| 50 km/h under a 5.5 m deck | -21.4 | -30.9 | 1.50 |
| 12 m/s impact at 30 km/h | -15.9 | -31.3 | 3.18 |
| Motion: full throttle from rest 14 s, lift 6 s, brake 4 s (top 116 km/h, 6th) | -5.8 | -19.7 | 2.11 |
| Motion on the shipped map: 45 s hands-free from the Qanat start over the Street 201 bridge, traffic | -17.0 | -31.6 | 1.66 |

- Engine pitch: firing order 45, 75 and 150 Hz at 900, 1500 and 3000 rpm stands 33 to 39 dB above its neighbours; after a shift it settles on the new rpm.
- Lift off at 3500 rpm: overrun 10 dB below drive, no step above 2.4 dB.
- Rolling at 30 km/h (road bus): asphalt -48.4 dB, roughness .22; paving stones -45.8 dB, roughness .55 (std/mean of the 2.5 ms envelope).
- Wind: 20 km/h -70.7 dB, 50 km/h -51.3 dB, 120 km/h -32.3 dB.
- Deck joint at 72 km/h: two thumps 142 ms apart (2.85 m / 20 m/s = 142.5 ms), second .6 dB weaker.
- Traffic: car at the right 20 dB louder in the right channel; an approaching car 31 % more zero crossings than a receding one; slot handover step 1.0 dB.
- Reflections: silent on open road, -47.5 dB under a 5.5 m deck at 50 km/h.
- Physical: synthetic underpass detected with a 5.1 m ceiling and open sky away from it; synthetic 600 m bridge 33 s on deck, 18 joints; the shipped map drive 4.3 s on the Street 201 deck with 3 joints.
- Cost: about 0.45 % of one core on the Mac, 1.1 % on the Linux lane, for 60 s with every bus and three cars. SoundScene update per step is a 3 x 3 cell grid lookup, one Motion height query and one pass over traffic.
- Native offline capture (30 s tour at 10 fps): -37.5 LUFS, true peak -24 dBFS before the +6 dB master; the 45 s map drive in the test is -31.6 LUFS integrated, LRA 3.9 LU, true peak -16.9 dBFS after it.

## Caveats
- Levels are tuned for comfort in a game, not calibrated to measured LC300 cabin SPL; the range from idle to 120 km/h is about 20 LU (a real cabin spans about 25 dB). The reference videos were not used as a listening guide (no isolated cabin recording among them).
- Traffic cars carry no rpm, so their hum is a speed-based guess.
- Joints at decks every 30 m are generic, not surveyed.
- Live audio reads the newest State per callback (about 10 ms of latency at 512 frames); the offline WAV is exact per step.
