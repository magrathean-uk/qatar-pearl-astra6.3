# Canal verge: Street 201 east of the Qanat bridge

Film 01 (Q_0876..Q_0915) shows two plantings on the east side of Street 201 (right when travelling north) that the
simulator lacked: a clipped, waist-high dark hedge behind the park walk on the approach, running back from the south
end of the east parapet, and soft, darker greenery under and between the crowns and the fan palm beyond the water,
which hides the white buildings further east. `src/CanalVerge.hpp` adds both. No new meshes, no collision solids,
no lamp, road or water change.

## Survey

Camera poses: the film 01 solve used by `builds/scripts/measureLampShare25.py` (path0.json, same world fit; lamp e
reproduces at -328.99, 8.27, -909.70 against the published -328.98, 8.28, -909.69).

| Feature | Frames | World x, y, z (m) | Residual |
| --- | --- | --- | --- |
| Hedge corner at the parapet end (top) | Q_0888, 0891, 0894, 0897, 0900 | -354.85, 2.46, -835.88 | 0..1 px |
| Same, foot at the path edge | same | -355.01, 1.87, -835.63 | |
| Black bin in front of the hedge | Q_0876, 0882, 0885 | -360.22, 1.56, -817.74 | 0..1 px |
| Palm trunk on the verge (check) | Q_0888, 0891, 0894 | -362.30, 1.29, -819.61 | 0..1 px |

The run direction is not resolvable from the top line (near eye height); pixel height ratios between the parapet end
and the frame edge in Q_0894 and Q_0897 put the face 4.1..4.9 m east of the walk centre at z -822..-826, so the hedge
runs straight beside the bent walk (771916787 / 772666886) rather than following its dogleg. Q_0882 and Q_0885 show it
behind the bin. Beyond the water, Q_0906..Q_0915 show dense low foliage under the crowns and a darker bank between
the trees along the garden's east side.

## A. Hedge on the approach

Kit low island hedge `Kit::ab[8]` (KAbraj variant 8, LOD 0..55 m and 49..420 m), 1.0 m deep, 2.64 m body pieces,
0.85 m wide chamfered ends, dark clipped tint (0.64, 0.76, 0.56), a few centimetres of deterministic top wander.

The ground is not the flat lawn: the walk climbs a bank to the bridge and the turf under the run falls 0.2..0.35 m
across the hedge's depth at the north end and 0.7 m along it at the south end (Linux probe, `CANALVERGE_PROBE=1`).
`kGround` holds the probe (per metre, 0.5 m either side of the centreline). Each piece rolls with the walk side of
the bank, sits 3 cm under the lowest turf it covers, and keeps its clipped top 0.86..1.0 m over the walk side.

Placed (Linux, real map): 6 pieces, 13.78 m, centres (-354.44, 1.131, -828.84) to (-355.73, 0.842, -816.91); top
0.84..1.12 m over the turf; every rendered foot vertex 0.12..0.38 m under the turf; walk edge 2.58 m, carriageway
2.67 m, nearest stem or pole 3.67 m; one generic tuft in the footprint cleared. The run stops 2.2 m short of the gated
drive 771916795 and 5 m from its crossing.

**Held back:** the centreline sits 1.95 m east of the straight film line (inside the film's lateral drift) because
`tests/VergeTest.cpp` keeps every low plant centre on the park verge (z -765..-845) at least 9 m off the street axis
(Street201Verge's future turf). The road converges on the hedge near the bridge, so the two northern pieces (about 3.6 m)
would still stand inside 9 m and are left out (`kVergeLat`); the run ends 4.5 m short of the parapet end. Narrowing
that VergeTest expectation for this surveyed hedge and setting `kVergeLat = 0` restores them (both already pass the
ground and clearance checks).

## B. Garden 1035999942 beyond the water

Jittered 2.1 m lattice over x -342..-300, z -903..-858 inside the garden ring, with a smooth value noise for clumps
and clearings. Three roles: under an existing crown (kept under its crown base), a taller screen band within 5 m of
the garden's east edge (the white buildings lie beyond it), and open lawn (rare). Kit rounded shrub stocks 0 and 1,
darker tints, scales 1.25..3.0, heights 1.7..4.3 m. Instances go straight into the scene with LOD 0..45 m and
40..560 m, so the larger masses do not vanish at the generic 280 m shrub cut-off.

Clearances: shrub edge 1.6 m from every trunk or palm stem (breathing space), 1.0 m from poles, 0.6 m from the walk,
3 m from any carriageway, 0.8 m inside the ring, 2 m from the canal edge, never on paving, a parking bay or a crossing.

Placed (Linux): 28 shrubs (20 under crowns, 8 screen), x -337.3..-305.8, z -902.0..-862.3, seated on the -0.055
lawn; 12 scale classes; nearest stem edge 1.59 m, pole 4.98 m, walk 1.05 m, carriageway 3.39 m; all rim samples on turf.
The east screen covers 42 of 61 samples of the edge (gaps, no wall). From film cameras 906, 909 and 915, 60, 56 and 54
of 63 low rays to the garden's east edge pass through the new greenery. No shrub at the fan palm foot: the walk and
its shoulder take that ground.

## Order and hookup

`canalverge_place::place(c, scene)` runs in `landscape::pack::populate` right after `canallamps_place::place`, after
thinning and every earlier site, so no earlier choice moves. Job `hook.patch` adds the include
(`PEARL_CANALVERGE_PLACE`) after CanalLamps.hpp and the call. Landscape: 575 meshes and 36,583,668 mesh bytes
unchanged by this site; 64,695 instances (+67).

## Tests

`bash tests/check-canalverge.sh` on Linux (needs the hook); `--related` adds CanalLamps, Garden201, Verge,
VergeClear and Landscape (export `VERGE_MIN_GREEN=9900`). Checks: piece counts and length, footprint on turf, rendered
foot vertices under and tops 0.72..1.45 m over the turf, walk, carriageway, water and stem clearances, two LOD bands,
the run towards the parapet end; for the garden: inside the ring, seated, on turf, breathing space, LOD bands to 560 m,
mix of sizes, screen coverage between 35 % and 92 %, a screening ray count, deterministic rebuild.

## Open

- Lighting, colour and the final look against Q_0894..Q_0915 need the native view.
- The two northern hedge pieces wait on the VergeTest decision above.
