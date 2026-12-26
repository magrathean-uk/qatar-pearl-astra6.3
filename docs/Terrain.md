# Terrain layer (src/Terrain.cpp, src/Terrain.hpp)

`buildTerrain(scene, map)` (World.hpp) or `buildTerrainStats` for counts. Portable C++26; uses Geo.hpp, Map.hpp, MotionRoad.hpp and
`RoadFootprint` from Roads.hpp, so link src/Roads.cpp. Call it first in the world order; it only appends meshes and instances.
Checks: `bash tests/check-terrain.sh` (lane test). Build 0.3-0.65 s, 36 MB of mesh buffers (budget 55 MB), 887 meshes, 28.8k instances, 0.51 M triangles.
Linux (gcc 13) and macOS (clang 21) differ by under 1% in vertex count (sliver culling after FMA-contracted clipping).

## What it builds
- Land: every `pearl=land` ring triangulated once, then clipped into 200 m chunks (near, 0..2000 m) and 800 m chunks (far,
  1200..16000 m, 0.2 m lower so the overlap band never z-fights). City land is warm paver infill at -0.105 (no brown under
  building lines, no developer flats); mainland is desert sand. The far chunks have the same canal, pond and tunnel holes
  as the near ones, because their ground at -0.305 lies above pond (-0.32) and canal (-1.5) water. Mainland frame edges extend 6 km outward as far ground.
- Sea at -1.50: 100 m cells that touch a coastline or canal cut or are not land, merged into 1 km water meshes, plus four
  horizon quads to 16 km. Water meshes hold only `Water` vertices (reflection pass skips them).
- Canals mapped as `water=canal|basin` that still sit on land are cut out of every ground surface and get sea-level water.
  Lagoons and ponds (`natural=water`, `water=pond|lagoon`) are cut and sit at -0.32 with a stone rim and sand shelf. Pools at -0.02
  and fountains at +0.34 are overlays with cream coping.
- Shore, per coastline edge (internal seams of cut rings and box frame edges are skipped by probing both sides):
  beach (near a mapped beach) = cream sand slope to the wave line with wet band and foam strip; quay (water narrower than 160 m)
  = cream stone coping, wall to -2.6 with a wet band; open water = articulated rock armour (noisy 6-column slope) plus boulder
  instances. 27 mapped breakwaters get a rock ridge with boulders.
- Railings: cast iron, coffee colour, 2.4 m oval-loop panels with stone piers every fourth panel, on city quays and canal cuts.
  Never on carriageways (probed at five deck heights), near pavement, in trenches, inside buildings or at footbridge landings.
- Footpaths at -0.018 (rose pavers in green areas with cream edging, beige elsewhere, stone steps, red cycleways). Crossings and
  sidewalks are left to Roads; segments wholly under Roads' pavement are skipped. A closed path way gets its last edge and a
  joint at the seam, although the map does not repeat the first vertex.
- Footbridges: `bridge=yes` paths only. Venetian hump, terracotta spandrels, cream voussoir band, stone soffit, low cream wall
  with posts and iron panels (pitched instances); end piers with ball finials. Parallel bridge ways closer than 11 m merge into
  one; `772099154` with its two flanking footways becomes the 18 m grand crossing with turned balusters and a carved handrail.
  Paths riding a road bridge (sidewalks on Street 201's bridge and others, about 25) are left to Roads. Nothing near the Gewan
  deck 1034237765.
- Landuse: gardens, parks, grass, wood, golf at -0.055; pitches; parking, pedestrian areas and outdoor seating at -0.035;
  road areas as asphalt; flower beds as mulch. City construction/brownfield becomes lawn, mainland stays sand. Marinas,
  reefs, places and bridge relations are never filled.
- Street 201 park (key 1): lawn from the pavement 36 m east over the hand-placed Landscape palms and trees, a winding rose
  paver walk (lat hw+11 +-0.75 m) and two curved links to the pavement.

## Trenches and tunnels
Every tunnel way (MotionRoad `isTunnel`, including the Abraj underpass) is sampled every 3 m with `wayHeight`; where the road is
below -0.2 m a corridor of roadHalfWidth + 0.05 m is cut out of all ground, paths, grass and the sea. The test asserts no terrain
over (-1309.4, -195.9) above -6.2 m.

## Surveyed features on another map
The surveyed features (Street 201 garden, Qanat gardens, Medina fountains and splash court, Marina court, EastLawn, EastWalk,
VivaWall, LawnFringe, ParkPool, FashtBasin and the St Regis drop-off ring that `loadMap` moves) compare the map with the one
they were measured on. A feature that does not match builds nothing or falls back to a smaller or generic version, and its
reason goes into `TerrainStats::rejected` (and `notes`). `buildTerrain` prints each reason to stderr as `terrain: ...`.
`TerrainTest` fails when `assets/pearl.map` produces one. Small synthetic maps produce them all; that is harmless.

## Probe for tests and the coast bake
`TerrainField f(map); f.kind(x,z)` returns Sea, Canal, Lagoon, Pool, Land, Paved, Grass, Beach or Trench; `height`, `water`,
`sea` (boats and pontoons). It answers with the topmost ground that Terrain draws there: trenches and water first (fountains at
their drawn level), then the surveyed gardens, footpath ribbons, paving, flower beds (Land), pitches (Grass), lawn, city
construction lawn (Grass), beach, playground and mainland site sand, and bare land. `World::layer` holds this order for the
probe and for `groundTop`, and `World::ribbons` gives the builder and the probe the same path polygons. Roads, buildings,
copings, railings, footbridges and planting are not part of it, and off the land it answers Sea even where a path or lawn is
drawn past the coastline. No layer of the app reads the probe. `beach(x,z)` is the mapped beach on dry land whatever is laid
over it; `tools/coast/bake.cpp` uses it, so that a site drawn over the sand does not change the water beside it.
`TerrainTest` compares the probe with the topmost drawn triangle at random points.

## Instanced templates
`terrain::makeRailPanel(lod)` (0..140 m near, 140..700 m far), `makeQuayPier`, `makeBaluster`, `makeRock(0..2)`. Instances are
emitted grouped by mesh so the renderer batches them.

## Caveats
- About 0.08% of triangles fold at sharp concave shore corners (beach and armour strips overlap on the water side).
- Footpath ribbons under Roads' pavement are kept where only part of a segment is covered; they sit 0.14 m lower and do not show.
- The OSM footway beside the Street 201 park stays alongside the new winding walk.
