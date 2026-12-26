# The Pearl gateway and hotels

Call `pearl::buildLandmarks(scene, map)` once during world assembly. It appends static meshes and instances, leaves earlier mesh IDs intact and needs no frame update. Compile `src/Landmarks.cpp` with the existing C++26 world. The other Landmarks files are private headers. There are no new assets or runtime dependencies.

## Ownership and placement

| Mapped feature | Geometry |
| --- | --- |
| 539858476, Tower 121 | North side of the approach, two raised 121 marks |
| 548147178, UDC Tower | South side, wine enamel and raised UDC marks |
| 1034237765, Gewan Gateway | Two stone pylons, stays, saddles and parapet ornament. The northern back stays reach the coping of 1050980426 |
| 10705010, Marsa Malaz Kempinski | Coral arcades and loggias, two open vehicle portals, terraced pavilions, domes, finials and Qatari flags |
| 876258916, St. Regis | Ochre wings round the open arrivals court, inset balconies, triple-light screens, timber shades and corner lanterns |
| 1265637402, Hilton | Asymmetric 38-storey tower, curved projecting balconies, inset end bays, rooftop screen and modelled letters |

The source footprints are from the shared [OpenStreetMap extract](map.md). Districts owns the separate eastern office and retail wings 539858477 and 489891797 and the Hilton car park 1044780487. Roads owns the Gewan road surface, soffit, parapets, top rail, ramp walls and abutments. The landmark fascia fits to the outer faces of the existing parapets. The little curved brass bars fill the gap under the rail.

[Survey.md](Survey.md) supersedes the older pedestrian crossing description. Both towers reach 201 m. There are nine podium levels, seventeen banded levels, a sign level, ten upper levels and five below the mechanical crown. The signs occupy the west and adjoining boulevard elevations at about 116 m. The glazing wraps the corners. Both lower plans narrow unevenly to leave space at the service lanes. No portrait, billboard, invented script or video image is used.

The pylon footing stations are 78 m and 190 m along the mapped deck. MotionRoad's 88 m and 174 m are retained as grade controls. The second grade control sits directly over road 901746793. At each footing the arch is normal to the deck, the clear road portal is 9.44 m wide and the upper moulding reaches about 43.8 m above local ground. Each of the four fans has ten stays on each side. The cable ends follow the curved coping while each loaded span is straight. The north end uses a different pitch to clear the ramp joint. The clock faces are static.

## Reference and interpretation

I used the approach photograph, drive 03 from 52:55 through 54:15, the f3186 to f3220 survey sequence, drive 01 around 11:55, 13:00, 20:50 and 33:30, and the Hilton aerial in drive 08. These are original models. The surveys give the alignments and overall dimensions. Individual window depths, the hidden elevations, roof terraces and finial profiles are visual estimates.

The palace uses the observed tall base and five upper tiers, with the main wall around 31 m instead of the map's six-storey 21.4 m estimate. Two projections in its 88-point outline cover service drives 771886317 and 771886321. Their side arches span those drives. The north-west return is set back at the end of service spur 718313709. At St. Regis the 33-point exterior encloses roundabout 1043268022. The inner return follows the arrivals court, leaving the ring and both approach roads open. Recheck these fitted details if the footprint order or the road profiles change.

## Portable checks

`bash tests/check-landmarks.sh` is discovered by `bash tests/run.sh`. It uses the real map, checks individual buildings and combined append behaviour, validates indexed meshes, atlas gutters and bounds, projects the cable ends onto the actual ways and clips triangles to the mapped carriageways. The clearance volume extends 4.9 m above the surface with a lateral margin. A second volume protects the Gewan deck and walking area from duplicate geometry. Frame counts use the production CPU visibility code and include only the opaque landmark pass.

For an optional geometry review in the integrated checkout, set `LANDMARK_VIEW_DIR` to an output directory on the Linux lane. This also compiles Roads and the existing portable vehicle rasteriser and writes PPM views. The CPU sheets show the models and roads alone. They approximate the glazing, omit the remaining city layers and do not reproduce Metal lighting or lens distortion. Compare the two approach poses in [Survey.md](Survey.md) and the key 2 and 7 views during native integration.
