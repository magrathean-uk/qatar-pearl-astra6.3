# Porto Arabia Tower 8 from the Gateway slip

At the first bend of G the long return and the slip frontage meet at the
numbered pier. In the map's original order these are edges 0 to 1 and 3 to 0
of way 548166244. The fit uses the two outward normals and accepts either
winding and any start corner. It requires one closed apartment way, the
mapped name, all four corners, ground level, 25 storeys and 110 m height.
Other sites and changed or split plans keep the shared district path.

## Reading the photographs

I compared the end and avenue rectifications in `elevations24/pair8.jpg`
and the four T08 sheets with 4K frames Q_7935, Q_7944, Q_7959, Q_7970,
Q_7986 and Q_7995. The corresponding `avenueBase24` renders and T08_0
through T08_8 show where the original repeated bays continued through the
turn. In particular, the street side had a much more open base and the
upper terrace and paired high lights were missing from the approach.

* Q_7959 and Q_7970 show eight broad balconies above the low arcade. The
  six end arches have two blue lights between pairs of deeper balconies.
  Two narrow window stacks sit on one side and three on the other. The
  outer terraces split into three openings at the bend. The far group
  has three heads over one continuous balcony.
* Q_7986 and Q_7995 show the four slip arches, narrow flanking lights,
  deep brackets, blind lower panels, grouped screens and the number 8.
  The balcony noses have stepped white courses and ribbed soffits. The
  corner post and strings turn across the shaft mitre.
* The darker gaps above the shoulders are open timber trellises. The
  square pavilion over the bend has two glazed sides sharing one room.
  Taller paired lights rise over the projecting centre of each elevation.

The rectifications give about 11 pixels per metre, 18 on the base sheets.
Road datum, parallax, tree cover and the oblique street face leave several
metres of uncertainty. The obscured entrance on the return, depths, colours
and upper setbacks are estimates. The map controls the height and footprint.
All of the existing floor pitches survive, including both loft floors.

## Geometry and range

The two walls use the existing podium, inset shaft and storey pitch. The
podium ends at about 16.7 m. Strings at 32 and 62.5 m divide the four,
eight and seven storey runs. The shoulder is at 89.2 m, the loft roof at
96.8 m and the lower pavilions reach about 104 m. The high copings meet
110 m. The two other walls, common roof slabs and basin lantern are retained.
There are no new map, texture, collision or runtime inputs.

Three- and four-storey meshes share the Marina bands at 46, 215 and 938 m.
Broad decks put the doors about 2.9 m behind the lip. The smaller lights
have 0.44 m reveals. Projecting edges, cut-ins, arch barrels, pier returns,
glazing and separated rafters remain at distance. The grilles, number,
arch linings and alternate rafters end at 683 m. Repeated piers, courses,
arches and timber sections use scaled instances.

## Portable checks

Run `bash tests/check-marinaeight.sh` on Linux. An optional output
directory adds isolated CPU views including the T08_3, T08_5 and T08_7
inspection poses. These views omit the native lighting, traffic and foliage.
The test casts first-hit rays through the placed, indexed triangles,
including a sideways ray into the jamb and eight sight lines from G. It
compares the two retained sides with an identical site whose name has been
changed to select the shared model. It exercises changed metadata, a moved
corner, a duplicate way and reordered points.

| Band sample | Shared Tower 8 triangles | Fitted Tower 8 triangles |
| ---: | ---: | ---: |
| 20 m | 65,026 | 65,181 |
| 145 m | 25,234 | 37,545 |
| 245 m | 12,774 | 18,788 |
| 450 m | 12,032 | 18,046 |
| 800 m | 11,360 | 14,658 |
| 1,200 m | 4,918 | 10,326 |

The table holds every part at the stated distance. With normal per-object
culling the 4K district pass measured 355,236 triangles at G, 698,503 at
Qanat Quartier plus 225° and 699,620 at Corso Venezia reversed. On this
integration the district total is 108,840,492 mesh bytes and 137,836
objects, up 192,744 bytes and 672 objects against the shared model.
