# Pearl Boulevard motor showroom

[BayShowroom.hpp](../src/BayShowroom.hpp) replaces the generic three-storey block opposite the clock. Districts accepts only the single closed car showroom relation 13938788 with its original eleven points, tags for building and use, zero base and nominal 10 m map height. The comparison allows either winding and any starting corner. Moving even the short east chamfer, splitting the relation or changing the recorded height leaves the usual Districts path in place.

## Survey and model

The west corner at (−1285.93, −264.20) is the origin. Local X runs 21.07 m along the first frontage, with positive Z towards the clock. The next faces step back 5.75 m and 9.68 m from that line. The stone plinth retains all eleven world-space corners. The entrance steps, suspended canopy and free end of the frame project into the forecourt.

I used film 21 frames Q_0538 to Q_0541, especially the full-size showroom crops at 0539 and 0540, and checked the oblique views in film 23 at Q_1292 and Q_1317. The aerial nissan22 supplied the roof outline and central roof light. The plan and sparse cloud in bayPlan21 and bayCloud21 informed the following estimates.

| Element | Height above street |
| --- | ---: |
| Display floor | 0.205 m |
| Canopy centre | 5.16 m |
| East terrace | 11.32 m |
| West parapet | 11.90 m |
| Top of pale frame | 16.25 m |
| Roof light bars | 16.48 m |

The cloud supports the main parapet and a crown around 15 to 16.6 m. The two floor heights, return elevations, loading doors, plant and interior layout are inferred. The display uses a static blue and teal field from the 0539 sequence. The NISSAN letters have folded returns. The small Infiniti oval has an open centre above the name visible in Q_1317. I omitted the small bilingual dealer text on the central wall.

## Rendering

The deep display bays use reflective opaque glass at the back and on the returns, with dark seals, silver mullion caps and high spandrels at the front. This gives the display cars real parallax. The three cars instance the same plate-free saloon as [Street 110](MarsaShowroom.md). Its lowest tyre vertex sits on the plinth. Low strips under the transoms and door head use the existing Lamp material and create no street-light emitters. The signs use plain Sign UVs. The glass rails are above the night window tint range.

The shell and plinth remain to the district horizon. The nearest fittings stop at 142 m and the cars and rail posts at 156 m. Side and rear windows exchange full frames for flat panes at 166 m using shared bounds. The main lettering, entrance trim and curtain mullions stop at 471 m. All instances are static. The map, baked height inputs, traffic, collision geometry, public interfaces and renderer are unchanged. The references add no runtime assets.

## Linux verification

Run `bash tests/check-bayshowroom.sh` on the portable stage with the real map. It checks all 22 orderings, failed registrations, plinth corners, road clearances, car grounding, night-light collection, sign UVs, exposed finishes, recess depths, lettering and absence of the previous tile roof, shop atlas and awnings. Optional `BAYSHOWROOM_CAPTURE` names a directory for eight CPU projections, including two approaches, door and rear views. These isolate the building and use approximate cameras. They exclude other layers, traffic and Metal lighting, so native noon and dusk appearance still needs the integrated view.

The isolated kit uses 12 meshes, 378,984 bytes and 108 placements. At fixed detail ranges of 45, 185, 520 and 1,100 m it submits 11,434, 3,224, 898 and 822 triangles respectively before frustum culling. Minimum tested vertex clearance to a mapped road centreline less half its surveyed width was 1.797 m.

| Districts on the full map | Previous | With showroom |
| --- | ---: | ---: |
| Mesh bytes after reuse | 106,987,020 | 107,173,944 |
| Placements | 134,548 | 134,468 |
| Peak triangles in 80 views | 698,204 | 698,204 |
| Peak batches in 80 views | 787 | 787 |

The stock `bash tests/check-districts.sh` measured both versions. The focused comparison obtains the same baseline by substituting another non-empty shop tag on this relation alone, preserving the previous retail style. Net cost is 186,924 bytes and 80 fewer placements.
