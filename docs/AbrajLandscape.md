# Abraj entrance planting and street lights

Video 03, Al Safliya Street (615999327) and Street 100 (618658242) up to the towers, the nine e-views e3188 to e3216.
Owner: Landscape. Files: `src/AbrajLandscape.hpp` (private), `src/Landscape.cpp` (`placeAbraj`, generic exclusion),
`src/LandscapeFurniture.cpp` (templates), `tests/LandscapeTest.cpp` (checks). Roads, Landmarks, Signs and the road
transforms are untouched.

## What the film shows and what is built

| Film (Q_12784..Q_12864) | Model |
| --- | --- |
| Kerb, a paved strip, then a thin ribbon of red, white and pink bedding at the foot of the hedge | `makeAbrajRibbon` 2.0 x 0.42 m: green ground cover over a soil strip, 52 bright blooms (red, white, pink, magenta, each ribbon mixing three), centre 0.98 m behind the median kerb line, a paved gap round each lamp base |
| Continuous clipped, irrigated box hedge, waist high, bright warm green with a lighter top | `makeAbrajHedge` 2.0 m segments every 1.9 m (0.1 m overlap), 1.0 m tall, 1.10 m wide, centre 1.85 m behind the kerb line; flat top, small shoulders; warm green body (linear albedo 0.15/0.29/0.06, top 0.23/0.39/0.08) with 150 small solid leaves flush with the faces (6.5 cm, tips curled a little off the surface, mostly a shade lighter) and 10 small atlas sprigs on the top shoulders |
| Conical topiary rising out of the hedge line, plump and green | `makeAbrajCone` 2.6 m and 3.1 m (x0.92..1.08), the same green and leaf grain as the hedge, eight softly curved sprigs near the crown; three per bay, 2.0 m behind the kerb |
| No palms on this median from e3188 to e3216; the palms in those views stand on the centre island and past the towers | none. The earlier rule (two date palms per bay, read from e3196) put trunks in the e3200 and e3204 foreground and lined them up with the carriageway ahead where the bed curves left; projected into the stations, none of them was in the film (the e3196 palm stands beside the camera, not on this bed) |
| Double ornate lights at the kerb, about 30 m apart | double swan-neck (`makeLantern` 4), one per 32 m bay, 0.80 m behind the kerb line, arms across the road |
| After the Gewan span, an orange graphic banner and a vertical Qatar flag on the median poles (e3208, e3216) | `makeDressedLamp`: the same lamp with a 0.66 x 2.25 m orange banner (abstract bands, no lettering) on the 4.6 m bracket and a 0.66 x 1.8 m vertical Qatar flag (white hoist band on top, nine-point serration, maroon) on the 6.9 m bracket; from x > -1775 only |
| Seaward kerb: railing, promenade, UDC forecourt, no poles at the kerb | nothing placed at the kerb; the forecourt lawns stay generic |
| Date palms on the lawns past the towers (e3216) | generic trees in x -1620..-1480, z -275..-140 become date palms (variants 2..4) |

The centre island between the two main carriageways (Roads band -2086..-1552) gets plain double swan-necks every 33 m,
a 0.75 m clipped hedge where it is at least 2 m wide and a date palm every 16.5 m where it is at least 3 m wide. Its poles
carry no banners; the film only shows them on the Al Safliya side.

## Siting and ground contact

- Median kerb line: `abraj::medianEdge(slip, street100, x, d)`, d metres into the planting, sampled by arc length
  between x = -2040 and -1599. Width = 0.38 + distance from `medianEdge(.., 0.38)` to
  `abraj::lineAt(main, x, roadHalfWidth(main) + 1.57)` (inbound west of -1739.27, east trench after it), the exact
  edges of the Roads grass band. Measured width 3.0..4.8 m from x = -2030, 2.4 m at the merge taper.
- Height: Roads lays the grass at the road level + 0.115 m on the street side and + 0.135 m on the main-route side,
  linear across. Every base uses that interpolation at its own d (`section` in `placeAbraj`). Hedges sit 0.04 m
  into the grass, cones 0.03 m, ribbons 0.01 m, lamps and palms on it. Centre island: mean of both edges + 0.13 m.
  These heights equal `wayHeight` on the bed ways because both come from `abraj::bed`.
- The road-side kerb is 0.115 m (Roads `entranceEdges`); 0.124 m is the StreetLife pavement rise elsewhere and is not
  used here.
- Nothing stands closer than 0.5 m to the median kerb line. Lamps keep 9 m from the Gewan deck and ramp centrelines
  (the arms stay clear of the 5.7 m soffit); palms keep the existing 16 m. The portal capsule (48 m from the tower
  bridge line) still excludes trunks, so no palms stand between x of about -1742 and -1646; hedges, ribbons, cones
  and lamps continue under the span and the bridge as in Q_12816..Q_12832.
- Palms keep 4.5 m from the lines from the e3188 and e3196 stations to both tower bases.
- No view or camera is hard coded. All placement comes from the map, `AbrajRoad.hpp` and the bays.

## Generic layer

The generic placers (roadside, medians, gateway groups, mapped nodes, areas) are kept out of the raised bed: x between
-2090 and -1551 and within half width + 6.5 m of any bed way (Safliya, slip, slip start, Street 100, inbound, outbound
and both trenches). They used to put single swan-necks, 0.7 m hedges and cones at y 0.10 on a bed that rises to 2.22 m,
so bases were sunk by up to 2.1 m. Everything there is now placed by `placeAbraj`.

## Cost

| Item | Count | LOD0 triangles |
| --- | ---: | ---: |
| Box hedge segments (median) | 239 (454 m) | 558 |
| Island hedge segments | 246 | about 550 |
| Flower ribbon | 199 | 406 |
| Cones | 42 | 596 |
| Median palms, island palms | 0, 16 | existing |
| Median lamps (5 dressed), island lamps | 14, 15 | 2255 dressed (+123 over the plain lamp) |

About 770 full-detail instances on the bed, each with one mid LOD (hedges and cones hand over at 60/70 m, ribbons at
36 m). Whole layer after wave 13 (with the Isola additions): 63,818 instances (budget 65,000), 33.4 MB unique mesh data
(budget 35 MB). The wave 13 templates replace the earlier ones in the kit (still 18 meshes); `makeBoxHedge`,
`makeConeTopiary` and `makeFlowerRibbon` stay in LandscapeSmall.cpp for their template tests only.

## Checks

`bash tests/check-landscape.sh` (lane test, Linux). Abraj checks: template validity, atlas and plain UV rules, the
hedge stays clipped (0.98..1.06 m tall), flag above the banner, banner on +x with plain Sign UVs, template budgets;
placement counts (hedge >= 180 segments, ribbon >= 150, cones >= 25, palms >= 10, lamps >= 11, dressed >= 4);
median bases between bed + 0.06 and bed + 0.16; nothing on the street side of the kerb line; no banner before the span;
no lamp within 8.5 m of the Gewan deck; no hedge gap over 2.6 m between x -2025 and -1605; no round trees on the lawns
past the towers; fewer than 2,600 full-detail instances on the bed; determinism.

Wave 13 adds `bash tests/check-boulevard.sh [-v]` (lane test, Linux): every palm trunk on the Abraj bed is projected into
the nine registered stations (builds/rc12mac/survey manifest poses, 45.4 deg lens, 16:9). No palm on the Al Safliya /
Street 100 median; none within 45 m in the median foreground from e3199 to e3212; nothing in the carriageway band
(screen x 0.44..0.58) within 150 m; cones read within 60 m at every station from e3199 to e3212. Baseline before wave 13:
17 median palms, 13 in the filmed foreground, 42 trunk sightings in a 0.40..0.60 band (10 of them island palms at
0.40..0.43, which the film shows at 0.26..0.44 in Q_12800, hence the 0.44 edge). LandscapeTest checks the new templates
(validate, clipped bounds, warm mid green with no near-black solid leaves, ribbon colour mix, budgets).

## Approximations and caveats

- The flag is a static gently waved sheet; the banner graphic is vertex colour, no artwork.
- The hedge is cut where the median is under 2.55 m wide (merge taper west of about x -2035).
- The CPU preview (`vehview`, no alpha) shows sprigs and fronds as solid cards; the Metal renderer alpha-tests them.
- Ribbon colours are a fixed mix; the film shows red and white dominant with some pink. Magenta appears only in the pink
  ribbon.
- Albedos are set from the film by eye (overcast, graded GoPro); the Metal A/B is the arbiter. The solid leaf grain stays
  still in the breeze like every clipped plant below 3 m; only the top sprigs move (hedge sprig scale 0.35).
- Seaward kerb lamps were tried and removed: the film shows none at the kerb between the ramp and the UDC forecourt.
