# Abraj Bay, Pearl Boulevard

The four apartment towers are a single private Districts kit. The original [Abraj Bay brochure](https://abrajbay.com.qa/uploads/documents/downloads/10.pdf) provides the sea elevation on PDF sheets 4 and 10, oblique views on sheet 5, the lobby on 11 and plans on 12, 17, 22 and 29. The road side comes from worldDrive23 frames Q_1292, Q_1311 and Q_2071, deckOriginal21 Q_0536 and the [clock survey](ClockBasin.md) Q_4791 and Q_4818. These are visual references only. No image, video, imported model or extra texture goes into the build.

## Registration

| Map way | Tower | Approximate width × depth | Open crown |
| --- | --- | --- | --- |
| 876258891 | 1 | 47.53 × 32.07 m | West |
| 876258905 | 2 | 46.33 × 32.97 m | East |
| 876258908 | 3 | 41.19 × 32.51 m | West |
| 876258909 | 4 | 47.40 × 29.59 m | East |

The local 46 × 32 m model has its narrow bow at −X. Its long fronts are paired about the centre line. A half-turn puts the open drum over the other end on towers 2 and 4. The raised name or fan faces the road independently. I used the position of the drum and the first wide shoulder to distinguish the ends in opposite views.

The registration accepts a single closed apartment building, at its own site with the mapped base, height and level count. It checks both axes, skew, position, scale and opposite edges. It orders the footprint from the surveyed north-west corner. It can omit one intermediate point from the axis fit only when the point lies between its neighbours within 42 cm of the chord. Tower 1 therefore keeps its shallow bend and all five original vertices at the foot. Other shapes take the existing Districts path. The gateway twins, Hilton, showroom, mosque, umbrellas and neighbouring podiums keep their original owners. There are no barrier, collision, map or lamp changes.

## Reading the heights

UDC describes 36-storey towers. The floor labels in the brochure run to 38 and the map records 42 levels and 170 m. I retained 170 m as the full envelope including the openwork and used the published level labels to place architectural changes. The differences in counting conventions are unresolved. The following heights are modelling estimates.

| Brochure levels | Bottom in metres | Treatment |
| --- | ---: | --- |
| Through 3 | −0.25 | Surveyed plinth, deep entrance panes and two rows of openings |
| 4 to 18 | 14.0 | Full plate, paired narrow-end balconies, longer wrap on the other end |
| 19 and 20 | 75.5 | First shoulder and two-level window group, inferred between the plans |
| 21 to 29 | 83.7 | Recessed narrow wing and retained broad balcony stacks |
| 30 to 37 | 120.6 | Second shoulder, an extra bay along each long face and a shorter return |
| 38 | 153.4 | Larger rooms behind punched openings and curved end glazing |
| Roof | 157.5 | Stepped parapets, cantilevered beams and oval metal truss up to 170 m |

I used a 4.10 m pitch to fit the labelled floors. The drawings give similar outer outlines on several levels. The visible breaks in the corner piers and balcony lengths follow the approach footage. The dimensions of those setbacks, glazing and roof plant are inferred. The opposite long elevations share a layout, with the road signage the exception.

## Geometry

The kit is built on the first successful fit and reused by the remaining plots. The plinth follows each surveyed edge. Repeated storey meshes carry the balcony soffits, rail glass, sliding doors and short windows. Taller meshes carry the cream piers and grouped vertical recesses. A separate penthouse and crown retain open sky between the braces. Glass uses the ordinary night window path. Even at the darkest storey tint, the lighter rail glass is above the occupied-room threshold after sRGB conversion.

The renderer tests each transformed bounding centre. All alternatives for a placement share the union bounds from Districts and occupy adjacent distance ranges. Floor detail changes at 168 and 682 m. The slot mullions end at 517 m. The distant balcony is a bevel from the window wall to the rail. The crown keeps its outline and a coarser open lattice beyond 725 m. The plinth switches at 128 and 465 m. These are static scene placements with no per-frame geometry work.

## Verification

On Linux run `bash tests/check-abrajbay.sh`, `bash tests/check-districts.sh` and `bash tests/check-districtreuse.sh` from the project root. Set `ABRAJBAY_CAPTURE` to a directory for five optional PPM projections. These show the four sites alone under the CPU test rasteriser. The clock cameras are estimated using the survey's field of view. They do not reproduce the measured video poses, integrated occlusion or Metal lighting.

The direct test regenerates each way from every start vertex in both directions, compares failed fits with the generic output, checks the bounds and shoots rays at all four elevations at 120, 320, 650, 750 and 1,800 m. Aperture checks cover glass recesses, ledges, both shoulders, the open lattice and the penthouse. Forcing all three detail bands from one oblique eye per tower changed 1.6 to 1.9% of the union silhouette at 448 × 512 pixels. This measures coverage changes only.

| Real-map Districts measurement | Before | With Abraj Bay |
| --- | ---: | ---: |
| Mesh bytes after reuse | 106,076,820 | 106,987,020 |
| Placements | 136,321 | 134,548 |

The test obtains the comparison by changing only the four apartment tags to `residential` on a map copy. This selects the previous Districts style and reproduces the measured baseline. All four sites together use 1,272,060 mesh bytes and 754 placements in isolation. The largest of the five test views draws 92,476 tower triangles on approach.
