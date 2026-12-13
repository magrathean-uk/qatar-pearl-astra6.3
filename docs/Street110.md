# Street 110 at the western portal

Hayr Umm Al Shawaheen has one mapped travel line on each side of a planted divider. The 3.10 m lane width previously doubled as the width between kerbs. The driver photographs put the incoming carriageway between 5.8 and 7.5 m. The model uses the following fit to the driver survey and the wide19d comparison. The endpoints are modelling choices within that estimate.

Distances are metres in `marsa_span::point(s,d)`. Increasing `s` heads towards the bridge. Positive `d` is on the driver's right going in.

| Section away from junctions | Incoming kerb positions | Incoming width | Outgoing kerb positions | Outgoing width | Divider |
| --- | --- | ---: | --- | ---: | ---: |
| Shop straight | +1.08 to +7.36 | 6.28 | −7.24 to −0.96 | 6.28 | 2.04 |
| Bend at s = −120 | +1.03 to +7.71 | 6.67 | −6.30 to −0.74 | 5.57 | 1.77 |
| Plaza straight | +0.99 to +8.04 | 7.05 | −5.40 to −0.52 | 4.88 | 1.51 |

The outer approaches blend in from s = −228 to −219. Both kerb lines taper from −143 to −98. Junction returns flare beyond the table. The westbound travel line moves in towards the palms, so the outgoing shoulder narrows through the bend. The ring and cross street still connect across the breaks in the divider. The existing stone passage begins at −38.6.

## Construction

* [Street110.hpp](../src/Street110.hpp) fits the rendered road frames and lamp positions to the same kerb lines. [Roads.cpp](../src/Roads.cpp) uses those frames for the ribbons, junction mouths and road footprint. The map, lane widths, traffic paths and driving graph retain their original coordinates.
* [MarsaPlaza.hpp](../src/MarsaPlaza.hpp) joins the actual straight and curved road edges to bound three low grass beds and the two existing crescent planters. Each median kerb is 140 mm wide with a 120 mm face. The paved footway stays on the shop side. Along the planted shop stretch the lawn reaches 5.40 m beyond the incoming kerb and 3.75 m beyond the outgoing kerb, narrowing into the existing drives.
* Frames Q_4962, Q_4971, Q_4995 and Q_5007 informed the edging and channels. Two 75 mm ochre lines sit beside each 270 mm median gutter. The outer channel is 440 mm wide. Three transverse courses span each road over 510 mm at s = −199 and −144. These interrupt the lengthwise channels and lines. The original rose road surface stays at grade under the 5 mm gutter details and 10 mm paint.
* [MarsaPalms.hpp](../src/MarsaPalms.hpp) keeps the original palm and shade tree locations. The clipped hedges sit on the new beds, with shorter end widths on the curved noses. One shade tree has a narrower crown and the pink beds sit further back inside the shop hedges. [Landscape.cpp](../src/Landscape.cpp) positions all 13 verge lamps on turf or paving before registering their solid footprints.
* The near and far ribbons share the same edge rows and chunk bounds. Their visibility ranges meet at 1,100 m. One continuous mesh carries the planted beds, shop verges, gutters and paint across that transition.

## Portable regression

Run `bash tests/check-street110.sh` on Linux from the project root. It intersects the uploaded road triangles at both distances, checks the road footprint, shop accesses, materials, gutter breaks and work area, and measures actual solid radii and lower planting against the asphalt. It also checks that each far road chunk has a matching near chunk at the same visibility centre. The existing Marsa plaza, palms, paving and arrival checks cover the ring, stem alignment, driver and passage.
