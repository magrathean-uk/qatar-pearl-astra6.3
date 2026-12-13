# Marina Drive residential court

The [registered aerial](MarinaDriveSurvey.md) shows a long lawn, a narrow pale walk with a dark parallel strip, green ends and two banks of perpendicular parking. The [villa plans](MarinaVillas.md) leave the inside of the loop clear. I used the two overhead crops to interpret the ends and short links, and [the survey points](ref/MarinaDrive.csv) for the lawn, its rim and both vehicle approaches. The road fit has 0.79 m RMS residual. The gate views show the distant houses. They do not resolve the paving, planting species or individual markings here.

I modelled the dark strip as short turf, with warm stone borders, sand-coloured paving and a slightly cooler parking apron. I inferred the six links, finish, levels, individual stall positions, paint wear and wheel traces. The tightest section is the north-east bend, where I pulled the rim in to leave the full stall depth. The largest distance from a survey corner to a corresponding mesh vertex is 0.50 m on `plantInner` and 1.04 m on `plant`. Both parking rows break across the full north-south extents of `westCut` and `eastCut`.

## Surface and access

The carriageway is at zero. The Roads mesh has a 120 mm kerb, a 240 mm cap ending at +124 mm, then a 2.00 m footway including a 300 mm utility strip. Its rear edge is at +154 mm. The measured edge follows the rendered chords and junction fillets. At the service spur a short dropped section meets a level corner 26 mm higher. One triangular stone face closes that difference in the first 180 mm of the return.

The court starts at the back of that walk. A 1.32 m eased slope descends to the +16 mm parking plane. The dividers occupy 100 mm strips cut out of the paving. The internal walk rises to +124 to +133 mm with lowered links through the contrasting strip. The centre turf reaches +182 mm. The apron, lawn and stall grids share one mesh. `TerrainField` samples its triangles.

The existing road-facing kerb continues across the parking approaches. A vehicle entering a stall must mount that 120 mm kerb at low speed and traverse the walk. Flush entry would require a separate Roads change. There is no extra ramp on the asphalt or over the walk. This pass changes no driving physics or collision geometry.

## Parked-car handover

Include `MarinaCourt.hpp` and call `pearl::marinacourt::bays(map)` once during placement. It uses only the shared types and standard library. Empty means the survey no longer matches. Each `Bay` gives `centre` in world metres at tyre contact height, `yaw` in radians facing the lawn, `width` of 2.75 m between divider centres and `length` of 5.50 m. The order is west north to south (10 then 13), then east north to south (11 then 15). Use the supplied y directly. Generic parking logic sees unclassified land here because the map contains no parking polygon.

The checks cover a centred 5.30 by 2.00 m body. At that size there is only 100 mm to spare at either end. Recheck the corners before adding any offsets or yaw variation. Occupancy, reversing, vehicle selection and collision belong to Motion.

## Registration and checks

The measured joins depend on the exact ordered nodes and tags of loop 1035752408, one-way ring 1320148234, service spur 1320148233 and approach 1320148235. Land ring 13 must enclose the site. A new feature through the buffered site or an enclosing replacement footprint suppresses both the surface and the bays. Remeasure the rear edge if Roads changes its sampling or widths.

On Linux, run `bash tests/check-marinacourt.sh` and `bash tests/check-terrain.sh`. The focused test checks real road triangles, support and dividers, the survey, changed maps, the height field and the public Terrain build. The court adds 186,468 bytes in 3,135 triangles. Terrain totals 57,270,840 bytes (54.618 MiB) on this branch. The 252.14 m junction with the existing walk matched to within 0.1 mm at samples spaced at most 120 mm apart. This measures the mesh join only.
