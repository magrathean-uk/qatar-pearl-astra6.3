# Clear-day marine sky tone rolloff

Clear daytime sky radiance reshaped by solar geometry and ray elevation, fitted
to the real Qanat (film 02) and Abraj (film 03) drives. Selected trial:
blueRim20g (lead prototype, proposal g). Code: `src/MarineSky.metal.h`, called
from `sceneSky` in `src/Pearl.metal` right after the clear-day cirrus wisps
(docs/ClearSky.md) and before the sun scattering term. Probe:
`tests/native-marinesky.sh`; the verbatim trial is kept as the fixture
`test/data/marinesky/blueRim20g.inc`.

## What it does

World-direction sky radiance, not a screen-space effect: every consumer of
`sceneSky` (background, horizon and haze taps, local and mirror reflections,
water) sees the same corrected sky. With `alt = max(0, ray.y)`,
`cosS = dot(ray, sun)`:

- facing = smoothstep(.18, .93, cosS); highSun = smoothstep(.45, .705, sun.y)
- Low band: a rim tone rising with elevation,
  `low = (.209,.344,.357) + (.056,.126,.24)(1 - e^(-28 alt)) + facing (.018,-.056,.075)`,
  keeping 0.359 of the image sky's contrast against the plain gradient it was
  built on (`base = (2.18,2.17,2.743) f + (.27,.47,.835)(1 - f)`, `f = e^(-11.8 alt)`,
  contrast clamped to .35..1.76).
- Upper band (from alt .131 to .244): the sky itself scaled by
  `mix((1.12,1.117,1.161), (.58,.512,1.2), facing)`, easing to
  `(.404,.521,.805)` away from a high sun between alt .327 and .501.
- Weight `clearDay * (1 - smoothstep(.39, .89, rough))`.

Clean-up against the trial: the duplicate `exp(-alt*11.8)` is hoisted, the
blend weight is the gate (`pearlMarineSkyWeight`), inputs are the ones sceneSky
already has (skyL, alt, cosS, sun.y, clearDay, rough). No texture taps, no
runtime knobs. Output is bit-identical to the trial on 60000 random cases over
every path.

## Measured effect (lead, rim20m.py)

Matched, eroded sky regions in up to 8 altitude bands, mean absolute display
brightness error against film (0..255) over valid view/band pairs, identical
cameras. Reports: `builds/scripts/altSamples20.txt` (before) and
`builds/scripts/blueRim20g.alt` (after); stills `builds/lowbeam19/bSky20` vs
`builds/lowbeam19/blueRim20g` (q4074, q4133, e3199, sky7, k1).

| Series | Views | Before | After |
|---|---|---|---|
| Qanat clear (film 02) | 15 | 20.20 | 7.09 |
| Abraj (film 03) | 9 | 22.29 | 13.35 |
| Haze studies (film 01, `--haze`) | 7 | 17.21 | 4.70 |

The haze row used `--haze` for the after run only, so it is not a paired
claim; it is separate information. All samples are fit evidence; no blind
validation is claimed.

## Scope and side effects

- Unchanged, bit for bit (probe): night, marine haze (any dust), procedural sky
  without the image layer, sun.y at or below .19 (dusk, golden hour, night),
  roughness .89 and above.
- Ramps in with `clearDay` over sun.y .19 to .36, so it overlaps the fading
  golden-hour deck there, as in the fitted trial.
- Does not need the golden layer: unlike the wisps it also runs with
  `PEARL_GOLDEN=0` as long as the image sky is bound.
- Clear-day haze and horizon taps change with it: the two fog colour taps at
  roughness .6 in Pearl.metal take weight 0.65, the
  roughness 0 horizon rim takes full weight. Mean max-channel radiance change
  on a clear day: 1.35 at mirror roughness, 0.87 at the .6 taps.
- Reflections at roughness below .89 see the corrected sky; above it they keep
  the old sky (smooth fade between .39 and .89).
- The scattering term and the sun disc are added after and are untouched.

## Probe results (Mac, `bash tests/native-marinesky.sh`)

- Trial match: 60000 of 60000 bit-identical (all flag paths, sun.y -.2..1,
  roughness 0, .6 and random).
- Passthrough groups above: all bit-identical (1656 to 11663 cases each).
- Helper alone on a smooth sky, over altitude, cosS, sun.y, weight and input
  radiance: the largest sample step halves exactly (ratio 0.50) when sampling
  doubles, so no seams.
- Real sky change (shipped minus baseline): halves across the horizon (0.50),
  over elevation (0.50), sun height (0.54) and random ray nudges (0.43). Over
  roughness, sun azimuth and along the .6 haze tap it stays well inside the
  baseline sky's own sample steps (texture filtering and the existing cirrus
  cut at roughness .35), e.g. 2.6e-2 against 6.2e-2.
