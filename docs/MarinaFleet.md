# Porto Arabia marina fleet

The StreetLife layer builds the 18 designs once per level of detail and instances them at the mapped berths.
The private catalogue is in `src/MarinaFleet.hpp`. Hulls and fittings live in the boat section of
`src/StreetLifeModels.cpp`. Placement, lines and motion live in `src/StreetLife.cpp`.

## Shapes and references

The Porto Arabia survey frames `porto9/v01-1914.jpg` and `porto9/v01-1950.jpg` show how the black glazing sweeps
back under pale overhangs. The oblique view in `viva9/porto-arabia.jpg` and the overhead view in
`regis/aerial.jpg` show the variety of lengths, exposed stern decks and small launches between the yachts.
The designs take their proportions and fittings from those views. Berths are procedural.

| Public class | Nominal length | Designs |
| --- | --- | --- |
| 0 | 26–42 m | Tri-deck 42, navy tri-deck 36, raised pilothouse 30, silver explorer 33, timber dhow 26 |
| 1 | 18–24 m | Flybridge 24, charcoal flybridge 21, sport coupé 20, ivory flybridge 18 |
| 2 | 11–13 m | Express cruiser 13, centre console 11, grey walkaround 12, sport cruiser 12.5 |
| 3 | 6.5–8.5 m | Launch 8, teal bowrider 7.5, grey RIB 7, open launch 6.5, navy tender 8.5 |

Each hull tapers towards a raised stem and narrows aft. The larger motor yachts vary the rake of the screens,
setback between decks, open terraces, flybridge shade and mast. The explorer carries a tender on its lower aft deck.
The raised pilothouse has a navy canvas extension. The dhow has a raised timber stern, projecting stem and tyre fenders.
The launches keep their outboards, screens and distinctive bow covers, inflatable collar or T-top where fitted.

## Viewing distance

The animated near model rides the water inside 45 m. Heave, pitch and roll ease to zero over the last 10 m.
All four meshes of each design share their bounds centre and air draft. Each static band starts at the exact end
of the preceding one. Both animation and static culling use the three-dimensional distance to the transformed
bounds centre, including the eye height. The same paint tint and scale carry through the change of mesh.

| Class | Mid ends | Far ends | Distant ends | Triangles per distant boat |
| --- | ---: | ---: | ---: | ---: |
| 0 | 425 m | 850 m | 2,100 m | 110–197 |
| 1 | 315 m | 680 m | 1,900 m | 72–115 |
| 2 | 175 m | 515 m | 1,700 m | 54–66 |
| 3 | 130 m | 400 m | 1,600 m | 40–54 |

Mid and far distances scale with the individual hull, from 0.90 to 1.08 times nominal. The near and outer limits
stay fixed. This staggers changes along a row and keeps even the smallest tenders in range across the bay.

Near models include rounded rails, stanchions, cleats, fenders, boot stripes and underwater hulls. Mid models
retain boarding steps, terrace rails, window frames and radar gear on the big yachts. Far models simplify those
details to sloped surfaces and strips. Distant models keep the tapered hull, main deck, raked glass, roofs,
platforms and rig where fitted. Static models omit most submerged panels and use two-sided faces for thin parts.
No texture atlas, extra render pass or runtime asset is required.

## Mooring and movement

- Long floating pontoon edges over 26 m can take stern-to rows. The stern sits 1.5 m off the edge. Gaps between
  hulls are 1.0–1.6 m. The next berth avoids the previous three designs on that side before sizing and fit checks.
- Crossed stern lines and bow lazy lines attach to the scaled design's own cleats. Alongside boats attach at
  the bow and stern on the side facing the pontoon. The lines stay fixed while the hulls bob a few centimetres.
- The 96 m placement grid checks water, pontoon clearances, oriented hull boxes and reserved 11 m fairways.
  Swim platforms and engine cowls project at most 0.55 m before scaling, within the 0.60 m allowance at either end.
  The same launch lanes run 18 m beside a pontoon or 56 m outside a stern-to row.
- `Boat::type` remains the size class. The design and uniform scale stay private. `kit::boatDim` returns the first
  design in each class, respectively 42, 24, 13 and 8 m. The older class labels in the StreetLife test are historical.

## Reproducing the checks

Run these focused scripts from the project root in the Linux test lane. The normal `tests/run.sh` also discovers them.

```sh
bash tests/check-fleet.sh
bash tests/check-hulls.sh
bash tests/check-streetlife.sh
```

The fleet check covers the original three triangle caps per class, hull fit, clear water ahead of bows, map
occupancy and 400 seconds of launch paths. Set `FLEET_PPM` to an existing directory for its three contact sheets
and two approximate marina views. The hulls check covers all four meshes, projecting gear, raked windscreens,
sloping transoms, neighbouring yachts, handover and range. It calls the renderer's portable visibility code
on the moored fleet within 510 m of map coordinates (−600, 60). The StreetLife check measures the entire layer
at four camera positions and three times under the original 30 MiB and 100,000 visible-triangle limits.

The supplied map produced 838 moored boats (46, 99, 202 and 491 by class), 101 stern-to berths, 59 distinct
half-metre lengths and two launches under way. The overhead camera at 800 m collected all 614 boats in the sample,
including 395 in the smallest class. Their meshes took 37,395 triangles in 22 batches. The check found 31 neighbouring
pairs of large and medium yachts moored stern-to, each pair using different designs.

The Linux StreetLife check measured 25.94 MiB of geometry. Its opening frames counted 91,052 visible triangles at
Porto Arabia, 65,828 at key 1, 94,790 at key 2 and 76,760 at Qanat. These are CPU estimates for the entire layer.
The native renderer uses a tighter frustum and measures GPU time separately.

For the Metal comparison, repeat `reveal` and inspect the lower right row on pier 1056823208 near (−352, 91).
The four adjacent sterns should have different deck heights, widths and colours. Check the opposite quay
in `fleet`, `hotel` and `bearing`, then climb to 800 m over the centre of the bay. Compare the small launches
between the larger craft and watch for holes or doubled boats when descending through 45 m.
