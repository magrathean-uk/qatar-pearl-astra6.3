# Porto Arabia residential elevations

The 31 [numbered towers](MarinaTowers.md) keep their surveyed sites, roof profiles, heights and existing distance bands. The change starts above the shop podium. The [quayside houses](PortoArcades.md) and other districts keep their own fits. The public call is still `buildDistricts(scene, map)`.

## Reading the film

I compared video 01 at 1,842 and 1,938 seconds in 4K, the porto9 stills at 1908, 1920, 1938, 1944, 1956 and 1992, and the rc16mac pier16 views p3v1, p0v4, westB, f080 and basin. In 1938 the lantern is clipped on the left. The earlier frame shows its whole front. The lamp obscures part of the right-hand gallery there.

Approximate ruler readings in source pixels across the middle shaft, excluding the side return, podium and attic, give these proportions.

| Tower | Second | Shaft width | Clear balcony widths | Combined width |
|---|---:|---:|---:|---:|
| 1, lantern | 1842 | 380 | 55 + 57 | 29.5% |
| 2, hip | 1938 | 455 | 65 + 65 | 28.6% |
| 3, lookout | 1938 | 525 | 78 + 79 | 29.9% |

The balcony slots occupy about 30% of the width. The separate estimate for **recessed area** includes the other windows and excludes the solid balcony fronts. For example, on Tower 2 a pitch is roughly 44 pixels. About two thirds of the paired slots remain open when averaged over the three different rail courses. Four main lights are about 22 by 21 pixels and four small ones about 8 by 10. This gives (130 × 44 × ⅔ + 4 × 22 × 21 + 4 × 8 × 10) / (455 × 44), about 30%. Allow several percentage points for perspective, compression, the individual posts and shadowed edges. The estimate is a visual guide. Tower 4 uses the visible matching hip treatment. Its full width, the reverse elevations and the rest of the family cannot all be read from this sequence.

## What changed

- The punched lights are now about 48% of one storey high, with smaller secondary openings. The hips have a second pair of small lights at the centre. The lookout has narrow side lights beside one paired central window. Round heads finish the shoulders.
- Sliding doors sit 1.71 m behind the principal slab edge. The gallery cheeks project beyond the window fields. The return under the slab deepens by 19 cm towards the back before the storey scale is applied. Graded vertex colour carries the change from reflected light to shade across that return and the heads of the panes.
- Three sliding leaves, a transom, drawn linen, blinds, bronze divisions, stone posts and occasional planted pots break up the view across the water. The hip has a solid parapet on every third course. The other courses have open rails. Furnishing patterns change between neighbouring stacks and successive five-floor sections. Four- and five-floor versions share the same module and pitch.
- The porch over the podium has paired arches under the lantern, a square head under the hip, and a larger central arch under the lookout. Tapered eave brackets, divided attic lights and stone finials sit below the existing crowns.
- At 46 m the model drops fine rail solids. At 215 m the room atlas gives way to per-leaf glazing, retaining the deep slab, openings and rail pattern. Beyond 938 m one graded pane per floor sits behind the punched masonry. No new runtime assets, atlas entries or shader paths are needed.

## Depth projections

The same CPU projection was run before and after on Linux. Each isolated tower faces a level camera normal to its actual fitted frontage. The camera sits at 63 m elevation and frames a 40 m vertical field at the shaft plane. The 960 × 800 depth buffer samples that field at 20 pixels per metre. First hits on glass, interior panes and metal divisions count as openings. Stone, including balusters, counts as filled. Paired width uses the 80th percentile of row widths hitting recessed panes or divisions within 40 cm of the backing plane, clear of the shallower punched windows. Each mesh is selected by distance to its transformed bounding centre.

| 390 m basin view | Original recessed | Revised recessed | Revised filled | Original paired width | Revised paired width |
|---|---:|---:|---:|---:|---:|
| Tower 1 | 38.0% | 29.5% | 70.5% | 35.0% | 30.2% |
| Tower 2 | 34.6% | 29.6% | 70.4% | 33.3% | 29.2% |
| Tower 3 | 40.3% | 30.3% | 69.7% | 35.4% | 30.6% |
| Tower 4 | 39.1% | 29.6% | 70.4% | 33.3% | 29.3% |

| Mean recessed area, Towers 1–4 | Original | Revised |
|---|---:|---:|
| 32 m | 33.7% | 25.2% |
| 135 m | 37.1% | 29.2% |
| 390 m | 38.0% | 29.7% |
| 850 m | 38.3% | 29.9% |
| 1,200 m | 42.8% | 32.3% |
| 390 m street side | 41.7% | 30.6% |

At 32 m the camera sees much more of the slab tops and soffits at the edges of the frame. At 1,200 m the simplified rail omits individual posts. The filmed comparison applies to the across-water band.

## Integration checks

Towers 8 to 12 carry surveyed replacement frontages registered in `Districts.cpp`. For each of them the check first builds a copy renamed "Unsurveyed" and runs every generic shaft check on that original tower. It then requires that exactly these five towers differ from their generic control. A piece counts as surveyed only if its mesh is absent from the control build. On Towers 9, 10 and 11 the generic checks run on every other piece of the real tower, and each such placement must match the control exactly. The surveyed pieces must be present and glazed in all four bands, keep their glass behind their own masonry front by more than 25 cm in the first three bands, avoid foliage outside the atlas, and use storey-sized panes within 215 m. From 215 m Tower 9 backs each stack with one pane behind its stone courses, and Tower 10's flat 938 m shell sets its panes 2 cm proud of the stone. `tests/MarinaNineTest.cpp`, `tests/MarinaTenTest.cpp` and `tests/MarinaElevenTest.cpp` check those elevations in detail. `tests/check-loggiaproof.sh` runs the loggia check with all three. Tower 8 passes the generic checks unchanged. Tower 12 keeps the Corso Venezia assembly check.

The Linux Hostman checks are `tests/check-loggias.sh`, `tests/check-districts.sh`, `tests/check-marina.sh` and `tests/check-portico.sh`. The new check projects 24 views and inspects four bands of all 31 residential shafts for pane size, depth, tint variation and underside shade. The existing checks cover 236 elevation projections, podium joins, plot limits, seven roof profiles and the assembled 4K visibility counts below.

| Districts opaque pass | Original | Revised | Budget |
|---|---:|---:|---:|
| Mesh bytes | 91,979,592 | 100,922,544 | 110,000,000 |
| Instances | 134,946 | 134,947 | 140,000 |
| Peak triangles over 80 views | 636,559 | 673,851 | 700,000 |
| Peak batches over 80 views | 672 | 757 | 2,000 |
| Street 201 peak triangles | 573,792 | 631,076 | 700,000 |
| Gate and Corso peak triangles | 583,449 | 628,046 | 700,000 |
| Eight marina views, peak triangles | 201,987 | 220,009 | 700,000 |
| p3 triangles | 68,131 | 80,623 | 250,000 |

Set `LOGGIA_VIEW_DIR` to a build output directory when running the loggias check for PPM projections of p3, westB, basin, the four paired front and reverse views and a close Tower 2 view. The CPU rasteriser uses flat triangle colours and a stand-in for atlas glass. Lighting, reflections, subpixel stability and transitions in motion need the integrated Metal capture.

Use these pier16 positions for direct comparison. Angles are degrees and time is 4 seconds except for f080 at 0 seconds.

| View | Eye in metres | Yaw, pitch, vertical FOV | Sun |
|---|---|---|---|
| p3v1 | −718, 2.1, 169 | −117, 6.9, 28 | −0.75, 0.375, 0.6 |
| p0v4 | −724, 1.635, 125 | −122.5, 7, 26 | −0.831, 0.11, 0.52 |
| westB | −889, 3.43, 210 | −34.8, 6, 31 | −0.810, 0.35, 0.52 |
| f080 | −840, 1.65, 149 | −35.7539, 4.2144, 33 | −0.905, 0.246, −0.235 |
| basin | −884, 59, 429 | −23, −12, 38 | −0.794, 0.21, 0.464 |
