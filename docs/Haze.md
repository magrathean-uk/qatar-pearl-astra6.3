# Marine haze

Optional lighting mode for the soft pearl-coloured haze seen along Street 201
on still, humid Gulf mornings. It applies to the whole city, not to one street
or camera. Default and base light stay the clear sky.

## Switching it on
- Interactive: `H` toggles haze on and off. No HUD, no window. It is
  independent of the `L` sun cycle (clear morning, low dawn, late afternoon),
  so all six combinations are reachable. `Command-H` is never a game key. The
  drive, camera and sun slot carry on; only the temporal history is cleared.
- Command line: `--haze` starts the live app, a still (`--shot`), a manifest
  (`--shots`), a benchmark or a film (`--video`, `--track`) with haze on.
- Manifest lines inherit `--haze` from the command line, and a line may add
  `--haze` itself, so a paired clear/haze set is one manifest:

      clear.png --eye X Y Z YAW PITCH
      opale.png --eye X Y Z YAW PITCH --haze

## Interface
`Frame.haze` (src/Pearl.hpp, frozen) is copied by the renderer into
`ViewData.pad0` bit 9 (`hazeFlag` in src/Renderer.mm, `pearlHazeFlag` in
src/Haze.metal.h). Bits 0 to 8 keep their meaning. Rear-view mirror views copy
`pad0` and so see the same air. A change of `Frame.haze` between frames resets
TAA and the shutter history, the same as a camera cut, without touching the
camera or simulation.

## What it does
Every haze term sits in a `dust>0` branch on a uniform flag: with haze off the
shaders run the unchanged clear path, at no extra cost and with the same image,
including low sun and twilight.

Dust density is .69 in daylight (the value fitted in the paired trial,
builds/rc12mac/dust15 clear against opale, checked on Q_0882) and falls to
about half under a low sun.

- Sky (`sceneSky`, so also the horizon rim, water and glass reflections,
  the waterfront mirror pass and the rear-view sky): a pearl veil
  (2.05, 1.96, 1.78) replaces most of the clear blue, slightly darker
  overhead; the forward-scattering glow is reduced by 79 % of the dust. Under
  a low sun the veil takes the warm horizon colour, and the photographed
  golden deck is partly desaturated towards a warm grey, a soft dusk rather
  than a clear one.
- Direct sun is warmed and dimmed (.78, .71, .655 at full dust); sky fill is
  raised (1.42, 1.388, 1.255), so shadows are softer but still fall off from
  the same shadow maps.
- Aerial perspective: optical depth x(1 + 1.15 dust) and path radiance pulled
  towards pearl air (.703, .666, .58), in the main pass, the water mirror pass,
  traced and probe reflections and the rear-view mirrors.
- Materials under diffuse light: foliage and turf lose clear-sky saturation
  (softer deep foliage), paint is slightly paler, asphalt keeps less sun.
- Cabin (Interior, Cloth, Tyre), signs and lamps take the light change as
  luminance only, never a hue shift, so the dashboard and legible artwork keep
  their colours. Walls are not recoloured; they only receive the same light.
- No textures, LUTs, overlays or exported-movie grading. Water keeps its
  sheltered-canal response; only the shared light and air change.

## Checks
- tests/check-capture.cpp: `--haze` parses, defaults off, manifest lines
  inherit it or set it per line.
- tests/native-driverinput.mm: `H` toggles once (repeat ignored),
  `Command-H` does nothing, `L` keeps haze, drive, camera and sun slot are
  untouched, and `Frame.haze` follows.
