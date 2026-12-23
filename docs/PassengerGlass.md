# LC300 passenger glass

`PassengerGlass.metal.h` shades the eight clear openings in the detailed LC300
trim. The mesh remains opaque and writes normal glass depth. The cabin is an
analytic approximation for exterior views. Daylight through the opposite
windows is a gradient, so it cannot reproduce a particular building behind
the car. No second cockpit, transparent draw, texture or history is required.

## Hook-up

The lead's integration patch adds four lines to `Pearl.metal`.

1. Include `"PassengerGlass.metal.h"` directly after `struct Pixel`.
2. Call `passenger::encode(o,v,m,s);` immediately before the return in
   `scenePixel`, the shared vertex body, after projection, classification and jitter.
3. Place `if (i.mat==passenger::marked) passenger::decode(i,view);` first in
   both `material` and `rearMaterial`, before reading any interpolants.

Both fragments share the vertex function. The overhead, shadow and waterfront
passes have their own vertex functions and keep the original mesh colour.
The helper uses no new interpolants, buffer fields, bindings or material IDs
in the G-buffer. Only marked vertices carry the private tag between stages.
Decode restores `Glass` and eye-relative position before normal material
handling, including the existing reflection, roughness and temporal paths.
The existing coating response still depends on the resulting green channel.

## Geometry and occupancy

* The exact [glass ranges](LandCruiser.md#passenger-glass) are inclusive.
  U selects windscreen (1024–1025), sides (1026–1027) or backlight
  (1028–1029). V runs down from 0 to 1. All vertices of an opening belong
  to the same range. Neither UV is repacked. The cockpit's 2048-series
  Chrome tags, regular Glass and far mesh do not enter this path.
* The old vertex colour includes seat shadows fixed to the windscreen. Only
  on marked panes its three half components instead carry the actual local
  vertex position relative to a point near the cabin centre. Position carries
  the unnormalised eye-to-vertex vector projected onto each model column and
  divided by its squared length. Perspective interpolation followed by
  normalisation in the fragment preserves the ray through the curved opening
  under yaw, pitch, roll and scale. Glass has no projection jitter, so the
  pixel centre, view basis and reverse depth recover the world-space ray.
* The nose faces −Z. The driver's eye is near (−0.365, 1.635, 0.08) m.
  Front seat centres use the cockpit's ±0.365 m tracks. The exterior uses
  shorter seat setbacks and a lower mirror to fit the occupant and the
  outside shell's lower header. The far side and end planes enclose the
  glass bow. Intersections with the sloping aperture edges and B/C pillars
  determine where daylight enters. Rounded volumes approximate the seats,
  restraints, instrument hood, mirror and occupant. Coverage softens with
  projected pixel size. There is no ray marching.
* `RenderScene.hpp` supplies `tint.w = 0` for dynamic instances and 1 for
  static trim. With `Glass`, `scenePixel` maps these to `dynamicObject` 1
  and 2 respectively. Only class 1 gets a driver. Traffic stopped at a light
  stays occupied and `placeParked` stays empty. There is no speed input.
* The cabin fades towards the distant mesh colours before the default
  60 m traffic and 110 m parked switches, or earlier for tiny windows. These
  are visual reference distances. A custom vehicle LOD setting is invisible
  to the shader.

## Headless check

Run from the checkout on the Mac. Before integration, pass the lead's patch
as the single argument. After integration, omit that argument.

```sh
hostload run --pool xcode --wait 300 --strict --label pearl-glass-check -- \
  bash tests/native-passenger.sh "$BOLYKI_JOB_OUTDIR/integrate.diff"
```

The fixture builds a copy of the shader under `$CLEAN_DEV_BUILDS` and draws
one real LC300 mesh against the fallback sky. It changes only the instance
list between each parked and occupied pair. Seven-pixel-square samples follow
the projected driver in the angled views and check that no driver remains
at the corresponding point on the pane. Other checks cover headrests, the
mirror, privacy tint, rear occlusion, distance fall-off and an unmarked
control. The script prints the directory containing the PNG pairs.
