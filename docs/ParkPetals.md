# Street 100 flower ribbon

Drive 23, eastbound on Pearl Boulevard (Street 100) after the Viva Bahriya water garden, frames Q_8976 to Q_9174. ParkPetals plants the low bedding ribbon on the four soil strips that EastWalk builds on the right toward the park: a dark leaf mound about 15 cm high, folded leaves breaking out of it and spilling a few centimetres over both fringes, and dense one-colour bloom heads on top in raspberry, wine, pink and white. The planting stands 22 to 26 cm above the soil (18 to 29 cm allowed). No shaders, textures, assets, Landscape or TerrainField classification change.

## Reference

The survey frames are the reference: rightScenes30 (r8998 to r9144) and curbs30/r9112. The real bed is a continuous mound of small red begonia-like blooms over dark leaves, with patches of pink and white and darker wine-red stretches, and lightly irregular edges over the pink pavers and the teal lane. Vertex colours (linear): raspberry .80/.028/.10, wine .36/.012/.052, pink .94/.31/.48, white .94/.89/.87 with a yellow hub, leaves .050/.105/.034 (bronze-tinted under wine).

## Placement

- Input is the built `eastwalk::Surface`. Its bed rows are merged into intervals; only intervals inside the four measured soil runs (s 2311.31 to 2362.66, 2485.33 to 2509.65, 2531.33 to 2626.67 and 2627.32 to 2677.67, tolerance 5 cm) are planted.
- Each interval is cut into tiles of about 1 m. A tile spans d 7.97 to 8.73 with its centre on d 8.35. Its ends are interpolated from the bed rows exactly as the soil mesh is, so the tiles follow the soil chords, not the curved axis (up to 2.2 cm apart).
- Every tile is probed at nine footprint points through `Surface::sample`. All must return Ground::Land at the soil grade +0.170, otherwise the tile is skipped. A new crossing path that opens the bed therefore leaves a gap, and plants never stand on paving.
- The layer is empty when EastWalk is disabled (moved control road, building, water, kerb moved) or reports a note.
- The tile origin sits 1.2 cm below the soil, so the feet are buried.
- Colour groups run 1.5 to 4.5 m (about 52 % raspberry, 24 % pink, 14 % white, 10 % wine), with two shape variants per group alternated along the run. Per-tile height scale 0.95 to 1.05 and brightness 0.93 to 1.04.

## Meshes and distance

- Eight templates (4 colour groups x 2 shapes), each a near tile (about 2,400 vertices: canopy grid with end caps and soil skirts, about 80 folded leaves, 14 hedge twig cards from the shared branch atlas, about 330 five-lobed florets) and a far tile (242 vertices: a ragged mound with the group's colour flush and 64 bloom flecks).
- Near tiles draw from 0 to 40 m and far tiles from 40 to 260 m. Both share the instance transform and exactly the same bounding box (buried 2 mm anchors pin the x, z and low corners; the far tile's top is clamped to the near tile's top), so the renderer's hand-off distance is identical and no band draws twice or not at all.
- All geometry is Leaves. The florets and leaves use the solid UV (.5, .5). The twig cards use the cut-out branch atlas, as EastBeds does. Breeze moves the Leaves as usual. The PetalLight tags are not used.
- 220 tiles, 440 instances, 1,217,856 template bytes (1.16 MiB). Terrain is at 57,049,332 bytes, 607.8 KiB below 55 MiB.

## Integration

`src/ParkPetals.hpp` is included by `src/EastWalk.hpp`. `eastwalk::build` calls `parkpetals::build(scene, surface)` once at its end and adds the bytes to its return value. TerrainField builds its own Surface and never calls build, so there is no second build. No public signature changed and Terrain.cpp is untouched.

## Checks

`bash tests/check-parkpetals.sh` in a Linux stage with src, tests and assets/pearl.map. It checks the templates (Geo::validate, materials, shared near/far bounds, height, floret and twig counts, 1.3 MiB budget), that each template is built exactly once, the near/far pairing and hand-off, the nine-point soil support and grade of every tile, that buried vertices stay below the ground surface, the planted runs against the measured soil intervals in EastWalk's own parametrisation, the open lawn break and gap, the colour group spread, determinism, and the fail-closed cases (moved road, building, new crossing path). `PARKPETALS_PPM=/path/still.ppm` also writes two flat-shaded review stills (driver view and close view; twig cards omitted).

## Floresta approach

The last 50 tiles sit on the bed from 2627.32 to 2677.67 m. The paver joint at 2627 m and the turn into the cycle route at 2678 m stay clear. The four beds contain 126 raspberry, 21 wine, 32 pink and 41 white tiles. The tallest flowers rise 22.3 to 25.9 cm above their soil.

The paving clearance test excludes foliage. ParkPetals verifies its own tile supports and the EastBeds test identifies both types of vegetation independently.
