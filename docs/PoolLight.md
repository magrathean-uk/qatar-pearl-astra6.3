# PoolLight: Beach Centrale pool water

Clear, shallow outdoor pool water for the Drive 23 Beach Centrale pool (ParkPool). Shader:
`src/PoolLight.metal.h`, hooked as the first statement of the `Water` case in the material pass of
`src/Pearl.metal`. Geometry is unchanged; only the water vertices' UVs change.

## Tag (UV contract)
ParkPool water vertices (Material Water, flat at y = .045) carry
`u = PEARL_POOLLIGHT_U (-20480) + depth` and `v = PEARL_POOLLIGHT_V (20480) + min(wall distance, 8)`,
metres. Depth is `Surface::depthAt` (shallow .45, deep 1.45, round pool 1.15), wall distance is the planar
distance to the water edge. Both interpolate smoothly across the 2 m grid. The window is far outside
world coordinates and every other UV tag (RoadIron 6144/-6144, EastBaskets V -24576, Hedge V -65536,
bronze 1784, cabin chrome 2048..2053). Only ParkPool writes it.

## Look
- Body: linear turquoise over a pale floor, shallow `(.34,.80,.86)` to deep `(.13,.55,.78)` by refracted
  path length, 20% of the surveyed vertex tint kept for the edge aqua. Blue >= green always; no green shift.
- Refraction: the view ray is refracted by the calm water normal (water::normal at .65 shelter: quieter
  low slopes) and walked to the floor, so ripples bend the tiles and the light web.
- Floor: .25 m mosaic grout aligned to the pool frame (PoolSite +41.8 degrees), fading analytically to its
  area mean once a pixel spans about a quarter tile.
- Sides: near a wall the refracted ray meets the tiled side, tinted `(.30,.72,.80)`.
- Caustics: a moving, zero-mean bright web (amplitude .34, less over the deep end), faded to exactly zero
  at a 2 m footprint and by sun height (none below sun.y .06, full by .4), so dusk and night are untouched.
- Body normalised so no channel exceeds 1 (hue kept).
- Roughness stays the ordinary open-water range (.121 + .033 coarse), so reflection, glint, Fresnel and
  the albedo scale downstream are the existing water ones. No shelter or coast colour reaches this pool.

## Isolation and tests
`tests/check-poollight.sh` (Linux lane):
- the ordinary Water branch of Pearl.metal, with the hook removed, is byte-identical (SHA-256 pinned);
- every ParkPool water vertex is tagged and decodes to its depth and wall distance (< 4 mm);
  deck, coping, floor and drain vertices are not;
- in the whole terrain build, tagged vertices equal ParkPool water vertices, all Water at .045 inside the
  coping; 18k ordinary water vertices stay untagged; typical ordinary UVs fall outside the window;
- an invalid guard (empty map) builds no pool;
- shader scalar core: far grout equals its near area mean, caustic area mean ~0, far caustic 0, moving
  with time, sun-height fade, turquoise palette, pool frame equal to PoolSite.

## Caveats
- Caustics live in albedo; the material pass has no shadow term, so in a shadow they only modulate the
  indirect light. Zero mean keeps the average unchanged.
- The low-res waterfront mirror pass keeps its generic water tint for this pool.
