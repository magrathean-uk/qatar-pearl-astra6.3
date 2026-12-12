# Marina fleet (Porto Arabia leisure craft)

Owner: StreetLife layer. Files: src/MarinaFleet.hpp (private catalogue), boat meshes in src/StreetLifeModels.cpp, berths and
mooring in src/StreetLife.cpp, checks in tests/FleetTest.cpp via `bash tests/check-fleet.sh` (lane test).

## What the survey shows and what changed
Survey stills (porto9 v01-1806, 1842, 1908-1962, viva9 porto-arabia.jpg) show a crowded high-end marina: 25-45 m tiered
motor yachts with two or three decks of dark wrap-round glass, flybridges under hard tops, radar arches with one or two
radomes, aerials and ensigns, a timber dhow, and 8-13 m launches and cruisers in between. Big yachts lie both alongside the
long pontoons and stern-to (Mediterranean mooring) with passerelles to the quay. The earlier build (filmstage9 sun-pm138,
079, 000, preview8 porto6) had four templates of 6.5-24 m all moored alongside, 1.3-1.6 m freeboard and low houses, so at
driver distance they read as rows of toy slabs; far LOD small craft were white cubes.

## Catalogue
18 designs in the four public size classes (`Boat::type`, `kit::boatDim` returns the first design of each class):
- class 0, 26-42 m: tri-deck 42, navy tri-deck 36, raised pilothouse 30, silver explorer 33, timber dhow 26.
- class 1, 18-24 m: flybridge 24, charcoal flybridge 21, sport coupe 20 (tinted glass house), ivory flybridge 18.
- class 2, 11-13 m: express cruiser 13, centre console 11 (twin outboards, T-top), grey walkaround 12, sport cruiser 12.5.
- class 3, 6.5-8.5 m: launch 8 (canvas bow cover), teal bowrider 7.5 (as surveyed), grey RIB 7, open launch 6.5, navy tender 8.5.
Hull tones vary (white, ivory, navy, charcoal, silver, teal, grey, timber); per-boat warm, cool or weathered tint and a
0.90-1.08 uniform scale break up rows. Freeboard 2.3-2.7 m and 11-15 m air draft on the big yachts.
Detail: hard-chined hulls with boot stripe, hull side windows, lofted tiers with raked curved glass, aft-deck overhangs,
flybridge screens and bulwarks, hard tops on stainless posts, radar arch, open-array radar, radomes, aerials, Qatar ensign,
stainless rails and stanchions on bow and upper decks, swim platforms, tender under canvas, sun pads, bimini canvas, cleats,
fenders (old tyres on the dhow), RIB collars and outboards.

## LOD and budget
| class | near (<45 m, animated) | mid (45-130 m) | far (130 m to farD) | farD |
|---|---|---|---|---|
| 0 | 1.7-4.0k | 0.4-1.1k | 160-245 | 1200-1300 m |
| 1 | 1.8-2.6k | 0.45-0.8k | 110-170 | 1000-1100 m |
| 2-3 | 1.2-1.5k | 110-170 | 85-140 | 400-750 m |
Far LOD keeps the stepped tier silhouette (body plus glass band per tier, hard top, mast, radome block), at least 80% of
the near air draft. Small craft use the far silhouette at mid range on a finer hull. Porto Arabia key view: about 94k
visible StreetLife triangles (budget 100k; previously 92k), geometry 20.8 MB (budget 30 MB).

## Berths
- Long floating pontoon edges (over 26 m, about 60% of them) take stern-to rows: hull 1.5 m off the edge, bow out, 1.0-1.6 m
  between hulls, crossed stern lines to deck cleats and lazy lines from the bow into the water. An 11 m fairway ahead of
  each bow is reserved in a bounded grid; no later hull may enter it.
- Other edges and finger piers berth alongside with bow and stern lines to deck cleats; occupancy about 82-90%.
- Every hull plus sea room is checked against land, inland water, pontoon decks, other hulls (OBB) and fairways, all through
  the existing 96 m boat grid. Result on the real map: 840 boats (46 / 98 / 204 / 492 by class), 101 stern-to, 60
  distinct lengths, 2 launches under way on checked lanes (18 m beside a pontoon, or 56 m outside a stern-to row).
- Floating pontoons gained a dark rubber rubbing strip along the deck edge over the grey float.

## Checks (tests/check-fleet.sh)
Every design and LOD validates, floats, fits its berth box, uses no atlas material, LOD triangles decrease and stay under
per-class caps, far silhouette keeps its height, minimum air draft per class; kit classes map to their first design; on the
real map no hull OBBs overlap, stern-to fairways stay clear and on water, at least 500 boats, 30 of 26 m or more and 60 of
class 1, 40 stern-to, 30 distinct lengths, at least one launch under way that never enters a moored hull over 400 s.
`FLEET_PPM=<dir>` writes design contact sheets per LOD and two marina views.

## Caveats
- Moored boats keep the public `Boat` struct; the design index and scale are internal (`World::boatDesign`, `boatScale`).
- src/StreetLifeKit.hpp still describes the old four templates in its comment; the StreetLife test labels its class counts
  "24m 16m 9m 6.5m". Both are now the class representatives (42, 24, 13, 8 m).
- Mooring lines stay static while near boats bob a few centimetres.
