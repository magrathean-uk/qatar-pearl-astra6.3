# Porto Arabia Tower 9 from the slip

The long wall faces the slip. The short end appears behind Tower 8 on the
drive from G. These are edges 3 to 0 and 0 to 1 in the stored order of OSM
way 548166243. The fit requires a single closed apartment footprint, the
mapped name and four corners, ground level, 25 levels and a height of 110 m.
The starting vertex and winding can change. A split, moved or retagged
building falls back to the shared district model.

## Reading the drive

I used film 23 and the [boulevard registration](BoulevardDrive.md). The
5 m marks on `T09-registers-slip.jpg` and `T09-registers-end.jpg` give
approximate heights. I compared `pair9.jpg`, the Avenue 8027 and End 8008
base sheets and the original 4K frames against the Tower 8 first pass and
avenue renders. The map sets the footprint and overall height. Parallax,
camera height and the different depths of the walls leave several metres
of uncertainty in the vertical registration.

* Q_7984, Q_7995, Q_7998 and Q_8004 show the end emerging from behind
  Tower 8. Beside the corner stack of square windows there is a much
  smaller vent, a broad recessed balcony and a slim light on the inner
  pier. Dark glazing alternates with blue reflections. A string crosses
  the end seven rows above the podium and returns around the corner.
  The far half of this end stays partly hidden. Its second broad stack
  repeats the visible one. The unseen wall beyond it keeps its old design.
* I attributed the round lantern to Tower 9. From Q_7974 through Q_7980,
  Q_7987 and Q_7992 its axis stays within about 20 pixels of the first
  broad balcony stack in the 3,840 px frames. The gap to the edge of the
  nearer Tower 8 trellis grows from about 30 to over 120 pixels. The drum
  meets the step in the eaves. Its exact setback is an estimate. The
  existing twin hip on the basin side remains in place.
* Q_8016, Q_8022 and Q_8027 show three outer window stacks on the left
  and four on the right above the stepped centre. The lowest gallery has
  three arches either side of two narrow lights. Four more arches flank
  two wider lights above it. The centre pair rise a storey higher, below
  a recessed vertical slot. Two raised hoods project over rounded sills.
* Q_8016, Q_8019, Q_8027 and Q_8033 distinguish the two-light stair,
  blind niche and parking screens from the taller rooms. Eight arches
  sit above the slip podium. The raised 9 sits over the largest arched
  grille. A short balcony and perforated panels turn past the number.
  Trees hide parts of the lower parking mouths. Their depth, the widths
  of the screens and the paint colours are estimates.

## Construction

`MarinaNine.hpp` is private to `Districts.cpp`. It uses the existing podium
datum, shaft inset, penthouse plan and 4.118 m pitch. The podium ends at
17.62 m. The main ledges sit at 34.10, 46.45, 54.69 and 58.80 m. The
shoulder at 95.86 m carries the two-storey loft. The outer eaves and
soffits share a mitre over the surveyed corner. The dome and finial stay
inside the 110 m envelope.

Recesses are cut into the masonry. Typical lights sit 0.43 m back and
the broad doors sit 2.47 m behind the slab edge. Four- and five-storey
units share the district ranges at 46, 215 and 938 m. The last band keeps
the apertures, projecting decks, hoods and open lantern. Small grilles,
knees and balusters end at 215 m, close trim at 683 m and arch heads at
1,100 m. The opposite walls, common slabs and water-side crest follow
the existing residence path. There are no new textures, collision shapes,
map edits, lighting inputs or public interfaces.

## Portable checks

Run `bash tests/check-marinanine.sh` on Linux. An optional output directory
adds isolated CPU views and two paired views with Tower 8. These omit
native lighting, traffic and planting. The test casts first-hit rays
through placed triangles, including sideways rays into the jambs and
upwards rays under the mitred eave. It also checks the site envelope,
reordered and altered ways, both retained walls and the crest.

At the exact G spawn, Tower 8 hides the 13 sampled central balcony edges
and doors on Tower 9. All 13 read separately from the registered Q_7995
pose with both towers present. Each row below holds every object at one
distance, comparing the original shared residence with the fitted one.

| Distance | Shared triangles | Fitted triangles |
| ---: | ---: | ---: |
| 20 m | 60,985 | 50,437 |
| 145 m | 21,193 | 21,057 |
| 245 m | 9,766 | 9,216 |
| 450 m | 9,718 | 9,168 |
| 610 m | 9,718 | 9,168 |
| 800 m | 9,430 | 7,808 |
| 1,200 m | 3,926 | 3,823 |

On the integrated baseline the complete district build uses 106,988,232
mesh bytes and 138,209 objects, an increase of 372,540 bytes and 373
objects. With per-object culling the 4K opaque pass measures 354,686
triangles at G, 686,685 at Qanat Quartier plus 225° and 692,852 at
Corso Venezia reversed. The 80-view district pass peaks at 692,852
triangles and 819 batches. The 24 Street 201 views peak at 624,787
triangles.

## Finishing the stonework in daylight

I used 18 registered views of the slip road under the measured afternoon light, with the same camera for each paint trial. The views in drive 23 were Q_7953, 7956, 7962, 7974, 7980, 7995, 7998, 8001, 8004, 8007, 8010, 8016, 8019, 8022, 8025, 8031, 8037 and 8043. The native 1664 × 936 renders had the old indirect recess cache disabled throughout.

I tried nine finishes. A dark control isolated the four changed stone colours by their effect on each pixel. I required a change above 16 code values in all RGB channels against the first finish, discarded one pixel around the boundary and sampled the corresponding warm, unsaturated surfaces in the drive. A bright sky, moving foliage and dark glass in either shot can bias a direct comparison. To reduce their effect I compared the 15th, 35th, 50th, 65th and 85th percentiles of each CIELAB channel and averaged the five Euclidean distances within each view. All 18 views have equal weight.

The mean distance fell from 11.22 to 3.56. The median across frames fell from 11.09 to 2.97. The average of the median Lab colours was (41.5, 4.2, 4.3) in the drive, (36.9, 12.6, 9.7) at first and (41.0, 4.3, 4.2) with the new finish. These are fit measurements on this drive. The rectangular openings and the darker edge of the stonework still show a narrower brightness range than the film. The ray test checks the stone colours at each of the four supported stack tint scales.

I ran the seven Linux checks for Towers 8, 9 and 12, the marina, trim, reuse and the combined districts. The peak over 80 measured district views stayed at 692,852 triangles. The local build records are fitRose25, fitRose25b, towerProof25 and towerSuffix25. The first three geometry checks ran before a misspelt fourth script name stopped that command. The second command ran all four remaining checks.
