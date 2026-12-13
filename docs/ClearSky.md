# Clear-day cirrus wisps

Daytime sky treatment fitted to the real Qanat drive (survey/qanat-sun17,
frames Q_4074 and Q_4105). Selected trial: skyFit20, after 23 fits.
Code: `src/ClearSky.metal.h`, called from `sceneSky` in `src/Pearl.metal`
immediately before the sun scattering term. Probe: `tests/native-clearsky.sh`.

## What it does

The golden layer (CC0 Citrus Orchard HDR, `assets/sky/twilight.rgb9e5`, see
GoldenHour.md) is already bound whenever the image sky is. On a clear day it
is read only through its red/blue ratio. Thin warm-lit wisps stand above the
blue sky; the photographed sun, flare and overall lighting cancel in the ratio,
so the procedural physical sun stays the only sun. The ratio becomes a wisp
cover (0..1) that lifts a darkened clear sky:

    wispSky = skyL * (0.439, 0.564, 0.521) + cover * (0.548, 0.792, 0.795)
    skyL    = mix(skyL, wispSky, clearDay * smoothstep(.026, .227, alt) * (1 - smoothstep(.19, .38, rough)))

Panorama mapping: longitude follows the frame sun plus a fitted 0.906 rad yaw
(folded into `pearlClearSkyLonOffset`), altitude is equal-angle (no
golden-hour warp). Cover = smoothstep(.42+.15 lobe, 1.01+.21 lobe, ratio)^1.4,
lobe = cos(sun angle)^7. One texture tap at explicit LOD 0.4 + 11 rough.

## Measured effect (skyFit20 vs sunControl17)

Fixed common sky pixels, 15 views: median absolute difference of per-view
median brightness 7.9 -> 4.0 levels; median signed R,G,B bias +12,+6,+14 ->
+3,+3,0. Stills: builds/rc16bmac/skyFit20/q4074.png vs sunControl17/q4074.png.

## Scope and fallback

- Only when the golden flag is set (image sky plus a valid golden layer) and
  `clearDay > 0` (no marine dust, sun.y above .19). Without the layer,
  with `PEARL_GOLDEN=0`, with dust, below sun.y .19, below 1.5 degrees
  altitude or at roughness .38 and above, the sky is bit-identical to before.
- Golden hour overlap: sun.y .19 to .325 carries both the ramping wisps and the
  fading photographed deck, as in the fitted trial.
- Haze and horizon taps (rough .6) are untouched; low-angle sky and the
  horizon band keep their existing values.

## Clean-up against the prototype

- Zero warp term, `pow(..,1)`, `*1.0` and `fract` removed (repeat address
  mode wraps longitude; the seam filters across).
- Zenith: the prototype sampled the top row by azimuth, so the zenith value
  depended on view direction (spread 0.047 radiance at 89.97 degrees). The
  ratio now eases to the measured rows 0-8 mean (0.645) between 82 and 89
  degrees: one value from every azimuth (spread 4e-5).
- Gate is the continuous weight itself, so no hard edge in roughness or
  altitude; explicit LOD means no derivatives (safe in divergent flow, no
  camera-dependent shimmer). Texture taps: one, as in the trial.

## Probe results (Mac, `bash tests/native-clearsky.sh`)

- Matches skyFit20 below 81.9 degrees: 40000 random cases, max |diff| 1.3e-3
  (bilinear sub-texel rounding), mean wisp change 0.21.
- Zenith spread over 360 azimuths: 4.4e-5 (prototype 4.7e-2).
- Pole band steps 0.050 vs ordinary wisp texture steps 0.213 per 0.064 degrees.
- Longitude seam step 2.3e-3, same as an ordinary step elsewhere.
- Roughness/altitude sweeps: no step beyond the prototype's, 8e-4 at the cut-offs;
  zero weight returns the input exactly.
- Ghost of the photographed sun (azimuth sun + 0.906, altitude 7.5 degrees):
  cover contrast vs 3 degree ring +0.005 (mirror) and 0.000 (rough .3), below
  the median of ordinary wisps (0.057, 0.032).
