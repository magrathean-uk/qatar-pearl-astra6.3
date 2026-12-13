# Porto Arabia Tower 11 from the G drive

The twin lancets face west-south-west towards Tower 10. In the stored
order of OSM way 548166245 this is edge 0 to 1. Edge 3 to 0 is the
shorter, shaded wall along the slip. The raised 11 is on the end, just
short of the common corner. The later round lantern belongs to Tower 12.

## Reading the two elevations

I used drive 23, the [boulevard registration](BoulevardDrive.md) and the
local 4K survey. I checked the two T11 register sheets and `pair11.jpg`
against the individual frames. The map fixes the parcel, 25 levels and
110 m roof height. Camera perspective, the separate planes of the bays
and the occluding towers make the register marks approximate.

* Q_8065, Q_8078 and Q_8082 show the left wing and the crown emerging
  from behind Tower 10. Two pointed openings meet over a thin central
  column inside a larger pointed cut. The higher fins carry tall blue
  doors, curved balconies and stepped tips. Two lower pointed lights
  and a square window step down towards the corner above a pergola.
* Q_8097, Q_8107 and Q_8113 separate the projecting centre from the
  two flanking gallery stacks. The end wings widen from two punched
  lights over five rows to three over seven and four over six. A row of
  round heads finishes the shaft. The centre bows out a storey above
  the first string. It has two groups of three lights and a pair of
  arched openings at the top. The small side panes are often much
  darker than the central sash.
* Q_8122 and Q_8130 show the slip side in shade. Broad galleries have
  small openings in their piers. Three narrow bays step forward below
  the belt and the parking screens sit under a line of openings.
  Above roughly 50 m the angle and obstructions hide most of this
  elevation. I continued the exposed divisions and used the end's
  round heads on the recessed attic. Screen spacing, reveal depths,
  colour and the hidden parts of the podium are estimates.

## Geometry

`MarinaEleven.hpp` is private to the district builder. The fit requires
one closed apartment way with the mapped ID, name, level count, height,
ground datum and four surveyed corners. Either winding and any start
corner work. A moved corner, split way or changed building falls back
to the shared residence. The two other walls, common roof slabs and
both representations of the existing basin lookout stay on their
original paths.

The model follows the skew parcel and the existing 2.13 m inset. The
podium ends at 17.01 m. The residential floors are about 3.91 m apart.
At the end, the outer arch projects 1.04 m beyond the shaft, the
inner pair springs from 0.12 m and the glazing sits 2.14 m behind the
shaft. The fins reach 108.49 m. The original lookout reaches 110 m.
The projecting bow has two differently oriented faces, chamfered sides
and a closed soffit. The gallery doors are 2.64 m behind the projecting
floor edges. Piers, soffits and window returns intercept the afternoon
sun. The apron under each upper opening is solid.

Repeated glazing, decks, small vents, arch heads, shutters and cornices
share meshes. The district transitions are at 46, 215 and 938 m, with
shared mesh IDs where the next range has the same geometry. Close
joinery and small metalwork give way to simpler openings at distance.
The sill, roof outline, double lancets and actual gallery depth survive
the last transition. There are no image assets, map edits, camera
overrides, new navigation barriers or public API changes.

## Portable checks

Run `bash tests/check-marinaeleven.sh` on Linux. Passing an output
directory adds CPU views of both elevations, the corner, the crown
and five registered drive poses with Towers 9 to 12. These isolate the
buildings and omit native lighting, trees and traffic.

The test casts rays into the placed triangles at four distances. It
checks the two arch planes, window recesses, projecting ends, gallery
supports, colour changes, roof closure and rays towards the afternoon
sun. It compares the original lookout meshes and transforms, samples
the retained walls and exercises the site guards. Twelve end-wall
probes clear Tower 10 in stages. Three are visible at Q_8064, seven at
Q_8076 and all twelve at Q_8094. Rays to the Tower 12 dome at Q_8118
and Q_8130 reach the same surface with and without the nearer towers.

Holding every part at one distance gives these triangle counts for
the isolated building. The distant version keeps the deep openings
and stepped roof, so its cost at 1,200 m is higher than the shared
residence.

| Distance | Shared | Fitted |
| ---: | ---: | ---: |
| 20 m | 65,242 | 46,504 |
| 145 m | 23,470 | 23,406 |
| 450 m | 11,276 | 10,992 |
| 1,200 m | 4,878 | 7,790 |

With per-object culling, the 4K opaque pass measured 354,402 triangles
at G, 686,401 at Qanat Quartier plus 225° and 692,678 at Corso Venezia
reversed. The 80 district views peaked at 692,678 triangles and 835
batches. The complete district measured 107,428,008 mesh bytes and
138,533 placements, increases of 439,776 bytes and 324 placements on
the Tower 9 baseline. These figures use the existing Tower 10.
