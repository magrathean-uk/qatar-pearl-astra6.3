# St Regis arrival terraces

`regispodium::build` runs after the Marsa span in Landmarks. It needs the fitted
map and `RegisDrive.hpp`. The road match and the hotel's six footprint anchors
must both pass. Smaller map extracts and unrelated buildings receive no kit.

## Joins and levels

The road owns the grade, physical driving surface, kerbs, barriers, two rings
and the radial courses on the upper one. The apron meets the two flush arcs
of that ring at Y 12.45 m, radius 16.50 m. Its short stone fillet follows the
same 60 and three facets, closing to zero at each kerb nose. A change to the
road sector resolution or end angles needs the same change here and a rerun
of the seam probes. The fountain and eagle interiors stay empty for the
monument meshes, including the reserved radii of 6.04 m and 7.14 m.

The splayed slab extends under the limestone walls and past the recessed
glazing, including 3.4 m behind the signed arch. Its north tongue and main
body stop independently against the edges of the descending service road.
The gallery bridges that gap. Both galleries, four end towers and four square
canopy plinths bear on the apron. This is visual support for the architecture.
It adds no wheel contact surface or new barriers.

The dark setts share the road's Pavers colour and world UV scale. Three
overlapping squares form the interlaced limestone bands. Inlays, transverse
joints and the narrow wall reveals partition the same surface, with no raised
paint or second floor beneath the bands.

## What the cameras constrain

| Reference | Fit |
| --- | --- |
| Q_5196 to Q_5232, P_0862 to P_0875 | Open inner lawn, splayed shoulders, paired iron standards, eight arches per bay and white posts on dark feet |
| Q_5244 | Warm return wall, inset horizontal grille and a planted terrace with its corner near X −660, Z 69 |
| Q_5256 to Q_5268 | Falling side roads, low clipped planting and small trees in front of the north gallery |
| Q_5296 to Q_5318 | Blush scored stone, bronze bowls beside the canopy, flowering trees and pale faceted planters at the entrance |
| Q_5323 to Q_5340 and the Qatar aerial | Rows of bays, open aisle between the galleries and the geometry of the paving |

The camera solve fixes the road and landing. The layout of the planting,
individual pots, rear slopes, widths of the inlays and separation of parking
from moving traffic are visual estimates. White delineators follow the outer
shoulders to leave the full driven lanes open. The continuous lawns use the
actual outer kerb top polylines. Tree and hedge roots sample those triangles
after grading. The iron panels use three pre-sheared variants and residual
roll to meet successive kerb heights without visibly leaning on the climb.
The existing Leaves atlas and clipped hedge tile provide the foliage. No
survey image, private texture or extra lighting is required at runtime.

## Vehicle placement

Suggested vehicle centres in metres at Y 12.45. Yaw follows the engine
convention, in degrees here. These are inferred parking positions. None
creates a car, painted bay or sign.

| Location | Yaw | (X, Z) |
| --- | ---: | --- |
| North wall | −151.5° | (−595.65, 42.62), (−592.93, 44.10), (−590.20, 45.58), (−587.48, 47.06) |
| East wall north of lobby | −81.3° | (−582.34, 53.52), (−582.83, 56.68), (−583.31, 59.84), (−583.79, 63.01) |
| East wall south of lobby | −76° | (−591.67, 90.37), (−592.45, 93.48), (−593.22, 96.58), (−594.00, 99.69), (−594.77, 102.79) |
| South-west gallery | +113.7° | (−626.77, 79.21), (−628.10, 82.23), (−629.42, 85.26) |

The following centres reserve space for the urns and their crowns. Allow at
least 1 m from each centre to the vehicle envelope.

| Location | Planters (X, Z) |
| --- | --- |
| North and east returns | (−583.40, 45.70), (−597.10, 39.50), (−581.30, 50.00), (−581.80, 65.75), (−583.50, 70.70) |
| Lobby and south return | (−585.60, 76.10), (−588.60, 87.85), (−592.70, 106.25), (−603.60, 101.00) |
| Canopy and galleries | (−605.15, 86.92), (−619.27, 82.89), (−627.00, 74.63), (−612.20, 41.00) |

## Portable checks

Run `bash tests/check-regispodium.sh` on Linux with the fitted map loader.
The test includes the header first. It checks the site guard, finite valid
triangles, bounds, memory, wall and plinth support, both sides of every flush
facet, grass contact, raised rail feet and crests, the 13 pots and 16 proposed
5.44 × 2.24 m parking envelopes. The envelopes are checked against the
apron, road and pots. The parking model owns final vehicle clearances.
`bash tests/check-landmarks.sh` separately clips the assembled landmarks
against the mapped lane prisms and measures shared view budgets.
