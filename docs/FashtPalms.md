# Floresta fountain palms and topiary

Pass `fashtpalms_place::place` (src/FashtPalms.hpp) dresses the fountain island at the Floresta end of Pearl Boulevard: roundabout way 151530851 (`pearl=road`, closed, 42 nodes, 3 lanes, 10.2 m) and pool 1035280668 (`natural=water`, `water=pool`, closed, 19 nodes). Sources: Drive 23 isolaBend32 Q_9208, Q_9219, Q_9224, Q_9231; Qatar aerial fasht32; basin33 point cloud plan and side.

## Registration (fail closed)
Both ways must be present exactly once per `pearl` kind, closed, with the same node count, the same ordered centimetre x,z (FNV-1a), the same full tag set (FNV-1a over sorted key TAB value), every node within the radius band about the authored centre (1205.45, 45.30). A moved, dropped, reordered, rotated, shifted, duplicated or missing node or way, or any changed or added tag, places nothing and leaves the generic kit untouched.

## What it places (no new mesh)
- Four kit date stocks (4 NW/SW, 1 NE/SE) on the drum tops (x±7.35, z±7.35, y 1.92). Tips above the road: NW 11.9, SW 11.55, NE 9.95, SE 8.8. Dark cool canopy tint, near-variant yaws. No stem solid: the stems stand in the pool, the perimeter turns the player.
- A clipped round hedge collar on each drum: ten kit hedge pieces on a ring, outer face r 2.15, 0.55 m high (top 2.47).
- Four kit clipped-ball topiary trees (shrub kind 1, leaf-card breakup) in the N/E/S/W planters at r 17.05 on the plinth top y 0.85: 2.25 m across, 2.55 m above the soil.
- Removes every generic kit plant (palm, tree, hedge, shrub, bed, tuft, all LODs) rooted within r 23 of the centre and the trunk solids there; lamps and benches stay. Reserves each foot with `Ctx::take`.

Runs after `poolclear_place::place`. Stone, water, drums and planters belong to FashtBasin; this pass only uses their datums.

## Checks
`bash tests/check-fashtpalms.sh` (Linux lane test): 20 adversarial registration perturbations refused; control map identical off the island; island diff is exactly this pass; no generic kit or stem solid left; all feet on drums or plinths; tip, collar and topiary dimensions. LandscapeTest needs the drum exemption in its water invariant (landscape-test.patch from the job).

## Caveats
- Far skyline chunks (beyond 640 m) still hold crowns of generic palms removed here, if any; the shipped map seeded none on this island.
- Heights are photo and point-cloud estimates.
