# Street 201 upper façades

The four registered Street 201 elevations from video 02 set the spacing of the upper rooms. Each run uses the wall-plane marks in the upper half of the survey, at 24 pixels per metre with a five metre margin. The marks are fitted between the visible ends of each run on the existing map. Projecting slabs, foliage and vehicles smear in this projection. Balcony depth, bracket profiles and the obscured terrace returns are estimates from the oblique driving frames.

| Survey plane | Fit |
| --- | --- |
| Carnaval 5, 10711129 edge 1 | Four tiers of coral fans, rectangular attic lights, paired half-landing arches and five white balcony stacks. The last stack adjoins a largely blank pear-green wall with an arched opening and one hooded light per floor. |
| Gondola 3, 614021972 edge 0 | The blue canal face and the three-door corner gallery. The two western bays outside the visible run retain their previous finish. |
| Gondola 3, 614021972 edge 1 | Four powder-blue groups, including the three arches at the fourth centre. The rose section has a five-tier gallery and a wider three-tier gallery with five doors below the terrace. The stone parapet returns along both low edges. |
| Gondola 4, 614021971 edge 5 | Cream casings around narrow singles, pairs and triples, three projecting iron-railed stacks and a flared cornice with a low tile lip. The red finish and cornice turn onto the blind approach wall at edge 4. The Corso Venezia elevation at edge 6 retains its original bays and paint. |

The existing ground-floor modules still set all door and grille positions. The upper plaster runs on the mapped wall planes, without the former isolated painted projections. Cantilevers and deep window reveals supply the relief. The six trial E sRGB colours are local to these fits. The existing plaster gradients, room atlas, dark glazing and ground-floor palette remain in use.

## Integration

The private `CanalColours.hpp` is included by `Districts.cpp`. There are no new shared interfaces, assets, runtime steps or changes to map heights. The fit checks the way, ring and local registration so a small substitute footprint still uses the ordinary generator.

The shell carries the full cornice and mitred soffit. Upper bays switch at 52 and 204 m, with the final band ending at 1,100 m. Balcony rails share a turned near model and a pierced silhouette beyond 52 m. Each group shares its bounds across detail levels. Repeated curved dentils use a single instanced course out to 310 m.

## Linux geometry checks

`bash tests/check-canalcolours.sh` measures the placed indexed triangles at 25, 90 and 270 m. It checks room and arch counts, interior mapping, balcony centres and depths, pierced rails, plaster and cornice coverage, the upper step and parapet, podium bay counts, the Corso turn and small-map fallback.

Across 65 street and canal balconies, 1,528 samples along the outer lips at intervals of at most 25 cm gave a minimum 1.78 m horizontal gap to the nearest mapped Street 201 or Corso Venezia centreline less half its road width. The lowest projecting support was at y = 2.60 m in world coordinates. The check uses the map and district geometry. It does not measure the finished pavement surface or the native lighting.

| Districts on Linux | Before | Fitted |
| --- | ---: | ---: |
| Mesh bytes after exact reuse, all detail levels | 104,941,284 | 106,093,464 |
| Static placements | 135,087 | 135,232 |
| Qanat route unique vertices | 345,476 | 366,875 |
| Qanat route placements | 1,874 | 2,019 |
| Street 201 peak triangles across 24 views | 643,654 | 623,939 |
| Gate and Corso peak triangles | 647,113 | 627,629 |
| Peak triangles across 80 spawn views | 694,188 | 694,188 |

The district-only change is 1,152,180 vertex and index bytes and 145 placements with mesh reuse enabled on both runs. The lead handles the combined native resource and photographic comparison.
