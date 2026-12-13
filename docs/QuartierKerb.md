# Street 201 at Marina Quartier

The two east drives turn off way 256499042 at its shared nodes with 772666893 and 772666894. The lowbeam19 taper19 views show a fold next to the amber board and a point in the carriageway at the two paddles. In Q_0949, Q_0954 and Q_0956 the stone follows the bend and the planted ground runs up behind it.

## Construction

The 4.76 m and 3.02 m links to the opposite junctions are too short for the usual cut on the outside of each mouth. A kerb following that cut ran into the drive. On the inside bends the wide pavement offset went through the centre of curvature and folded back.

* The road builder keeps the original nodes, cuts and opposite edges. It suppresses the six affected corner runs and the garden side of the three short ribbons. The two outer returns meet the next street tangent and the driveway edge. The original diagonal bounds the new sector of carriageway in both detail levels and the road footprint. The inner returns keep their original eight segments.
* The pale stone is 190 mm wide through the bends. It ties into the existing 240 mm stone at each end. Turf starts on the rear edge or at the foot of the stone and falls to the edge of garden 1035999942 at −55 mm. The three weighted stands sit on the existing land pavers at −105 mm. There is no raised pad under them.
* Footway 772666895 has a 2 m walk and 120 mm edging. All four kerbs drop across it, meeting the road at zero and the walk at −18 mm. The edges of the warm entrance paving and the walk are split into the road ribbon. Its material remains `Asphalt` for the driving surface and road paint checks. The pavers under the signs retain their own material.
* The four returns are enabled together only when the mapped garden, walk, street, driveways and adjoining three-arm junctions match. Other sites use the ordinary builder. No public interface changes.

## Reproduction

Run `bash tests/check-quartierkerb.sh` on Linux with `assets/pearl.map`. It samples the actual world-space near triangles, excluding the distant road copy and paint. The kerb check follows the rear edges of the stone caps and looks for an exact join to turf or the low stone back. The control crosses the unmodified street south of the driveways. The test also builds with an empty map.

| Probe | Before | After |
| --- | ---: | ---: |
| Free kerb ends within the window, including six exits | 22 | 6 |
| Multiple road surfaces at a sample | 488 | 0 |
| Base exposed outside the two sign aprons | 7,280 | 0 |
| Road mesh bytes across the map | 101,981,304 | 101,998,440 |

There are 110,400 grid samples, 16,743 lane samples and 2,660 path samples. All 60 vertices of the two give-way markings sit over the road. The largest change of bearing between adjacent cap edges is 16°. Across the 49 turf joins the largest height difference measured 25 mm behind the contact edge is 7.5 mm.

Run `bash tests/check-marinastaff.sh` for the actual weighted feet, pad, attendant and clearance checks. The native stills are a separate integration check.
