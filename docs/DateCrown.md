# Phoenix crowns on Pearl Boulevard

The levelled Q_7935, Q_7944, Q_7953 and Q_7962 frames show a fairly stiff green spray above a much broader, older row. Q_8004, Q_8022 and Q_8034 show the low feathers reaching towards the camera and trailing almost vertically at their ends. The twigA Q_8022 and date1, date5 and date10 captures already have the new leaflet drawing. They show a dark disc below the fronds, a shallow outer row and a particularly flat silhouette at distance.

## Shape controls

The date branch of `makePalm` in `src/LandscapePlants.cpp` uses the existing three-column folded card, spiral, random draws and atlas quadrant. The shaft, boot stubs and fruit retain their geometry. The taller boulevard dates are stocks 1 and 4.

* The original spear draw sets the peak used to scale surveyed stems. Two fifths of the opening tier rise into the spray. The remaining opening leaves reach out above the older arches.
* The tall groomed stock spends its last fifth of fronds on the lower row. These leave the shaft 12 cm lower and bend from the start. The oldest start 24 cm lower. Their terminal angle is limited to near vertical. The 5.2 m street stock retains its lifted lower profile and tip bearings for lane clearance.
* Each rib bows sideways, with increasing roll along the fold. The short stock bows back to its original bearing. The cards narrow at the root so the atlas stalks meet the shaft. Older blades on taller stems narrow again at the tip.
* Cooler spears give way to olive, then straw-tinted lower leaves. Base tint rises from 72% to 84% of the outer tint. The olive heart sits 8 cm above the shaft origin with radii of 11%, 15% and 19% of nominal frond length. This leaves some solid coverage as the cutout mips thin.
* All three bands integrate the same eight rib segments. The middle band emits every second station and the far band every fourth. Alternate fronds survive into both bands, with extra fronds spaced among them in the middle band. Width grows with the square root of the thinning ratio, capped at 1.45. The broadest leaf edges can still move at a handover. Short palms keep the exact near width at their tips because only the near mesh is used to fit them to the road.

The separate skyline palm is shared with other stock and stays unchanged. No new API, asset, per-frame work or geometry allocation is required. The template no longer allocates a list of fronds or per-frond path and tangent vectors.

## Checks

Run `bash tests/check-datecrown.sh` on Linux. It checks the four date templates at all three distances for seated roots, lateral bow, folds, upper and lower tip distribution, matching rib positions, peak height, solid core, valid geometry and mesh budgets. The existing palm test checks projected triangle coverage. The landscape and verge checks exercise the supplied map.

An additional unlit projection on Hostman sampled the new `pearl/phoenixleaf` cutout at 16 equally spaced bearings, looking up 12° at 32 samples per metre. It used box-filtered alpha at 128, 64 and 16 texels per tile with a 92/255 cut-off. The table gives mean projected foliage area more than one metre below stem height, in m². It compares the original and revised geometry using the same atlas.

| Stock | Near before | Near after | Far before | Far after |
| --- | ---: | ---: | ---: | ---: |
| 0 short | 1.47 | 1.48 | 0.21 | 1.56 |
| 1 round | 3.22 | 4.73 | 1.70 | 4.15 |
| 4 tall groomed | 1.71 | 4.46 | 0.36 | 4.09 |
| 5 heavy | 2.83 | 3.98 | 2.00 | 3.98 |

The tall groomed crown's mean far silhouette grew from 4.03 to 5.28 m high. Its width changed from 7.12 to 6.68 m. The short stock gives up some total far coverage, from 12.76 to 11.97 m², to keep the low corners inside the fitted outline. Check the lit underside, the colour of the oldest row and the distance transitions in the native Q_8022 view. The projection only measures cutout coverage.

The supplied map retains 631,132 vertices, 533,457 triangles and 36,695,820 mesh bytes across the landscape. The ordered instance and collision records matched the original build. Extending the verge check to the two coarser palm bands gave zero carriageway incursions across 18,486 checks.

## Drive 23 colour check

In 17 matched native views between Q_7944 and Q_8094, I sampled the right side of the slip above the hedge. The film mask uses projected green features 5.3–14 m high and nearby foliage colours. The simulator mask uses a difference from a dark control render. I compared five Lab percentiles per frame, then averaged the Euclidean distances. These masks describe similar populations, not identical leaves.

The original material scored 16.35. The new age multipliers gave 8.07, including 8.21 and 7.91 on the alternating frame groups. The mean of the median L* values moved from 47.1 to 37.9 against 35.4 on film. A darker candidate gave 7.51 but lost the bright young spears. The chosen material keeps those highlights. These figures compare the same lighting and geometry in each trial, before the change of lawn surface.
