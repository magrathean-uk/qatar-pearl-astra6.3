# Day materials (tone17e)

Clear-day material response in deferred lighting, from the selected native Metal
prototype tone17e. Code: `src/DayMaterials.metal.h` (`pearlDayMaterials`), called
once in `lighting` in `src/Pearl.metal` right after the baked recess shelter and
before `light = albedo*(indirect+direct*(1-f0))`. Test: `tests/native-daymaterials.sh`
(lane native-test, Mac).

## What it does

Two weights, both reduced by dust and a low sun:

- `midday = smoothstep(.315, .725, sun.y) * (1 - dust)`
- `clear = (1 - lowSun) * (1 - dust)`, with the shader's existing `lowSun`

| Material | Change at a clear midday (sun.y >= .725, no dust) |
|---|---|
| Leaves | albedo 39.5% towards its luma, then x(1.23, 1.12, 1.38); direct x2.49 (1.06 midday, 1.21 clear); lit wrap `shadow*(.35+.65|n.l|)*(.968, .998, .405)` added to direct; indirect x0.93 plus a cool floor (.044, .041, .056) |
| Asphalt, upward (n.y > .6) | albedo x(1.154, 1.201, 1.164) (weight `mix(clear, midday, .45)`); direct x1.279; indirect x0.965 |
| Stucco, Stone, Concrete | direct x1.14; indirect x0.753 |
| Pavers | albedo 51% towards its luma |

Everything else (grass, bark, water, glass, paint, cabin, signs, lamps, sand,
tile, wood, road marks, asphalt walls and kerb faces) is untouched. `direct` also
feeds the specular term, so leaf and asphalt glints rise with the diffuse, as in
the prototype. No textures, buffers, uniforms or CPU work were added.

Clean-up against the prototype text: the final leaf multiply by white is gone, the
two leaf blocks are one branch, the two leaf direct factors are one product,
float literals are uniform. Results match the prototype to 1.7e-7 relative over
60,000 GPU cases (float rounding only).

## Exactness and fallback

When both weights are zero the helper returns before touching anything. That
covers dust 1 (any sun) and lowSun 1 (sun.y <= .04, where midday is also 0). The
test checks bitwise passthrough on 43,534 cases including every non-target
material. Night output is unchanged because `lighting` returns before the call.

Haze and golden hour are not passthrough. Real dust (`pearlHazeDust`) stops at
.69 and falls to about .4 under a low sun, and no sun preset reaches .04. The
approved haze and low-sun looks include this share of the response:

| Sun preset (`L`) | sun.y | midday, clear | clear, clear | midday, haze | clear, haze |
|---|---|---|---|---|---|
| 0 clear morning | .415 | .150 | 1 | .047 | .310 |
| 1 low dawn | .137 | 0 | .259 | 0 | .144 |
| 2 late afternoon | .110 | 0 | .148 | 0 | .088 |
| 3 Boulevard afternoon | .446 | .242 | 1 | .075 | .310 |

In haze at the default sun, for example, direct light on asphalt rises by 8.6%
instead of 27.9%. Changing any gain therefore also moves the haze and low-sun
pictures, so compare those when tuning. The test holds these eight pairs of
weights with the shader's own dust.
The fallback sky (no image sky, `pad0&1` unset) needs nothing new: the weights
read only sun height and dust, so it gets the same material response.

Partial dust scales both weights linearly to zero; the weights are continuous in
sun height (largest step 0.17% per 0.0005 of sun.y in the test).

## Measured effect (15 paired Qanat shots)

Survey: `/Volumes/4TB/dev/assets/the-pearl-qatar/survey/qanat-sun17`. Tables:
`builds/rc16bmac/tonemeasure2r17.txt` (tone17e) and `sunLightStats17.txt`
(sunControl17). Columns: Y median bias, Y absolute median, IQR bias, R, G, B, in
8-bit sRGB levels, render minus photo.

| Class | sunControl17 | tone17e |
|---|---|---|
| sky | +7.9 / 7.9 / -10.2 | +2.4 / 4.0 / -7.3 (skyFit20 sky, unchanged here) |
| building | +8.2 / 16.3 / -13.0 | +0.6 / 15.4 / -4.8 |
| vegetation | -12.4 / 12.4 / -21.4 | -4.1 / 11.0 / -7.6 |
| road | -13.7 / 13.7 / -5.3 | +1.9 / 7.7 / -2.0 |
| sidewalk | +1.4 / 7.0 / -2.4 | +2.7 / 6.8 / -4.0 |

sunControl17 is the pre-tone material state; treating it as the baseline for the
non-sky rows is an inference from the tables (its sky row differs because that
run predates skyFit20; the skyFit20 15-pair table records only the sky). tone17e
was selected from eight calibrations (tone17a-h); 17f/17g/17h trade a smaller
vegetation bias for a larger building or road error.

Same camera, Q_4074: photo `survey/qanat-sun17/frames/Q_4074.jpg`, before
`builds/rc16bmac/skyFit20/q4074.png`, after `builds/rc16bmac/tone17e/q4074.png`.
Visible change: lighter, cooler, less saturated sunlit crowns with readable
sunlit/shade structure, a lighter grey carriageway, slightly harder facade light.

## Canopy against shade (test fixture, sun.y .9)

Representative leaf albedo (.22, .34, .12), shader-shaped solar at n.l .7:

| Leaf diffuse luma | before | after |
|---|---|---|
| sunlit | 0.706 | 1.987 |
| canopy shade (shadow 0, open sky) | 0.160 | 0.203 |
| deep interior (low sky) | 0.052 | 0.091 |
| lit / shade | 4.4 | 9.8 |

So the change widens the lit-to-shade separation rather than washing the canopy
out; the deep interior rises about 75% from a very low base but stays below canopy
shade and under a tenth of sunlit leaves. Shaded bark and turf are untouched, so
dark ground and trunks do not read as canopy.

## Limits

- Fitted on one district (Qanat) in clear late-morning to midday sun; other
  districts and shaded vegetation on its own were not separately measured.
- Vegetation is still about 4 levels dark in median; buildings keep a 15-level
  absolute median error (mostly facade colour, not this change).
- Sunlit leaves can exceed 1.0 diffuse before the tonemap; that is the prototype's
  intended highlight range, not clamped here.
- Hedges and topiary use the Leaves material and receive the same response. A
  sunlit hedge face (n.l .47) in the hedge fixture rises from 61.5 to 96.9 mean
  levels (textured), and in the untextured render its side and top both land
  near 140-155 levels, so 8-bit face/top separation is small there.

## Existing fixtures that assume the old tone

Not edited here (worker scope); the lead should retune them:

- `tests/native-recess.sh`: "sunlit wall lost more than the shaded wall" compares
  absolute 8-bit losses. At HEAD the margin was 0.02 levels (5.47 vs 5.45). With
  the plaster shade deepening the shaded wall loses 4.99 and the sunlit wall 5.02
  levels; in relative terms the shaded wall still loses more (4.6% vs 3.0%).
  Suggested check: `L.after/L.before < B.after/B.before`.
- `tests/native-hedge.sh`: `region()` separates face from top at green 140 in the
  untextured render; the paler midday hedge puts both above it ("hedge region not
  found"). Suggested: a lower-sun pose or split by screen row/normal instead of a
  green threshold.
- `tests/native-twilight.sh` already fails at HEAD (day sun y=.413 and y=.33
  identical with and without the golden layer); unrelated to this change.
