# ParkPool

Drive 23, Pearl Boulevard eastbound. The outdoor pool in OSM park 1033522181 on the right of the carriageway, previously flat grass. Terrain surfaces only: water, tiled shell, coping, dividing lip and the sand-coloured deck out to the surveyed rim. No slides, buildings, fence, trees, furniture or collision. Source: `src/ParkPool.hpp`, one include and one call in `buildTerrain`, one probe in `TerrainField`.

## Survey
Frame, heights, rim and map controls come from `src/PoolSite.hpp` (venue axes +41.8 degrees, (0,0) at the dark tank, u down the Boulevard, v into the park). Without every control matching, `poolsite::valid` fails and nothing is built or probed.

- Water edge: closed centripetal Catmull-Rom through the 20 surveyed points (fit 0.005 m), joined to the round pool centred (31.1, 28.4) r 7.3 m. The two join corners are rounded over 1.6 m; a 0.32 m stone lip follows the main basin's arc across the round pool at +.075.
- Water surface +.045 everywhere, depth 0.45 m in the splash zone (v < 8, tower pad included), easing to 1.45 m by v 17; the round pool 1.15 m.
- Coping 0.45 m, top +.135, cream stone in 0.7 m stones with 8 mm radial grout joints, 2.5 cm stone nose, aqua tile band from +.11 down the shell to the floor.
- Deck +.11 from the coping to the rim, then a 0.30 m return falling to -.075, crossing the grass (-.055) about 0.27 m outside the rim.
- Floor drains: 0.22 m square grates 1.25 m behind the coping every 11 m or so, 6 mm proud, own instance with farD 90.
- Water keeps clear of both pavilion footprints.

## Coverage
Water 2148.7 m2, coping 88.1 m2, deck 1921.3 m2, lip 16.7 m, water edge 194.3 m. Terrain grows by 912,408 B (0.87 MiB) in three meshes (water, site, drains); terrain total 54,781,632 B against 57,671,680.

## TerrainField
Inside the site the probe answers before the other layers: Pool +.045 on the water, Paved +.075 on the lip, +.135 on the coping, +.11 on the deck and the return height where it stands above the grass. Outside the return the field is unchanged.

## Checks
`tests/check-parkpool.sh` (Linux lane): outline simple, survey and round-pool fit, pavilion clearance, mesh validity, water at +.045 only, byte delta and caps, 31,043 field probes against the rendered top surface (2 off, on lip edges), named probes, 4,000 wide and coast probes unchanged, empty map, retagged and renamed road, moved park node, renamed control.

## Caveats
- The water is its own mesh with Water material, outside Terrain's lagoon/sea water meshes and their stats.
- The renderer's planar mirror uses a single plane height (`sun.w`), the sea at -1.50. This pool, like the other pools, fountains and lagoons, stands above it and traces its reflection on screen instead. Anything outside the frame is replaced by the sky.
- The base park grass still runs under the site; the deck sits 16.5 cm above it and the water 10 cm, so there is no depth fight.
