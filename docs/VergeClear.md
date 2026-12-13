# Verge clearance

Landscape keeps trunks, palm stems, lamp poles and low foliage out of every driveable carriageway. The fix lives in `src/Landscape.cpp` with the constants and counters in `src/VergeClear.hpp`. The check is `tests/check-vergeclear.sh` (portable, lane test).

## What was wrong

A Hostman camera-ray probe (driverRays18) found foliage and poles inside driven lanes. Three generic causes:

1. **Tunnel ways were never indexed.** `indexWorld` dropped every `tunnel=yes` way, so the open ramps and walled trench of Lusail Street 563391869 had no clearance. Trees and a lamp stood in the open approach at (-2373, -383) and on the west ramp.
2. **Own-way exclusion.** Roadside placement excludes the way it walks along, so a point offset from one segment could land in another stretch of the same way. Ras Bu Al Rubbi 770034963 is a lasso that passes its own start; the lamp at (1594.3, 1318.4) stood in the returning lane. Inside bends on other ways had the same fault.
3. **Low canopies.** Sidra and small ficus families (fork at 1.8 to 2.4 m, lean up to 0.45) planted 2.7 to 3.5 m off the edge hung foliage into lanes at eye height.

The St Regis drive also got generic roundabout planting in both courtyard circles and generic lamps at the narrow mapped lane offsets, which put poles on the flared ramp.

## What changed

- Tunnel ways are indexed in 4 m pieces wherever `wayHeight` is above the cut-and-cover roof datum (-4.6 m, `underpass::kYCover`): the ramps and the open trench. The covered box keeps its ground on top for planting as before. The pieces are flagged so they never act as an opposite carriageway for median planting, and they get no roadside lamps or trees of their own.
- `ownClear` measures clearance from every stretch of the walked way. Trunks and palms need 1.2 m, shrubs 0.9 m, poles and tufts 0.5 m, hedges half width plus 0.6 m. These floors sit below every nominal offset, so straight verges are untouched.
- Each tree and palm template's LOD0 mesh is binned into 32 bearings by 0.5 m height bands. At placement, the reach below 3.2 m (scaled, yawed exactly as the instance) must stay outside every carriageway and off the St Regis deck. A failing tree is turned in 45 degree steps first, then switched to a crown-lifted street family (13, 11, 12), then trimmed to 85% or 70%. Only if none fits is it dropped. On the shipped map 1,554 were turned, 513 swapped, 1 trimmed and 4 dropped.
- With `regis::matches(map)`: no generic item within 0.6 m of the deck (`regis::contains`), and none on the two courtyard circles. No generic roadside lamps or median planting on the eleven graded ways. Elsewhere the generic layer is unchanged.

## Results on the shipped map (Linux)

| | before | after |
|---|---|---|
| Trunks, stems, poles in a carriageway | 69 | 0 |
| LOD0 trunk, pole or foliage below 3.2 m reaching a lane | 1,148 plants, 24 lamps | 0, 0 |
| Solids on the St Regis deck, inside the circles, within 3 m of its edge | 10, 6, 11 | 0, 0, 0 |
| Trees / palms / lamps | 5,986 / 4,010 / 6,651 | 5,977 / 3,980 / 6,587 |

Instances stay at 63,893 because the decoration budget refills.

## Limits

- The mesh check uses the mapped half width (`roadHalfWidth`). Junction fillets are not modelled beyond the arms, and the margin of 0.25 m used in placement absorbs only part of a corner flare.
- Decks more than 3.7 m above an object (Gewan deck, bridges) and parking aisles, driveways and private ways are skipped in the mesh check. Solid footprints are checked against all of them.
- WestGarden, IsolaGarden and the measured Abraj and gateway sets place their own items. They pass this check but are not refitted by it.
