# Corso Venezia at the Nobili link: trees and lamps

Southbound on 256498987, from the canal bridge joint (−638.59, −656.51) to the split at (−637.15, −590.89) and the triangular island between 256499012, 256499027 and Qanat Quartier Drive (256498977). The Nobili to Teatro link itself is in [NobiliLink.md](NobiliLink.md).

## What changed

The generic roadside pass planted three trees in a row on the west pavement. They hid the light blue front and the service doors of Teatro Palazzo 4. Two single lanterns stood on each side, and one of them stood 3.5 m from the link. The pass also put a 6.85 m twin lamp on the island, where the gold disc will go. All of these are gone. The site now has the fixtures seen in the rectified Q_8460 to Q_8498 frames and in film 21 Q_1164 to Q_1175:

| Fixture | Foot (x, z) | Kit | Source |
| --- | --- | --- | --- |
| Round, dense tree between the end of the raised walk's rail and the garage | −644.70, −633.20 | family 5, scale 0.86 × 1.20 | Q_8476, Q_8471 |
| Open tree behind the approach balustrade | −646.60, −651.20 | family 12, scale 0.85 × 0.95 | Q_8460, Q_8465 |
| Double iron lamp at the balustrade post on the raised footpath | −643.40, −648.60 | makeLantern 2, pendants square to the road | Q_8465 |
| Short, slender lantern by the yellow panels, east pavement | −632.75, −627.60 | makeLantern 0 | Q_8471, Q_8476 |

The positions are interpretations. They were fitted from the link's eight 2.406 m bays and its fascia band in the frames, the mapped kerbs and the two façades (912649427 west, 772373819 east). Expect about 1 m of error along the road and 0.5 m across it. The island and both junction mouths get no landscape fixtures.

## Construction

`placeNobili` in Landscape.cpp runs after all the other selection, thinning and site passes, just before `emit`. Placements elsewhere keep their order, spacing and thinning, so no other way changes. The pass:

* removes generic trees, palms and lamps between 2 m north of the split and the canal joint, within 12 m of the centreline on either side, plus any lamp on the island. Each one's collision solid goes with it, matched by its exact foot.
* removes low shrubs, tufts, beds and hedge pieces only within 1.6 m of a new foot.
* adds the four fixtures with the shared tree and lantern meshes. Each gets the usual solid: the trunk radius × 1.1 × scale, or 0.22 m for a lamp. Night pools come from the lamps' own `Lamp` triangles, so each bulb lights from its real head. No meshes, textures or resources are added.

Each tree takes the first of eight bearings, starting from its recorded one, at which its near crown stays clear in three ways. Nothing below 4.5 m is within 0.3 m of the carriageway. Nothing above 2.5 m is within 0.6 m of the link volume. Nothing above 0.3 m is inside either building ring.

`nobiligarden::present` enables the site only when all of the following match the map exactly, with each id appearing once: 256498987 (two nodes, 6.2 m wide, no bridge tag, named Corso Venezia), the canal bridge 256498983, both one-way arms, Qanat Quartier Drive through both island feet, and the 6-vertex Teatro and 17-vertex Nobili rings at their frontage nodes. A missing, duplicated, moved, retagged, opened or cropped way leaves the generic placement as it was.

## Verification

Run `bash tests/check-nobiligarden.sh` on Linux, about 40 s. It checks the guard against the real map, an empty map, ten damaged copies and a truncated file. It then builds the landscape twice: once on the real map, and once on a control map that differs only in a name tag the generic pass never reads. On the real map it checks:

* exactly the four fixtures in the site at their feet (to 1 cm), with matching solids and stats
* an empty island
* lamp lenses clear of the carriageway and at least 3 m from both fascia planes. The twin pendants span 2.2 to 3.2 m across the pavement at 4.8 to 6.9 m. The lantern head sits over its post below 4.6 m.
* tree clearances, all three crown bands and crown tops between 5 and 9.5 m
* no landscape geometry from 0.25 to 4.5 m over the carriageway
* identical instances, in the same order, and identical solids outside the site, compared with the control

The control keeps 6 generic lamps (one on the island) and 3 trees in the site. The full build has 6,553 lamps and 5,975 trees. `check-landscape` and `check-nobililink` still pass. NobiliLink's approach view shows the twin lamp in front of the link and the east lantern beyond it.

Not covered: Metal lighting, shadows and leaf density in the native frames. The lead handles Mac photography.
