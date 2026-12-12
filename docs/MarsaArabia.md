# Marsa Arabia Island

The east pools face the closing camera at `(-160, 110, 260)`. The three staggered lanes and the separate pool between the wings should read on opposite sides of the nearest tower. From `(-587, 163, 534)`, look for the scalloped lagoon on the lobby axis, the smaller west pool and the stepped landing. From the bridge the planted entrance circle leads to the bronze falcon and the domed hotel entrance.

## Reference and fit

I used the supplied [St. Regis Marsa Arabia Island brochure](https://pub-mediabox-storage.rxweb-prd.com/exhibitor/products/exh-1803b3e8-3240-4b2a-b3e2-24b54b06d05d/product-documents/pro-43b56a40-f29d-4051-ad99-91f3492785f5/da1c5cc9-d884-4d96-a62f-3126240eccb9.pdf) and the following local comparisons.

| Source | Used for |
| --- | --- |
| `survey/regis/page7.jpg` | Master plan, entrance, main drop-off, pool shapes, cabana groups, padel courts and open west parking |
| `survey/regis/aerial.jpg` | South elevation, gallery, domes, pool colour, planting and two lower pontoons |
| `page5.jpg`, `page24.jpg`, `page36.jpg` in the same survey | North terrace, bronze falcon and rose dome, slatted shelters and waterside furniture |
| [Drive 01, Qatarlife](https://www.youtube.com/watch?v=tE02YjCLSuM&t=2004s), 33:24 to 33:42 in the local copy | Sloping entrance lawn, galloping bronze horses on inclined struts, ivory name stone and palms by the service road |
| `filmstage9/regis11` | Existing ground plan, hotel massing, bridge approach, east and pedestrian views in `groundplan.png`, `hotel.png`, `via.png`, `east.png` and `foot.png` |
| `filmstage9/sunset11/sCR04.png` | Closing shot, scale and overlap of the wings |

The entrance is on the left of the plan. Its position relative to the west wing and the tips of the two south wings fixes the handedness. I placed the origin midway between points 2 and 3 of the mapped hotel, way 876258916, counting from zero. This gives world `(-625.075, 0, 130.14)` with local +x along the frontage and local +z out to the jetty. The rotation into world space is about +22.09° using the engine yaw convention.

The mapped service loop 770048376 runs between the south gallery and the main pool. The crescent stays on the hotel side and the beds, shelters and lagoon stay on the shore side. The north pool also sits outside a mapped service lane. The promenade continues past the shore end of the landing. I kept the existing entrance tree and planted its surround where the footage shows a fountain. Pool dimensions, roof fittings, shelter counts and planting are visual estimates fitted to the available space.

## Implementation

`regis()` passes its existing footprint and roof height to `arabia::build` after building the hotel. The 33-point footprint guard still selects the existing fallback. Returns 10 and 12 share one pergola and roof light to avoid overlapping the two pairs. No changes to the building envelope, map, navigation, collision, renderer or shared interfaces are needed. All geometry is generated in C++20. No image files or texture samples from the survey or footage enter the build.

The stone terraces rise 0.215 m above street level. Tile and coping contain the pool surface at 0.294 m. A single triangulated surface grades from blue to turquoise with small normal variations. The existing glossy `Paint` material receives light and reflections. The renderer reserves `Water` for the sea at −1.50 m. The jetty has piles, ramps and low floating steps.

The palms, shrubs, pairs of daybeds, cedar shelters, bronze horses and roof lanterns share meshes. The near and far palm, shelter and bed meshes use matching bounds with transitions at 158, 149 and 111 m. The entrance lettering drops out at 83 m. The remaining geometry is grouped by court. The additions occupy 2,393,052 bytes of vertex and index data in 23 meshes with 585 static placements including the alternative detail levels.

## Focused checks

`tests/check-regis.sh` is discovered by `tests/run.sh` on the Linux test lane. It validates the mesh winding, normals, atlas coordinates, island and roof bounds, landing, all eight water features, furniture contact with paving and the integration into `regis()`. Projected triangles must clear the mapped carriageway widths by 1.5 m below 5 m, keep the western parking area open and leave the footways clear below 2.35 m. The companion `tests/check-landmarks.sh` checks the integrated landmarks against graded road geometry.

The focused visibility check uses the engine's 3840 × 2160 culling and batching code. These figures cover the added grounds and roof detail alone.

| View | Triangles | Batches | Instances |
| --- | ---: | ---: | ---: |
| Closing camera | 68,212 | 18 | 358 |
| South aerial | 68,212 | 18 | 358 |
| Driver 65% along inbound bridge 618658227 | 76,309 | 19 | 343 |
| Distant control | 576 | 1 | 1 |

The Linux CPU projections used the mapped roads, terrain and landscape for sightline checks. They approximate the materials and omit the rest of the skyline. The native film render is the reference for reflections, sunset lighting and temporal stability.
