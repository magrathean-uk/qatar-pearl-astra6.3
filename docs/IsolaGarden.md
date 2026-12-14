# Isola Dana gardens

The four occupied islets at the eastern end of The Pearl were bare beige slabs around their houses and pools. They now carry turf, planting, gate piers, short garden walls, shade sails and two private slips. The five bare islets, the arms, the Ras Saihan causeway and the turning circle are unchanged.

## Evidence

- Georeferenced Qatar GIS Hub stills in `survey/udc12/georef` (EPSG:4326, fields.tsv and more.tsv): `islets.jpg` for the whole tip, `south.jpg` for the west islet, `middle.jpg` for the middle islet, `middleE.jpg` for a bare plot, `jogorth.jpg` for the smooth through road, `turn.jpg` for the unplanted turning circle. Used only as reference; nothing is embedded.
- Only the west and middle islets are developed in the imagery. Both have a dark tree belt around the rim (including the basin arms), sinuous lawns parted by pale paths, white tensile shade sails near the beach and a small slip or pontoon in the inner basin. The other islets are bare sand; the compound on the `middleE` plot is not a mapped footprint and is not modelled.
- The imagery predates the pavilion islet (five single-storey footprints and a pool) and the north islet (one large footprint). They receive a modest finished garden only: a turf band around the homes, palms, a gate and one shade sail by the pool.
- Current renders in `filmstage9/east12/v` (archipelago, gardens, south) showed the slabs.

## Plots

| Plot | Centre (x, z) | Radius | Footprints | Garden | Gate (drive) |
| --- | --- | ---: | --- | --- | --- |
| west | 2480, 880 | 112 m | 876260670-672 | rich, slip | 2553.1, 926.8 |
| middle | 2694, 575 | 108 m | 876260667-669, pool 876260666 | rich, slip | 2771.8, 633.9 |
| pavilions | 3240, 225 | 100 m | 876260660-664, pool 876260659 | modest | 3150.3, 222.8 |
| north | 2945, -118 | 102 m | 876260658 | modest | 3005.1, -75.1 |

Slips: west (2440.3, 911.1) heading -139 degrees, middle (2607.5, 597.8) heading 10 degrees, both into the islet's own basin.

## What is built

Everything is original C++ geometry in `src/IsolaGarden.hpp`, called once from `buildLandscape` after `emit`, so every older instance, mesh and solid keeps its index and position.

- Turf: marching squares on a 2 m grid over min(shape, limit). On the rich plots, shape is two-octave value noise with a meandering path band. On modest plots, it is a soft band up to about 15 m around the homes. The limit keeps 3 m inside the land edge, 1.5 m off beaches, 2.5 m off buildings, 2 m off pools, 2 m off any carriageway edge, 12 m off Ras Saihan and 9 m off the causeway arms. The turf top is at -0.05 m, above bare land (-0.105) and beach (-0.075) and below paths and roads. 24,554 m2 in four meshes.
- Rim belt: rounded ficus (Landscape families 4-6) and date palms 3.3 m inside the land edge, every 7 m on the rich plots and every 11 m (palms only) on the modest ones. It follows the basin arms as in the imagery and skips beaches.
- Drives: palms in an avenue at the drive edge + 3.1 m. Rich plots also have 1.1 m clipped hedges at +1.75 m in 10 m runs with 4 m gaps for paths.
- Lawns: specimen palms and small park trees (families 11-13) on the turf, with shrubs, bougainvillea and flower beds tracing the designed turf curves (not the hard limits).
- Gates: warm stone piers (3.05 m, dark inset panels, cream cornice, lantern) at the edge of the drive where the arm reaches the islet, with up to seven 3.6 m cream garden-wall bays each side and an end post. The walls run only across the arm shoulder and are never sea walls.
- Shade sails: three steel masts with a sagging white canvas triangle, two near each rich plot's beach and one by the pavilion pool.
- Slips: a concrete apron and 1:6.5 ramp into the basin with a 15 m timber finger jetty on piles. These are private slips, not piers.
- Far chunk per plot: the existing cheap far crowns and palms (640 to 6500 m).

## Budgets

| | Before | After | Limit |
| --- | ---: | ---: | ---: |
| Landscape instances | 61,888 | 63,818 | 65,000 (unchanged) |
| Landscape mesh data | 32.0 MB | 33.3 MB | 35 MB (unchanged) |
| Isola share | | 1,930 instances, 1.32 MB, 25,302 triangles, 13 meshes | 2,400 instances, 2 MB (`kInstanceBudget`, `kByteBudget`) |

Counts are 88 trees, 168 palms, 100 shrubs, 86 beds, 371 hedge segments, 8 piers, 17 wall bays, 5 sails and 2 slips, with 355 solids. Above the share, beds go first, then shrubs, then hedges, deterministically; nothing is dropped now. LOD bands are the Landscape ones; turf is drawn to 3,200 m, piers and sails to 900 m, walls to 650 m and slips to 700 m.

## Driver views

Eye 1.6 m on Ras Saihan, 60 degree cone, 320 m (`tests/IsolaGardenTest.cpp`):

| View | Eye (x, z) | Yaw | Isola instances drawn | Within 120 m |
| --- | --- | ---: | ---: | ---: |
| west arm junction | 2625, 985 | -54 | 371 | 79 |
| middle arm junction | 2835, 675 | -55 | 243 | 98 |
| pavilions arm junction | 3005, 262 | 81 | 60 | 0 |
| north arm junction | 3072, -82 | -74 | 41 | 18 |
| west gate | 2575, 935 | -60 | 232 | 112 |

## Checks

`tests/check-isolagarden.sh` (lane test, discovered by tests/run.sh) builds the whole landscape layer on the real map. It checks templates, both budgets and the isola share, and determinism and tail ordering. It also checks the following:
- Every turf vertex is on land and off beaches, buildings, pools, carriageways and Ras Saihan. Minimum gaps are 1.90 m to a road edge, 1.44 m to a beach and 2.33 m to a building.
- Every solid is clear of lanes and drives (worst gap 0.83 m), at least 64 m from Ras Saihan in practice, on land, and away from older solids and the turning circle.
- No item is near the corrected junction at (2654.30, 973.39), outside the four plots or on a bare islet.
- The slip deck is over water. Full-detail origins are on land.
- Pass `plan` as a second argument to write 0.5 m per pixel plan images for review against the aerials.

`stats().firstInstance` and `instances` are recorded when the layer is built, but the later EastDates and VivaPalms passes compact `scene.objects` in place. Both carry the range through `eastdates::KeptRange`: the start moves down by the objects they actually remove before it and the count shrinks by any they remove inside it. `tests/check-gardenrange.sh` covers the helper (nonzero prefix, empty range, removals after) and checks on the real map that the reported range is exactly the run of Isola meshes after 507 removals ahead of it.

Hostman runs: check-isolagarden 2,050 checks and 0 failures; check-landscape 64,254 and 0; check-fixtures ok (0 hits on all ten keys and the tour); check-isola ok (drive to the turning circle, 0 hits).

## Compromises

- Plot centres, radii and the two basin seeds for the slips are hand-read from the georeferenced stills. Arms, gates, rims and clearances come from the map at build time. Recheck after a map refresh.
- Lawn edges are linear marching squares on a 2 m grid. Turf is flat at -0.05 m with no skirt or edging, and paths are the bare land between lawns.
- The modest gardens of the pavilion and north islets are interpretation, because the imagery predates those houses.
- Ramp and jetty cross whatever shore Terrain draws there (armour or beach edge). No terrain cut was made.
- No native render was run in this pass. Compare the archipelago, gardens and south views for the turf colour (0.40, 0.585, 0.245) against the Terrain lawns.
