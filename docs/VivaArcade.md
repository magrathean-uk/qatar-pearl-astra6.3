# Viva Bahriya 12 to 15

The four identical crescent elevations have a dusky rose gate, nineteen rows across a shallow bow and four tall arches below the curved coping. At their corners two slim arches repeat at each landing and turn towards the side street. Two octagonal galleries step in to the smooth rose dome. VB6 to 11 keep their separate lattice crowns.

## Registration

The private Districts kit takes one placement frame from the long north edge of each eight-point map way, ordered east to west. The four IDs run from 548158176 at VB12 down to 548158173 at VB15. The guard matches all eight points, a single closed apartment outline, a zero base, 25 levels and 110 m source and mapped heights. A split or changed building uses the normal Districts path.

The plinth follows all eight mapped edges down to −0.25 m. The existing recessed west arrivals at 12 and 13 keep their service-way cuts, landings, lighting and 5.27 m lintels. No new ground access or external paving is required. Above the shared datum, the front corners pull in over two small terraces. The stepped rear remains on the map.

## Survey and interpretation

Drive 23 frames Q_8934, Q_8938 and Q_8942 show the shaft, portals and west return against the next house. The VB12 north 8940 and VB13 north 8932 rectifications give four near-equal openings across the centre, separated by three narrow piers. The VB13 west 8938 and cap 8934 rectifications show the narrow paired slots and two stages of arched openings behind the parapet. The north-up aerial confirms four round cupolas on octagonal bases. The lateral drift in the tracked points is excluded from the placement. No frame or satellite pixels ship.

| Feature | Height above street in metres |
| --- | --- |
| Great arch, sill to head | 5.27 to 14.78 |
| Rose entrance coping | 20.32 |
| Nineteen gallery rows at 3.5 m | 18.75 to 85.25 |
| Corner parapets | 93.46 |
| Four-light screen coping | 95.55 |
| Lower and upper octagons | 95.40 and 100.68 |
| Dome and finial | 108.30 and 110.00 |

The rear window spacing, obscured lower walls, recess depths and unseen sides of the drums are estimates. The architectural pieces are local geometry, shared by all four sites. Only the irregular walls and roofs enter the world-space chunks.

## Integration

Include `VivaArcade.hpp` privately in Districts, construct one `vivaarcade::Kit` with the scene and `storeVariants<2>`, then call `build(w,ring,arrival,lib)` for single-piece buildings immediately after the arrivals fitter. A true return consumes the whole building including the roof. Apply the separate hook patch before running `bash tests/check-vivaarcade.sh` on the Linux stage. Refresh the lighting and horizon bakes after integration.
