# Street 201 park verge (Qanat Quartier opening)

The park side of Street 201 (way 256499053, east of the carriageway, next to garden 1035999941) now matches the survey
frames Q_0870 to Q_0894, video 02 at 1017 s and the approved driver mock: turf from the pale kerb at kerb-top level, one
narrow dusty cross path at the beacon crossing, and one continuous pale walk down the park on the mapped way 771916787.
The artificial rose walk from `buildKey1Park` (about 14 m off the axis, with two link paths) is gone.

## What draws what

- Roads (`src/Roads.cpp`, `lawnStrip`): on Street 201 rows and the driveway corners off it whose footway backs onto the
  garden, the footway and its utility strip are replaced by Grass at the same kerb-top height (kerb 0.12 m plus the old
  cross-fall). The turf stays level 1.2 m past the old footway line (the palms stand 5 to 7 m off the axis, docs/VergeSurvey.md),
  then a grass bank falls 1:2.5 to a toe at -0.07 m, just under the park lawn (-0.055) and the paths (-0.018). The bank
  stops 0.15 m short of the mapped walk and of any carriageway; where the walk swings in to the footway line at the south
  end the turf narrows to give way to it. The kerb, gutter, grates and the road footprint are unchanged; service covers are
  no longer placed on the turf. Ends of the turf get a grass end wall.
- Cross path: way 771916803 (road node to the walk at the beacon, z about -791). Roads inserts rows on both band edges and
  lays a 1.5 m pale crushed-stone (Sand) band across the turf and bank; Terrain draws the rest of the way in the same tint,
  starting where the road footprint ends, so no path sits under the asphalt.
- Terrain (`src/Terrain.cpp`): ways 771916787, 772666886 and 771916803 are painted pale dust (`verge201::kDust`); the walk and
  spur keep the Pavers material at -0.018 with no white edging.
- North of z = -821 (`verge201::kNorthZ`) the road climbs onto the Qanat deck and the footway continues over it, as the crest
  tests require. The apartment (west) side and the measured west corner keep their footway.

`src/Street201Verge.hpp` holds the ids, dimensions, colours and small geometry helpers (garden ring, walk distance, cross
offset, verge profile). Header only, portable C++26, no shared header touched.

## Checks

`tests/check-lawnstrip.sh` (lane test) builds Terrain and Roads on the real map and asserts: turf and kerb-top level on 98 %
of park verge samples (actual 571 of 571), no coplanar surfaces that could shade differently, no steps over 6 cm per 0.5 m,
the dusty cross band unbroken with turf 1.2 m either side, the apartment-side footway intact, no rose walk left, the mapped
walk pale and never buried by the bank, ground under each surveyed fixture within tolerance, and the roads budget under 98 MB.

Ground at the surveyed fixtures (fitted foot height in brackets): nearest palm 0.00 (0.15), palm behind the beacon 0.38
(0.39), palm with pale base 0.79 (0.65), far trunk 1.44 on the crest footway (1.08), street lantern 0.21 (0.13), beacon 0.14
(0.11), sapling -0.05 (-0.08), path lantern -0.05 (-0.08).

## Caveats

- The park lawn itself stays flat at -0.055; north of the beacon the real ground rises with the road, so the bank grows to
  about 1.4 m by z = -820 and is steeper where the walk is close. The black bin by the walk (fitted 1.08) stands on the walk
  at -0.02.
- Where a junction corner run overlaps the arm's last row by a few centimetres, the two turf layers use world-mapped UVs and
  a position-only tint, so they shade identically.
- RoadsTest's first-corner wedge heuristic counts turf as open ground; it reads 46 cells against its cap of 60 (HEAD 40).
