# Large road underpass (Pearl Boulevard under the Abraj roundabout)

Owner: underpass worker (wave 8a). Code: `src/RoadsUnderpass.hpp`, called from the tunnel mesh path of `src/Roads.cpp`.
Checks: `tests/check-underpass.sh` (lane test, Linux) and `tests/check-roads.sh`.

## Scope
Ways 151542337 and 162348035 (both carriageways, either direction). Lane geometry, deck profile, heights, collision,
footprint queries and the shader ABI are untouched. The datums stay as before: trench run below -0.2 m, cut-and-cover
roof where the road is below -4.6 m, soffit -0.50, roof top -0.02, open parapet top +0.90, wall back 0.35 m beyond
the edge (Terrain keeps clear to edge + 0.4). Car park drives, service tunnels and the other mapped tunnels keep the
plain wall and roof (`heavyTunnel` in Roads.cpp).

## References, and what each supports
- Outside of the island passage (survey tunnel8a v02-0114, v02-0119; abraj f3220, f3227): cream concrete parapet with
  panel joints, two light horizontal rails above the coping, paved footway at the foot. Used for the open trench walls,
  coping, rails and the portal headwall.
- Lusail connector to The Pearl (v02-0014, 0049, 0054, 0059, 0064): flat ceiling with panel seams, a raised walkway,
  pale cladding with a graded lozenge pattern, lamp rows high on the walls, ceiling-corner cable tray. Only the generic
  parts (walkway, cladding courses, lamp rows, tray, studs) are used inside the Abraj passage. The lozenge motif belongs
  to the connector and is not applied: nothing shows it at Abraj, and no lettering is invented anywhere.

## Profile (per side, from the carriageway edge outward)
Kerb face 0.20 m, walkway (pavers) 0.80 m inside the roof tapering to zero over 8 m from each portal, battered barrier
toe to 0.95 m above the road (0.12 m batter), light tile cladding to 3.2 m with a course line and tension joints every
3 m, painted concrete upper band, 0.25 m cap seam cove to the soffit. Open trench: same kerb and toe, retaining-wall
panels with joints every 6 m, cream coping to the original 0.35 m wall back, rails at 0.30 and 0.56 m on posts every
3 m. Ramp tops are closed with an end cap. The wall face only moves outward, so nothing enters the carriageway.

## Ceiling, light and shade
Flat soffit in five columns: warm edges along the lamp rows, slightly darker crown, a graduated darkening over the
first 25 m inside each portal (vertex tint), transverse joints every 10 m. Luminaires (Metal housing, Material Lamp
lens facing down) sit on the upper wall under the cove at 3 m spacing in the first 24 m from each portal and 6 m
beyond, from 8 m inside (after the walkway taper), only below a real ceiling and only where the housing is beyond the
edge and its underside at least 3 m above the road. Lamp lens tint (1.0, 0.80, 0.52) emits through Pearl.metal's
`m==Lamp` term (base x 1.37 added). The housing top (-1.04 m) clears the roundabout bridge soffits (-0.95 m).
Luminous kerb studs every 6 m, a cable tray on the right wall and a conduit on the left, under the lamp row.

## Portals
Headwall at the exact -4.6 m crossing (interpolated, not the next map row): concrete lintel from the soffit to
+0.58 m, cream coping projecting 0.06 m to +0.94 m (4 cm above the wall coping, no coplanar overlap), top and back down
to ground, ends closed, two rails across. The run inserts the portal twice (open and covered profile at the same
place) so the wall top steps exactly at the headwall instead of sloping into it.

## Merges
Where another carriageway lies within 0.9 m of an edge (probe of the road cover), that side gets no wall and the
ceiling stops at the edge. Not exercised at Abraj; it keeps the profile usable for other tunnels later.

## Budget
Road layer geometry 94.6 MB against the 95 MB cap in check-roads (93.9 MB before). The underpass adds 13,280
triangles: 2 runs, 4 portals, 148 luminaires, 140 studs, 127 rail posts. Rows are shared between segments; rows are
every 4 m inside and 8 m in the open trench (segments are straight between source rows). Fine fixtures (lamps, rails,
studs, tray, joints) go in the markings sink (culled at 650 m), structure in the detail sink.
The Lusail connector and the other primary tunnels would need roughly another 6 MB at this density; they stay plain
until the road budget is raised.

## Checks (tests/UnderpassTest.cpp)
Synthetic dive-and-climb run: one run, exactly two portals at the -4.6 m datum, ends at the trench lip, monotonic, slope
continuity of the resampled heights (< 5 cm), lamp spacing and symmetry, no vertex in the traffic envelope, lamps under
the ceiling, finite unit normals and valid indices, triangles per metre. Real map: runs, portals, lamps, studs, budget,
no lamps outside the Abraj passage, no fixture or cladding vertex over the asphalt within 4.05 m of it (flush road
furniture excepted), every lens under a ceiling or cove, continuous walls on both sides of both ways (1,340 samples, 0
gaps). `UNDERPASS_PPM=<dir>` writes four software views (portal-east, inside, lamps, portal-west).
