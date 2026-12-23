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
- Below 4.6 m the closest vertex to any carriageway is 3.59 m from its edge. This includes
  slips 1029062025/6 and Street 201 (256499031, 256499042). Nothing crosses the drive.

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
- The near wing retains the folded ironwork, scroll collars, diagonal stay and lower stone pillar
  (2.46 m, panelled, moulded cap) from Q_0938/Q_0941.
- Colours: pier cream (0.842, 0.781, 0.652), caps and cornice ivory (0.905, 0.862, 0.752), recess shade, lion pale
  ivory stone (0.935, 0.912, 0.862) times occlusion. The masonry uses Stone and the iron uses Metal.

## Far return on Street 201

In Q_4168–78 the iron runs from the front of the tall pier towards the viewer. The reference frame is
the same as the [gatehouses](VeneziaGatehouses.md). These metres are relative to pier 1.

| Feature | Inward | Outboard | Above grade |
| --- | ---: | ---: | ---: |
| Tall pier fixing | −0.81 | 0.535 | 3.75 |
| Low pier fixing | −3.40 | 4.345 | 2.05 |
| Lower rail | | | 0.68 |
| Low shaft centre and cap | −3.57 | 4.925 | 2.80 |
| Garden step, inner end | −3.304 | 3.521 | 0.30 |

The upper rail falls 1.70 m over the span. Four plates and knee braces support the panel.
The 32 vertical pickets end in collared spears. A narrow stone edge surrounds the lawn behind the
iron. Two runs of low dusty foliage follow the corner in front, with space for the existing
lantern. The solid body uses the [clipped hedge tile](Hedge.md) and the tips use the leaf atlas
with small folded leaves in relief. Landscape still draws the separate rear bed and the lamp.

## Cost and bands
- 5 meshes, 8 instances, about 1.8 MB. One carved near mesh (about 30.1k triangles) is instanced at both piers.
- Near 0-55 m full detail; far 55-260 m coarse lion on a box pier (about 2.3k triangles); bare pier and lion block
  260-1500 m (48 triangles). Far bands are stretched onto the near bounds so the renderer's hand-over matches
  (LandmarksTest "LOD bounds"). The two wings have 1,602 and 4,057 triangles and are visible to 200 m.
- Field sampling (about 0.2 M samples near, 9 k far) runs once at world build; whole focused test incl. map, terrain
  and roads finishes in seconds.

## Contact (`src/VeneziaPosts.hpp`)
- The two tall bases use a 1.0 m round inside the plinth corner (1.24) and outside the shaft face (0.775).
  The near low shaft stays 4.3 m outboard. `lowPiers[1]` is the inner end of the far stone step.
  Landscape derives its lantern position from this end. Using the centre of the far shaft for that
  offset would put the lamp inside the retained tree's spacing radius. Its mapped position is further
  inboard than the filmed lamp. The front walk stays clear.
- `WorldObstacles.hpp` gives both low seats a 0.65 m radius and the original 2.46 m nominal height.
  The inner round covers the step on the driving plane. `houses::contacts` adds the middle of the step,
  the surveyed end shaft and eight touching rounds along the exposed iron. Seven more follow the near
  leaf, 0.30 m to the gatehouse side of the post line, from 0.86 to 3.70 m outboard. There is no solid curtain
  across the Corso or in the planting.

## Caveats
- The leaves are static. The far brackets are fitted to the masonry faces. The step under the hedge
  and the lawn outline are estimates constrained by the existing lantern, tree and walk.
- The lion is an original sculpt matched to the stills' proportions and pose, not a scan; fine carving (claws,
  individual whiskers, curl spirals) is suggested by shape and occlusion rather than modelled below 2.6 cm.
- Facing follows the survey axis exactly; the stills suggest both lions face the street, not each other.

## Checks
`tests/check-lions.sh` (VeneziaLionsTest): presence gating, mesh health, under 4 MB, band hand-over, instancing,
crown height and position within 0.55 m, cap height, facing, grade, carriageway and slip clearance, obstacle radius,
silhouette agreement between bands. `tests/check-venezialeaf.sh` checks the actual bracket positions,
pickets, cap, planted edge, splitter and paved surfaces. `tests/check-veneziagatehouses.sh` checks
the filmed iron span on Q_4173 and Q_4177 and drives into the leaf. `tests/check-veneziagarden.sh`
checks both lanterns, the rear beds and the sightlines. `tests/check-fixtures.sh` exercises the
player collision budget and driving starts.
