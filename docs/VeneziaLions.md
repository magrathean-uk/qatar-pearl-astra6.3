# Venezia lions

Twin carved lions on tall cream piers framing the mouth of Corso Venezia (Street 213) where it leaves Street 201.
Owner: Landmarks (`src/VeneziaLions.hpp`, one include and one `venezia::build` call in `src/Landmarks.cpp`).
Contact data for the core: `src/VeneziaPosts.hpp`.

## Placement
- Survey: lion crowns and caps triangulated from eight calibrated drive 01 frames (lead). Near pier base
  (-305.12, -956.62), far pier (-292.32, -972.11); lion crowns at y 7.19.
- Bases sit on the TerrainField grade (-0.105 at both); the plinth is sunk 0.30 m so it meets the grade all round.
- The pair faces the street along the perpendicular of the pier baseline, (0.771, 0, 0.637), yaw 2.261 rad; the
  carved snout leads the head 0.54 m towards Street 201, so drivers on 201 see the lions in profile as in Q_0938/Q_0945.
- Generated only when `venezia::present(map)` finds Corso Venezia 256498978 ending at the mouth node
  (-302.14, -965.29) and both slips 1029062025/1029062026; any other map gets nothing.
- Clearance (test): no vertex below 4.6 m on a carriageway; nearest mapped carriageway edge 3.59 m away, which is
  also the margin to the slips 1029062025/6 and Street 201 (256499031, 256499042). Nothing crosses the drive.

## What is built
- Tall pier, 1.55 m shaft on a 1.75 m stepped plinth: sunk recess panel on all four faces, astragal, fluted frieze
  (11 flutes a face), heavy stepped cornice to 2.08 m, blocking cap at 5.44 m above the base.
- Lion: seated upright, sculpted as a signed distance field (haunches, belly, chest, straight forelegs with elbows,
  four-toed paws, hind paws, tufted tail wrapping forward along the slab, mane core and mantle, flame-shaped locks
  following the mane surface with tucked curl ends and ragged lengths, a ruff of curls framing the face, beard locks,
  brow, snout, nose pad and nostrils, whisker pads, cheeks, chin, mouth line, eye sockets, ears) on its carved slab.
  Polygonised with surface nets at 2.6 cm (near) and 8.5 cm (far), gradient normals, ambient occlusion baked into the
  vertex colour from the field, so curls and mane cut-outs shade dark in their crevices. Fitted uniformly (x0.943) so
  the crown meets the surveyed 7.19 m.
- Outboard of each tall pier: a wrought iron gate leaf folded back (stiles, rails, swept top, spear-headed bars,
  scroll collars, diagonal stay) and a lower stone pillar (2.46 m, panelled, moulded cap) as in Q_0938/Q_0941.
- Colours: pier cream (0.842, 0.781, 0.652), caps and cornice ivory (0.905, 0.862, 0.752), recess shade, lion pale
  ivory stone (0.935, 0.912, 0.862) times occlusion. All Stone material except the iron (Metal).

## Cost and bands
- 5 meshes, 8 instances, about 1.5 MB. One carved near mesh (about 30.6k triangles) is instanced at both piers.
- Near 0-55 m full detail; far 55-260 m coarse lion on a box pier (about 2.3k triangles); bare pier and lion block
  260-1500 m (48 triangles). Far bands are stretched onto the near bounds so the renderer's hand-over matches
  (LandmarksTest "LOD bounds"). Gate wings 0-200 m (1.6k triangles each).
- Field sampling (about 0.2 M samples near, 9 k far) runs once at world build; whole focused test incl. map, terrain
  and roads finishes in seconds.

## Contact (`src/VeneziaPosts.hpp`)
- `venezia::present(map)`, `venezia::posts` (base centres on grade), `venezia::postRadius = 1.0`: inside the plinth
  corner (1.24) and outside the shaft face (0.775). Also `lowPiers` and `lowPierRadius = 0.65` for the lower pillars,
  which stand 4.3 m outboard, off every route; registering them is optional.

## Caveats
- The black street lamps beside the lower pillars belong to Landscape and are not drawn here.
- Gate leaves are static and folded open; their exact real hinge side could not be resolved from the stills.
- The lion is an original sculpt matched to the stills' proportions and pose, not a scan; fine carving (claws,
  individual whiskers, curl spirals) is suggested by shape and occlusion rather than modelled below 2.6 cm.
- Facing follows the survey axis exactly; the stills suggest both lions face the street, not each other.

## Checks
`tests/check-lions.sh` (VeneziaLionsTest): presence gating, mesh health, under 4 MB, band hand-over, instancing,
crown height and position within 0.55 m, cap height, facing, grade, carriageway and slip clearance, obstacle radius,
silhouette agreement between bands. `tests/check-landmarks.sh` stays green with the pair added.

## In the driving scene

The [arrival survey](ArrivalSurvey.md) supplies the pair of pier centres. The four stone bases have contact bodies in the same fixture set as the signs and lamps. The two tall piers have a 1.0 m contact radius and the two outboard posts have 0.65 m. The lane filter retains all four. The leaves of the iron gates are folded away from the street. The garden planting has its own contact bodies.
