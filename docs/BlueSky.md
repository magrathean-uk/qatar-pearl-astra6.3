# Blue sky

Press B in bright daylight for a cloudless Gulf sky. The standard sky is the default at every start.

## Use

- Mac keyboard: **B** (key code 11) toggles it. One toggle per fresh press,
  repeats ignored, Command-B is not a game key, same rules as H. No gamepad
  binding.
- Command line: `--blue-sky` in interactive, `--shot`, `--video`,
  `--benchmark` and `--shots` runs. A manifest line inherits it from the
  command line or sets it for itself; a later line without it (and without a
  command-line `--blue-sky`) starts on the normal sky.
- B is remembered through H, N, L, Delete and Shift-Delete. It shows only on a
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

The [Pearl Boulevard survey](BoulevardDrive.md) compares the standard sky and the optional clear sky against [the recorded drive](https://www.youtube.com/watch?v=waqy2Q2jYVs&t=1316s). Both native runs use the same 25 viewpoints with `--sun -.697 .585 .421`. In 297 sky regions, mean absolute RGB error fell from 34.68 to 11.67 on a 0–255 scale. Twelve of those views helped select the final shader. The result applies to this clear daytime recording.

A separate native check paired five views per condition with the option on and off. In bright daylight all five changed. At night, in haze and at low sun, all 15 pairs matched pixel for pixel. The full gate also passed the keyboard checks on the integrated Mac build.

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
  preset and Shift-Delete; `--blue-sky` runs start blue and the next run without
  it resets.
