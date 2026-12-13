# Street 110 showroom forecourt

Press **J** and look right between the projecting Rolls-Royce gallery and the walking gardener. A white LC300 stands slightly below the footway. The short chained row ends before the walker. A separate leaning post and a pair of planted urns mark the nearer return.

## Fit to the film

I compared the design and training views, Q_4985 to Q_4997, and the earlier gallery and shutter captures. Distances below are metres in the [avenue frame](MarsaPalms.md). The multi-frame fit gives useful horizontal stations, but its vertical datum is low here. The feet use the rendered Street 110 section and the private paving.

| Part | Survey | Installed |
| --- | --- | --- |
| Eleven posts | s −128.08 to −111.87, d 7.46, height 0.94 | Same stations and height, 1.621 spacing. Centres follow the kerb face plus 0.35, d 7.935 to 8.180. This moves them in by 0.475 to 0.720. |
| Entrance post | s −133.825, d 9.279 | −133.83, 9.28. The post leans 0.112 rad towards the kerb. The centre of its foot sits 13 mm into the walk to seat the high edge. |
| Entrance urn | −135.281, 9.299 | −135.55, 9.48. The shift of −0.269 along and +0.181 across brings it out from behind the existing lamp in Q_4986. |
| Other urns | Approximate from the visible returns and frontage | Near corner −139.65, 9.33. Gallery side −132.45, 13.58 and −128.72, 13.59. Far return −110.65, 10.93 and −110.74, 13.51. |
| White LC300 | Tail about −122.5, nose −117.5, centre d 10.45 | Centre −120, 11.30, nose along increasing s. The 0.85 shift towards the shop keeps even the near mirror behind the pavement. Measured body and trim span −122.494 to −117.497. |

The pavement ends at `street110::section(s,true).outer + 2.24`, y 0.154. The apron meets that edge without covering the public walk. A 0.31 m rolled stone edge descends to the clay pavers at y −0.089. Flush ochre strips, a bevel, the showroom edge and raised end returns share the same indexed surface. The returns close below the terrain. Nothing modifies the lane, kerb or driving height.

The black row follows the 1.5% crossfall. The 105 mm radius shoes sit 2 mm into the walk. The closest clearance to a lamp footprint is 0.181 m. The ten catenaries hang 0.301 to 0.778 m above the paving. Four alternating open oval links form each of 14 equal-arc sections per span. At 15 m the same joints carry a light six-sided strand, culled at 112 m. Only the 12 posts and six heavy pots have round contacts. The chains add no collision wall.

## Integration and ground checks

`MarsaForecourt.hpp` recognises the Street 110 approaches and plaza, the retail corner of way 489870255 and the adjoining service drive 489870257. Landscape installs the private meshes before the Venezia houses and West Garden. Motion adds a single ordinary style 1 booking after the random pass and before the hotel valet cars. The existing position-based paint, synthetic plates, wheels, two detail bands and parking collision grid are unchanged. WorldObstacles appends the hard fixtures. There is no per-frame update or new asset.

The nominal tyre contacts are at s −118.495 and −121.345, d 10.430 and 12.170. The existing parking survey omits Landscape, so it sees the base at −0.105, 16 mm below the tyres. The focused check intersects the installed apron itself. It checks a nine-point patch at each wheel and the actual lower vertices of the parked tyre mesh. The carcass is flush. The stock shoulder blocks project 0.5 mm into the surface.

On Linux run `bash tests/check-marsaforecourt.sh` from the source root. Set `MARSACOURT_VIEW_DIR` to an output directory for the three optional PPM views. These use the vehicle test rasteriser, which draws opaque leaf cards and approximates materials. Use Metal for the final cutouts, reflections, light and motion.

The test also compares the original parking and moving streams with the gallery ID removed in memory. It drives J into the plaza twice, once with the default traffic and once with seed 7 for an oncoming car. It checks the animated crew over 25 seconds, then probes the LC300 and a hard post separately with traffic disabled.

The six templates add 56,640 bytes and 305 static placements including both chain bands. The counts below are for the private geometry in the 1280 × 720 CPU views. The car uses the existing vehicle meshes and is included in the pixel counts only.

| Frame | Forecourt triangles in view | Post pixels | Chain pixels | LC300 pixels |
| --- | ---: | ---: | ---: | ---: |
| Q_4986 | 7,684 | 2,913 | 361 | 11,228 |
| Q_4989 | 6,280 | 4,751 | 637 | 18,733 |
| Q_4995 | 12,808 | 9,636 | 1,743 | 5,237 |

At Q_4986 the car spans (934, 463) to (1073, 562), about 23 px right and 14 px below the film estimate. The real kerb and lamps remain visible. The raised walk masks some near tread at this low eye position and one lamp overlaps the row from Q_4995. The clearance to the pavement is 0.162 m, to the gallery 1.055 m and to the nearest forecourt furniture at least 1.92 m.

## Native comparison

From the built app folder, use the earlier survey poses to compare the entrance, full row and close links. The camera is fixed for these shots. Check the regular J windscreen separately.

```sh
pearl="./The Pearl Qatar.app/Contents/MacOS/Pearl"
out="$CLEAN_DEV_BUILDS/marsa-forecourt-shots"
mkdir -p "$out"
"$pearl" --eye -1076.126 1.180 -74.124 108.039 5.000 --vfov 25.471 --size 1280 720 --haze --sun -.68 .268 .69 --shot "$out/4986.png"
"$pearl" --eye -1070.070 1.160 -72.114 108.179 5.050 --vfov 25.471 --size 1280 720 --haze --sun -.68 .268 .69 --shot "$out/4989.png"
"$pearl" --eye -1058.583 1.170 -68.249 108.529 5.350 --vfov 25.471 --size 1280 720 --haze --sun -.68 .268 .69 --shot "$out/4995.png"
```
