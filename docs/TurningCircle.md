# Ras Saihan turning circle (Isola Dana)

Owner files: `src/Roads.cpp` (head builder and footprint hooks), `src/TurningCircle.hpp` (private geometry and guard),
`tests/TurningCircleTest.cpp`, `tests/check-turncircle.sh`. No Motion, map, renderer, lighting, header or build change.

## What it is
The surfaced round head at the eastern end of the Ras Saihan causeway: OSM way 151514601 (stored reversed, so vertex 0 is
the end) and its `highway=turning_circle` node 1643270449 at (3266.99, -416.84). One landmark, not a generator: the road
layer builds it only when `turning::matches(map)` finds that way end, its approach vertex and the node within 6 cm, the
end is a dead-end chain, the approach is straight and level through the flare and no other carriageway comes within 33 m.
Any miss leaves a `turning circle 151514601 not built: ...` note and the old plain road end.

## Survey
Qatar Centre for GIS still `survey/udc12/georef/roundend.jpg` (930 x 949, centred 3265,-412, 115 m wide; 0.1237 m/px
across, 0.1361 m/px down since delivered in square degrees). Rings fitted off three quarters of the image, centre
(3264.75, -413.55). `turn.jpg` and `c10.jpg` agree on the form; only rounds13 tile 11 of the build views showed it.

| ring (from centre) | survey | built |
|---|---|---|
| asphalt pad, kerb face | ~19.3 m | 19.3 m |
| pale kerb and band | centred 20.25 m | kerb 19.30-19.54, pale concrete to 20.70 |
| pavers | between the pale rings | 20.70-22.50 |
| outer pale band | centred 22.85 m | 22.50-23.20 |
| dark planted verge | 24.5-26.8 m | 23.20 to 26.8, clipped 0.4 m inside the mapped land edge |
| light shore stone | 27.8-30.4 m | Terrain's rock armour from the land edge outward (unchanged) |

The ring-fit centre lies 0.02 m off the approach line; the head uses its projection onto the line, so it is symmetric
about the driven line. The OSM end node stays where it is, 3.98 m past the centre on the axis.

## Geometry
* Plain carriageway trimmed 30.19 m before the end node, at the flare tangent cross-section (along-axis -26.21 m).
* Pad: the 19.3 m circle plus two tangent entry flares of 10 m radius meeting the 3.1 m approach edges; star-shaped about
  the centre, built as scaled rings so it never folds. Its seam row is the chain's own seven asphalt columns with the same
  tints, and its outer ring is the kerb foot, vertex for vertex.
* Kerb, footway and verge ring: one strip from the left tangent round the far side to the right one. At the seam it is
  the approach edge row exactly (kerb, 0.3 m utility strip, 2.0 m pavers as the approach clips them, face to -0.25 m);
  over each flare the bands smoothstep to the round profile. The verge starts at zero width at the seam, sits at -0.05 m
  (Terrain land is -0.105 m) and drops a short face to -0.2 m.
* Gutter decal band continues round the kerb. No markings, island, furniture or planting objects are added; the centre
  line ends at the seam.
* Far LOD: pad matching the chain's three far columns, flat footway 3 cm under the detail top and the verge 1 cm under;
  the existing per-chunk farD handoff covers it.
* Cost: about 4,600 triangles, +0.23 MB; roads 96.81 MB of the 98 MiB budget.

## Footprint and API
* `RoadFootprint::onCarriageway`: the pad and flares join the cover as one polygon (0.5 m chords, under 2 mm inside the
  true kerb line), from 2 cm past the seam so the approach kerb probes stay closed. The approach segments still run to
  the node as before.
* `RoadFootprint::onPaved(x, z, margin)`: also true within 3.9 m + margin of the kerb face round the head.
* `pearl::turning::contains(x, z)` (TurningCircle.hpp, inline, map-free): true only on the widened asphalt of the head,
  flares included, from the seam on; false on the plain approach before the seam, the kerb and the footway.
  `turning::within(x, z, g)` grows it by g metres. Callers must hold `turning::matches(map)` (or the road layer's own
  guard) before trusting it on another map. Motion's onRoadXZ integration is the lead's.

## Tolerances
* kerb line vs `contains`: 2 cm (chord ring); far pad 1.5 m chords, under 1.5 cm sag.
* map guard 6 cm on the end, its approach vertex and the node; approach straight to 2 cm through the flare.
* verge 0.36 m minimum from the land edge (0.4 m along the normal); the land polygon is offset about 7 m east of the
  photographed ring, so the west verge is narrow and the east one full width.

## Checks (tests/check-turncircle.sh, lane test)
Guard, centre and node tolerances; `contains` at 180 bearings inside 19.2 m and outside 19.45 m, flare edges to 3 cm;
the stopped car 3.33 m before the node and a full-lock 5.9 m U-turn swept path on the pad. Footprint grid over the head:
no carriageway miss or extra, footway covered and nothing past it. Shifted and unrelated maps: no match, no footprint,
no head. Real build: Geo::validate, no hole and nothing but asphalt on the pad, seam closed, ring height and materials,
no doubled-up surfaces, far LOD coverage, material order outward on 57 bearings (asphalt, kerb, pale, pavers, pale,
verge), verge on land, winding and kerb front direction, every open pad edge on the kerb foot, and every seam vertex of
the ring with an approach twin. 1389 checks.

## Caveats
* Terrain's land polygon, not the photograph, bounds the verge; the shore was not moved.
* Visual check here was a software top view only; native frames are the lead's.
