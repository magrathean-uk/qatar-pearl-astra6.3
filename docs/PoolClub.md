# Pool club (Drive 23 Beach Centrale)

`src/PoolClub.hpp` builds the static club furniture in OSM park 1033522181, right of eastbound Pearl Boulevard, from the survey frame in `src/PoolSite.hpp`. Original geometry; no lettering, logos, mascots or people.

Hook (lead, Landmarks.cpp): `#include "PoolClub.hpp"` then `pearl::poolclub::build(scene, map);`. It adds nothing unless `poolsite::valid(map)` passes.

## What it builds (venue u,v; heights world y)
- Main changing building: roof footprint u 38..50, v -10.5..18 (0.5 m overhang, walls u 38.5..49.5, v -10..17.5). Ochre stucco, cream plinth and cornice, hipped Drive 23 terracotta over-roof: eaves 3.9, ridge 6.8 to the top of the half-round ridge tiles, hip tiles, fascia and soffit. Long west service face to the pool: two entrances and four high windows; road end two windows; north door and two windows; east service door and two high windows. All openings have 0.22 m reveals, recessed glass or door leaf, cream surrounds and sills.
- Entrance hut: roof footprint u -37..-27, v -10.5..-5.4, hipped red roof, eaves 2.85, peak 4.4. Cream plinth, cornice and corner pilasters; front door with a deep reveal and cream hood, ticket window under a red canvas awning, side and pool windows.
- Closed front gate: u -32..-28 at v -11.9, two green posts and two framed leaves, inside the fence line v -12. The fence itself is not built here.
- Red and cream shade fan round the annexe (centre 31.1, 28.4, r 7.3): 12 sagging sails in 15 degree bays from -50 to +130 degrees, inner arch ring r 8.7 at about 2.9 m, outer posts up to r 13 at 3.55 m, each outer radius pulled in to keep 0.6 m of deck to the rim, the water and both buildings.
- Loungers and parasols: two loungers per fan bay facing the annexe; pairs with a white parasol between them 2.4 m back from the main basin on the back (v > 4) and west decks, feet towards the water. The front splash pad, entrance and the hall's service side are left clear. 50 loungers, 13 parasols.

## Budget and LODs
9 meshes, 4,754 triangles, 408,408 B total for every LOD (cap 720,000). Loungers and parasols are one near and one far mesh each, instanced. Bands: hall 0-420 / 420-3200, hut and gate 0-300 / 300-1800, fan 0-1100, loungers 0-90 / 90-420, parasols 0-140 / 140-650.

## Checks
`tests/check-poolclub.sh` (portable, Linux): fail-closed on absent, moved, reversed or re-roled controls and the empty map; every vertex of every instance inside the rim; pavilions sunk 0.03 m into the deck, furniture on the deck at +0.11; ridge 6.8 and peak 4.4; hall eave tiles at 3.9; lounger footprints, parasols, fan posts and sails over open deck, off the water and clear of both buildings; lounger spacing; unit normals, winding agreeing with normals, `Geo::validate`; budget and LOD band pairing.

## Caveats
- Survey point roof2 (u 39.5, v 13.1, y 6.81) sits over the west wall line, not the ridge line u 44 implied by the briefed hipped roof; the brief's ridge 6.8 and eaves 3.9 were used.
- If another layer also draws the entrance gate, drop the gate block in `detail::hutMesh`.
