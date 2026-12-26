# Landscape (plants, lanterns, benches)

Owner of every plant, street lamp and bench in the world (docs/CONTRACT.md). One call builds it:

    #include "World.hpp"
    #include "Landscape.hpp"          // optional: stats, solids
    buildLandscape(scene, map);       // adds meshes and static Instances only; call after Terrain, Roads, Districts, Landmarks

Files: src/Landscape.cpp (placement, instances), src/LandscapePlants.cpp (trees, palms, far crowns), src/LandscapeSmall.cpp (hedges, shrubs, beds, grass), src/LandscapeFurniture.cpp (lanterns, benches), src/LandscapeKit.hpp (internal helpers), src/Landscape.hpp (public). Checks: tests/check-landscape.sh (lane test, about 10 s), tests/LandscapeTest.cpp; canopy shape: tests/check-canopy.sh (lane test, about 2 s), tests/CanopyTest.cpp. Portable C++26, depends on Pearl.hpp, Geo.hpp, Map.hpp, MotionRoad.hpp only. Build time about 0.2 s, deterministic (identical counts on macOS and the Linux Hostman box).

## API
- `buildLandscape(Scene&, const MapData&)` as above. Meshes are added at the end of `scene.meshes`; instances at the end of `scene.objects`. Nothing is drawn dynamically.
- `landscapeSolids()`: trunks, palm trunks, lamp poles and benches as round ground footprints (`p`, `radius`, kind) for Motion. About 14,000 entries. Motion currently only collides with the 168 OSM trees; feed these in if the car should hit them.
- `landscapeStats()`: counts, instances, unique mesh bytes of the last build.
- Parked cars: the layer is built before Motion parks any car and does not know them. Placement keeps generic trunks, poles and hedges out of the mapped parking areas, and tests/LandscapeTest.cpp measures the smallest gap between a parked car body and a trunk, pole or bench on the shipped map and holds it at `kParkedClearance`.
- `namespace pearl::landscape`: the template generators (`makeTree/makePalm/makeHedge/makeShrub/makeBed/makeTuft/makeLantern/makeBench`) for tests and tools.

## Materials and UVs
- Cutout sprays use `Leaves` with u = 2 + atlas u, v = 0 at the top, root at the bottom of the quadrant, 0.006 inset (Frond upper left, Ficus upper right, Sidra lower left, Hedge lower right). Cards are double sided with normals blended towards the crown centre so a crown shades as one volume.
- Solid leaf (hedge body, crown core lumps, bracts, grass blades, flowers) is `Leaves` with u,v in [0,1] on the whole primitive. tests/LandscapeTest.cpp fails if any Leaves triangle mixes the two or leaves the quadrant inset.
- Bark on trunks and limbs (UV 1 tile per 0.8-1 m), lantern metal is `Metal` black, panes `Glass`, bulb `Lamp`, bench slats `Wood`. Tints are final colours; instance tints vary +-6 %.

## Templates (unique mesh data 33.6 MB of the 35 MB budget, 470k triangles unique)
| thing | variants | LOD triangles (near / mid / far) |
|---|---|---|
| spreading trees | 14: broad rain-tree style (4), dense ficus (3), silvery sidra (2), tall park trees (2), pruned small park tree with 3 foliage tiers (11), medium irregular two-level sidra (12), slender pavement-pit street tree (13) | about 3.3k-5.9k / 0.9k-1.4k / 0.6k-0.9k, then a 3-card crown merged into 150 m chunks to 6.5 km |
| date and fan palms | 6 heights 5.2-11.6 m: date palms 5.2, 7.4, 8.4, 6.4 m; fan palms (Washingtonia) 9.6 and 11.6 m | date about 2-3k / 1k / 0.3k, fan about 4k / 1k / 0.2k, then 5 radial fronds per chunk |
| clipped hedge | 6 (0.75, 1.1, 1.5 m high, 2 m long) | about 600 / 250 |
| shrubs | rounded, topiary ball, topiary egg, bougainvillea (2 seeds each) | 2 LODs |
| flower beds | pink, white, yellow, red-orange | 2 LODs |
| grass clumps | tall dry, lawn tuft | 1 |
| lanterns | park (4.45 m), single street (4.95 m), twin retail lantern (6.2 m, two scrolled arms), tall swan-neck (9.2 m, arm to local -x, two banner brackets on +x), double swan-neck (median) | detailed / simple |
| benches | cast iron and timber, low stone and timber | 1 |

Trees: upright trunk with base flare and bark ridges (lean 0.3 x TreeSpec::lean, small S wobble) clear to the fork at trunkH, a thinner leader into the crown, and 8-18 separate foliage masses (see Canopy) each reached by its own bough with two twigs at near LOD; sprays sit on the masses, more on their tops and outsides, with about 12 % small wisps straying beyond them for an airy edge; small dark cores inside each mass; per-mass seasonal tint (about 28 % fresh yellow-green, 17 % deeper), sunlit tips yellower, lower masses in their own shade. Palms: date palms keep the ringed scaly trunk, leaf-base boots, heart bud, 34 V-folded drooping cutout fronds of 8 rows, brown spent fronds and date bunches on some; fan palms have a smooth slender grey trunk (0.78 x baseR), a tight boot and 24 / 15 / 8 petiole-mounted costapalmate blades of 13 / 8 / 5 pointed solid segments (Leaves u,v in [0,1], so the segment silhouette is geometry), brown spent blades hanging below. Lanterns: octagonal plinth, turned pedestal, 14-flute fluted shaft, bead rings and capital, cup, six glass panes in a black cage, bulb, pagoda roof and finial. Swan-necks: the spike stands on the pole top and the scroll grows out of the pole under the neck; tests/check-swanlamps.sh fails when a part of a swan-neck or gateway pole floats more than 3 cm from the rest. Hedges: rounded-top body, sprays on all faces and the top, fresh top sprigs.

## Canopy (eye-level trees and palms, src/LandscapePlants.cpp)
Target: docs/ref/Qanat-driver-mock.png, survey frames Q_0870 onward, holdout v02-1017..1041: broad summer specimens on clear trunks, distinct masses with sky between them, the park and lawn visible under the crowns, varied date and fan palms.
- Mass layout (drawn with its own generator before any LOD work, so every LOD keeps the same crown): count clamp(4 + 2 crownR + tiers, 8, 18); heights 0.16-0.90 crownH above the fork by a golden-ratio sequence (quantised to the tiers with +-0.12 jitter for pruned trees); radial (0.84 - 0.40 h^2) x 0.62-1.0 crownR, pushed out by the asymmetry; mass radius 0.22-0.31 crownR (x 0.95-1.2 across, 0.66-0.84 deep, at most 0.27 crownH / tiers for tiered trees); masses keep 1.08 x the sum of their radii apart where 12 tries allow.
- Sprays per mass in proportion to its footprint; LOD1 uses cards/4 at 1.7 x size, LOD2 cards/7 at 2.2 x size, set 0.6 x the size difference deeper so the outline holds (crown width within 20 % across LODs, checked).
- Dark cores 0.30 / 0.40 / 0.52 of the mass radius by LOD; colour (0.17, 0.26, 0.10) near, (0.20, 0.30, 0.12) mid and far.
- Street 201 families (Landscape.cpp familySpec): 11 pruned small park tree trunkH 2.4 m, trunkR 0.13, crownR 2.3, crownH 4.0, lean 0.12, asym 0.55, 230 cards of 1.2 m, 2 tiers, tint (0.70, 0.86, 0.50); 12 medium irregular trunkH 2.7 m, trunkR 0.17, crownR 3.0, crownH 4.7, lean 0.16, asym 0.7, 270 Sidra cards of 1.4 m, 2 tiers, tint (0.74, 0.88, 0.56). crownR is unchanged so placement, spacing and the Street 201 counts are identical to before.
- Fan palm rule (no PalmSpec field): height >= 10.5 m, or height >= 7 m with seed % 3 == 1. With palmSpecOf this makes variants 2 (9.6 m) and 3 (11.6 m) fan palms. Blade scale 1.55 x clamp(height / 11, 0.75, 1.2); petioles 1.0-1.45 x scale, blades 0.95-1.2 x scale, spread +-1.35-1.7 rad.
- Checks (tests/CanopyTest.cpp, families 11, 12 and 0): no more than 2 % of sprays below 0.85 trunkH, at least 1/8 yellow-green sprays, tint spread (green sd > 0.07), crown width across LODs within 20-25 %, crown at least 1.7 crownR wide; date palms keep cutout fronds, fan palms only solid segments with a crown at least 3.6 m across (3.0 m at far LODs).

## Placement (all from the real map; see tests for the checks)
Order of priority: Street 201 key 1, OSM trees, lamps, benches and hedge ways, medians, roundabout islands, roadside planting, parks and gardens, path furniture. Everything is tested against roads (MotionRoad.hpp widths plus kerb), buildings, water, parking areas, paths, pedestrian crossings and land.
- Lamp families: tall swan-necks on rank 2-3 boulevards and the whole gateway approach (34 m, arm over the carriageway), double swan-necks on boulevard and gateway medians, twin lanterns on Corso Venezia and other medians, single Victorian lanterns on residential streets, park lanterns on footways only.
- Roads: rank 2-3 palms about every 10 m; rank 4-6 mixed street trees, palms, shrubs and tufts about every 13 m, lanterns every 24 m (staggered each side); wide service streets lanterns and a few trees. Footways hugging a carriageway are the implicit verge footway: trunks and lanterns may stand on them, hedges and beds may not.
- Medians: where two opposite one-way carriageways run 1.7-26 m apart, a clipped hedge, palms every 9-13 m, twin-arm lanterns every 28-34 m, shrubs and tufts on the centreline (Pearl Boulevard style).
- Roundabout islands: palm ring, shrub and tuft ring, centre tree on large islands.
- Parks, gardens, lawns, woods: spaced trees and palms, kerb-side clipped hedges (about 40 % of areas), foundation shrubs and bougainvillea next to buildings, flower bed grids in flowerbed areas. Lanterns every 26 m and benches about every 60 m on footways through green areas and on pedestrian streets.
- Clear zones: no trunk within 7.5 m of a crossing (hedges 6.5 m, lanterns 3.2 m), 4.6 m of another road's edge (junction mouths), 5.5 m of water or marina (marina sightline), 40 m of the gateway-tower portal capsule (-1686,-302 to -1701,-149, Landmarks' towers and cable bridge), 1.4 m of a building (crowns shrink with the free space), nothing inside parking areas, on bridges or under the ramp.
- Key 1 (Street 201 northbound from the spawn, hand placed in the road's own frame): five date palms, nine park trees across the lawn on the right with the big spreading trees well back, lanterns about 18 m apart on both verges, clipped hedges along the apartment side, nothing tall on the left from 8 m behind to 100 m ahead so the blue palazzo stays visible, two small trees only behind the camera, benches and beds on the park side, tufts at the palm bases. Counted in LandscapeStats::key1Items.

- Key 2 gateway approach (x -2260..-1620, z -440..-110: Al Safliya, Street 100, Pearl Boulevard west of the towers; video 03 e3188..e3208): no spreading trees at all, no tufts, low clipped hedging only (about 0.6 m, median and verge pieces), sparse clipped cones (shrub kind 2) with small flower edging, swan-neck lamps, palms only in up to eight groups of three stationed 52-60 m from the towers and never within 10 m of the arrival/departure lines from three camera poses to both tower bases. Nothing tall within 22 m (trees) or 16 m (palms) of the Gewan deck and ramps, so no crown pierces the arches or cables.
- Street 201 (q290..q318): 21 small and medium pruned trees (families 11, 12, a few 5 and 8) just behind the east pavement, own carriageway exempt from the junction-mouth rule; palms 10.6-14 m back with the big spreading trees at 18-21 m; lawn-side rounded shrubs and bougainvillea. West side: low (0.66 m) trimmed hedge pieces of 6 m with 1.9 m gaps at the parking, so cars and pedestrians stay visible. Hydrants (-377.8,-810.7) and (-318.6,-917.0) keep 3.2 m clear.
- Street 201 crest: anything within 5.8 m of the crest centreline between z -793 and -921 is lifted by `qanatCrest(z)` (instances and solids); the west verge is Roads' parapet wall while raised, so nothing stands there.
- Gate 9476461845 (q310..q330 and the reverse view): three rows of mixed trees each side of the last 110 m and around the private continuation, tall clipped hedge runs (about 2 m, 10 m on, 3 m off) on the right before the gate, trees on the right of the hidden service lanes 772666893/772666894. The right of Street 201 beside the gate (s -18..+5 m, 1.2-15 m right) is reserved for the guardhouses: nothing is placed there.
- Corso Venezia (02 at 1041..1097, ways 256498978, 475918706, 256498994, 1029062026): slender street trees in pavement pits about every 23 m staggered by side, shrubs where a pit does not fit, low foundation hedge pieces with gaps for doors, twin lanterns every 26 m.
- Pearl Boulevard dive (graded ways other than the crest): lamps follow `wayHeight`, no planting in the trench.

## Budgets (this map, tests/check-landscape.sh)
About 62k instances (limit 65k): trees 5.9k and palms 4.1k at 3 LOD instances each, hedges 4.5k, shrubs 1.9k, lanterns 6.9k (2 LODs), tufts 6k, beds 143, benches 246, 390 far chunks. Software count of everything within 300 m ahead of the nine spawns: 40k-417k triangles (Pearl Boulevard worst). Instance bands: trees 0-58 / 52-195 / 185-730 m, chunk crowns 640 m to 6.5 km; palms 0-52 / 46-175 / 165-680 m; lanterns 0-72 / 66-400 m; hedges 0-46 / 40-420 m. A global thinning step drops tufts, hedges, shrubs and beds first if a map ever exceeds the budget.

## Caveats and integration notes
- Ground heights: verge and median items stand at y = 0.10, lawn and park items at -0.04, path items at -0.01. Trunks and pits are sunk 0.25 m so uneven ground hides the base. If Roads changes the kerb height, adjust `groundY` constants in placeRoadside.
- OSM has no park polygon beside Street 201; the lawn and its trees there are hand placed. Terrain still owns the grass surface.
- OSM tree nodes are trusted (placed even if tightly spaced) but still rejected inside buildings, on the carriageway, in water or in the portal capsule.
- Cutout sprays need alpha test (discard below 0.5) and two-sided rendering; the shader's Leaves path already does both.
- Canopy preview (12 Dec 2026): a temporary software raster with a sun shadow map rendered the templates and the real-map Landscape layer at key 1 before and after; images and the tool are kept with the job, not in the repo. The Metal renderer has not been captured for this pass.
- Preview used while building (software raster of the real map, not committed): lanterns, palms and trees were inspected at car-eye height at all nine spawns. The gardens pass (gateway, Street 201, gate, Corso Venezia) was checked by placement tests only; it has not been captured in the Metal renderer yet.
- The generic pass reserves 400 more instances for the surveyed Pearl Boulevard divider and lamps. Its cap is 61,100 before site additions and skyline chunks. Deterministic thinning starts with scattered grass after the first 400 tufts. The full layer still has to fit below 64,700 instances and 35 MiB.
- Sign positions belong to StreetLife and are not known here; only the gate reserve, Gewan clearance and the tower sightlines are enforced.
