# St Regis arrival drive

The last section of Via Marsa Arabia Way lands at station 188.6 m, Y = 0 on both carriageways. The small circle climbs across its southern side. From there the arrival takes the first four segments of 770048373 and the S bend of 1115136740 to the drop-off. The plateau is at +12.45 m.

## Survey

The local Q drive ties 99 cameras to the bridge with a 4.7 cm median fit. The eye positions in `arrivalCourt18.txt` are approximately 1.23 m above the road. The tie constrains the relative climb. Absolute levels and the heights of the unfilmed side streets are estimates. World coordinates are metres east, up and south. The road levels below are rounded, with the near-level court treated as one continuous landing.

| Camera | X | Z | Road Y |
| --- | ---: | ---: | ---: |
| Q5196 | -752.96 | 32.10 | 0.00 |
| Q5208 | -739.55 | 41.54 | 0.65 |
| Q5220 | -722.24 | 53.28 | 1.61 |
| Q5232 | -703.43 | 64.68 | 3.90 |
| Q5244 | -680.79 | 68.65 | 6.32 |
| Q5256 | -659.36 | 57.19 | 8.93 |
| Q5268 | -640.57 | 50.86 | 11.02 |
| Q5280 | -631.40 | 55.88 | 11.93 |
| Q5292 to Q5340 | -620.58 to -600.38 | 63.07 to 58.37 | 12.45 |

The aerial and `solvedGrade18.png` show the driven line swinging south of the mapped lane. The flared deck carries both lines. Cubic interpolation of the two edges controls the bend, with a shared transverse slope across the lower circle. The cream ramp, pale transverse courses, dark scuppers, charcoal pavers and limestone inlays follow the dashcam views. Each inlay replaces part of the driving surface. Retaining faces run down to Y = -0.25 m. There is no road-layer rail, post, fountain, planting, hotel or paving beyond the outer court arc.

## Layout for adjoining work

| Location | Centre X, Z | Lane radius | Island kerb radius | Outer radius before flares |
| --- | --- | ---: | ---: | ---: |
| Lower 1043268025 | -725.30, 39.60 | about 11.1 | 6.40 | 15.60 |
| Upper 1043268022 | -607.50, 68.40 | 12.0 | 7.50 | 16.50 |

The 0.36 m kerbs rise 0.14 m. Leave the lower island inside R6.04 and the upper island inside R7.14, allowing a little clearance for the polygon chords. The nominal lower centre level is +1.20 m. Follow its sloping rim for the planting edge. The upper outer arc is flush for the forecourt fan.

`loadMap` moves only the 14 upper ring vertices and three coincident way ends. The source map, ring direction, node order, road IDs, tags and hotel footprint stay intact. The main entrance meets vertex 0 at (-617.892, 62.400), 1526267542 meets vertex 13 at (-613.500, 58.008), and 1115136741 meets vertex 11 at (-601.500, 58.008). The main and western approaches share an apron starting at (-637.25, 41.99), Y = 11.018.

Both 1043268024 and 1043268023 meet the tilted lower circle. Roads 1320827346 and 770048375 taper to grade before their next junctions. The remainder of 770048373 descends to the level joint with 770048376. The northern approaches descend via 1115136741 and 1526267542 with 1320827335. Both reach grade 12 m before their respective junctions with 770048375. The five street handoffs use the same cut on the raised and ordinary meshes.

## Height and footprint

Include `RegisDrive.hpp` and use `pearl::regis`. Inputs use world X and Z. The input Y is ignored.

- `sample(p,y)` returns true and writes the road level for a point on the drive, including the two-metre level run-out at street joins. It interpolates the same triangles as Roads.
- `height(p)` returns the level or zero outside. Use `sample` to distinguish a level street from an island or garden.
- `contains(p,margin)` includes horizontal clearance from the road edge. The default margin is zero. Allow `kerb` as well as the radius of any fixture.
- `edges()` returns immutable world polylines along the outer top of each kerb. The carriageway is on the left when following a line. Closed island lines repeat their first point. Open lines stop at the flush forecourt or a road handoff. No line crosses a mouth.
- `upper` and `lower` are centre positions with nominal Y. `innerUpper`, `outerUpper`, `innerLower`, `outerLower`, `kerb` and `lift` are in metres. `graded(id)` recognises the eleven affected ways.

Place the garden, rails and posts from the exposed edges. Generic landscape offsets follow the narrower map lanes, so check any automatic roadside lamps and roundabout planting separately before adding bespoke fixtures.

## Integration

Apply the accompanying `motion-integration.patch` to `src/Motion.cpp` before the portable check. It samples both closed circles and the split ways at their actual smoothed positions, with at most 2 m between graph samples on these ways and the paired bridge. At shared mouths, direct surface queries prevent the previous height hint from snapping the player to a neighbouring grade. No route selection or traffic policy changes are needed.

Run `bash tests/check-regisdrive.sh` on Linux with the map and patched Motion. The test compares the loaded map with the raw records, checks every shared road node, probes the near and far meshes and drives the real Motion player with the generated road barriers. It exercises the measured arrival, return, full laps of both circles and three side-road routes. The separate span, roads and road-faces checks cover the surrounding network.
