# Blue sky

Optional cloudless, hazeless Gulf daylight sky. Off by default; every normal
view, start and default is unchanged.

## Use

- Mac keyboard: **B** (key code 11) toggles it. One toggle per fresh press,
  repeats ignored, Command-B is not a game key, same rules as H. No gamepad
  binding.
- Command line: `--blue-sky` in interactive, `--shot`, `--video`,
  `--benchmark` and `--shots` runs. A manifest line inherits it from the
  command line or sets it for itself; a later line without it (and without a
  command-line `--blue-sky`) starts on the normal sky.
- B is remembered through H, N, L and the Delete restart. It shows only on a
  clear day: marine haze (H) hides it, night (N) hides it, and the low L
  presets hide it through the existing clear-day gate
  (`smoothstep(.19, .36, sun.y)`). The sun, haze and night stay independent;
  there is no sun override.

## Implementation

- `Frame.blueSky` (src/Pearl.hpp) -> `ViewData.pad0` bit 12 (src/Renderer.mm,
  only with the image sky loaded). A change of the setting drops temporal
  history, as haze and night do, so no frame blends the two skies.
- src/BlueSky.metal.h holds the measured patch; src/Pearl.metal calls it once
  in `sceneSky`, after the marine rolloff and before scattering. Its weight
  is `clearDay` when the bit is set, else zero. Sky, windows, water, mirrors
  (rear views copy pad0) and road reflections all read the same `sceneSky`.
  The procedural fallback sky returns before it. Rough reflections that read
  `imageSky` directly and diffuse sky light are unchanged, exactly as in the
  measured variant.
- No textures, no CPU updates, no new resources.

## Source and measurement

The patch is the lead's "breeze" variant
(`lowbeam19/blueFlight22/{basis,breeze}.metal`): breeze is basis plus this
single `sceneSky` block, and basis `sceneSky` is byte-identical to the live
one without it, so only that block was taken; the newer night glass and lagoon
work is untouched. Fitted against levelled boulevardRoll22 survey frames
(`Q_8004.jpg`, `Q_8184.jpg` and others), drive #23 in 25 views: at
`--sun -.697 .585 .421`, 12 held-out frames, 143 altitude regions, sky RGB
mean absolute error 35.05 -> 11.00 (of 255). Those figures are the lead's
measurement and were not re-run here.

## Checks

- `tests/check-bluesky.sh` (lane test, Linux): `--blue-sky` parsing in every
  mode, manifest inheritance and no leakage between lines
  (tests/CameraTrackTest.cpp), `Frame.blueSky` default off, and the wiring
  (one bit, one call before scattering, bit 12 unused elsewhere).
- `tests/native-bluesky.sh` (lane native-test, Mac,
  `hostload run --pool xcode`): a GPU probe compares the live `sceneSky` with
  breeze's own `sceneSky` (embedded verbatim, so a source-only archive runs
  it) on the real sky and golden textures over 60 000 random rays, sun
  bearings, sun altitudes and roughness values: identical with B, identical
  to the normal sky without B. Bit-for-bit isolation under haze, at night,
  for a sun below the gate and for the fallback sky. The production Renderer
  then shows a bluer sky and water reflection with B, identical frames under
  H, N, the L dawn preset and without sky resources, and an off-on-off-on
  toggle that matches fresh renders exactly (fails if the history reset is
  removed).
- tests/native-driverinput.mm (full gate): B toggles once, ignores repeats and
  Command-B, keeps haze, night, sun, camera and drive, survives H, N, every L
  preset and Delete; `--blue-sky` runs start blue and the next run without
  it resets.
