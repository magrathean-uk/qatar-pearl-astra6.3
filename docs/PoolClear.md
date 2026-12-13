# Pool site clearance (park 1033522181)

Drive 23: the park right of eastbound Pearl Boulevard holds an outdoor pool and slides behind a green fence (survey frame, rim and map controls in `src/PoolSite.hpp`). The generic Landscape pass still planted random park kit over the 4,158 m² site. `src/PoolClear.hpp` clears it so the pool deck, water and slides stand on open ground, and the Boulevard keeps its real view across the frontage to the front fence.

## Registration

`poolsite::valid(map)` only: the park, the eastbound carriageway, the five footways and the playground, each once, unchanged (centimetre FNV fingerprint), with its role tags. Anything else and the pass does nothing.

## Pass

Runs right after `parkdates_place::place`, near the end of `landscape::pack::populate`. Ring = signed distance to `poolsite::rim` + 0.35 m (`poolclear::ring`).

1. Generic kit only (tree, palm, generic lamp standard, hedge, shrub, bed, tuft and bench meshes of the shared kit). Authored meshes, ParkDates' surveyed dates and the standards it moved, EastWalk, street furniture and skyline chunks are never candidates.
2. Trunks, palms and standards: stem reach = foot radius + lean up to 2.5 m fence height (TreeSpec trunkR, lean; PalmSpec baseR, bend; 0.3 m for a standard), all scaled. Rooted inside the rim and reaching the ring: removed. Rooted outside but reaching through the ring: moved straight out from the nearest fence to ring + reach + 0.25 m (then +0.5, +1, +1.5 m) on open land, clear of paths (stem + 0.5 m), roads, buildings, cars, other solids, the ParkDates paving clearance and dates, and other moved members; never into the Boulevard frontage (v < -12). Without an open foot it is culled.
3. Low pieces and benches: removed when the LOD0 bounds rectangle, scaled and turned, touches the ring.
4. Every LOD of a member follows its LOD0 decision; layer counters, the Isola Dana instance range and Motion solids follow (moved stems carry their solid, removed ones lose it).
5. Far skyline crowns: the crown block emit appended to the 150 m cell is rebuilt with the same inputs, found in the cell mesh and dropped (removed) or shifted (moved). A cell is never emptied; mesh ids and count unchanged.

No new mesh, no new instance.

## Linux measurements (`bash tests/check-poolclear.sh`)

| Measurement | Result |
| --- | ---: |
| Removed instances (trees, palms, standards, low, benches) | 72 (11, 11, 0, 6, 0) |
| Removed solids | 22 |
| Moved / culled outside the rim | 0 / 0 (no generic stem outside reaches the ring on the shipped map) |
| Far crowns removed / missed | 22 / 0, 3 skyline cells changed |
| Landscape instances (cap < 64,700) | 64,312 -> 64,240 |
| Mesh count / bytes (cap 36,700,160) | 577 / 36,680,052 -> 36,628,308 |
| Solids | 17,109 -> 17,087 |
| Sightline u -64..30, v -33..-12 | 48 -> 47 instances (one low piece touching the front ring), nothing added |

The test builds the shipped map and a control map with one footway control node nudged 5 mm across its fingerprint cell (registration fails, generic placement identical) and checks: each of the eight controls moved 2 cm fails closed; every instance rooted more than 3 m outside the ring is identical and in order; the touched difference is exactly the pass's ledger; no removed kit mesh rooted within 0.13 m of the ring; no LOD companion left at a cleared foot; no solid touching the ring and none at a cleared stem; solid ledger and solids elsewhere unchanged; no overlapping solids round the site; layer counters match; only skyline cells change, none emptied; ParkDates (7 dates, same feet, same standards) and EastDates unchanged; nothing added in the Boulevard sightline. `check-parkdates.sh` and `check-landscape.sh` stay green.

## Limits

- The move branch (stems outside the rim reaching through the fence) is exercised by no member on the current map; the test still enforces its rules (out of the ring with reach, off the frontage, clear of paths, one solid at the new foot) whenever it fires.
- Stem lean is treated as reaching in any direction (yaw not resolved), so the fence band is conservative.
