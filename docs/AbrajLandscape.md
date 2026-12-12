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
| Seaward kerb: railing, promenade, UDC forecourt, no poles at the kerb | nothing placed at the kerb; the forecourt lawns stay generic. The two single-head promenade lamps inside the railing are measured gateway poles (below) |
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
- Seaward kerb lamps were tried and removed: the film shows none at the kerb between the ramp and the UDC forecourt. The
  promenade lamps further back, inside the railing, are the measured gateway poles below.

## Gateway poles (measured, wave 16)

The earlier median estimates assumed no flags before the span and no poles right of Al Safliya. Q_12772..Q_12816 show
otherwise; six poles were triangulated in `tools/measure/gateway.py` (calibrated poses, corrected x + 0.86, z - 2.97 at
the fork, docs/RampSurvey.md). Sites, kinds and template facts: `src/GatewayPoles.hpp`. Templates:
`makeGatewayPole` in `src/LandscapeFurniture.cpp`. Placement: `placeAbraj` (median pole) and `placeGatewayPoles` in
`src/Landscape.cpp`. The lamp arm reaches along local -x, turned towards the carriageway it serves.

| Pole | Measured x, z | Placed x, y, z | Model |
| --- | --- | --- | --- |
| prom-w | -2023.95, -270.12 | -2023.95, 0.331, -272.07 | promenade lamp: pale stone plinth, black cast base, fluted post, finial at 9.0 m, scrolled single arm, pendant 2.0 m towards the road at 7.5 m |
| prom-e | -1992.60, -259.33 | -1992.30, 0.590, -259.98 | the same |
| median | -1999.68, -286.27 | -1999.68, 0.422, -286.27 | 12.4 m single swan-neck over Al Safliya, vertical Qatar flag 0.9 x 2.3 m (top 9.55 m) on the far side |
| flag | -1956.63, -258.72 | -1956.63, 0.874, -258.82 | 11 m single swan-neck, lamp at 9.4 m; vertical Qatar flag 0.95 x 2.45 m, top 8.9 m, on the road side |
| udc-1 | -1908.17, -247.00 | -1908.17, 1.478, -246.70 | the same pole; white pennant 0.72 m wide, 5.6..7.9 m, with an abstract red mark; orange graphic panel 0.85 x 3.0 m, top 4.6 m, both road side |
| udc-2 | -1861.06, -235.40 | -1861.06, 2.016, -235.40 | the same |

- Ground: every base sits on the surface the Roads mesh renders there (GatewayPolesTest ray casts the built Roads
  meshes; all within 3 mm). The grass between Al Safliya and the Gewan branch uses the Roads `entranceEdges` band
  formula, the paved walk past the abutment the kerb rise plus 1.5 % crossfall, the fork promenade a sampled rise over
  `abraj::bed` (0.157 and 0.230 m; Roads builds it from its own edge rows, so the test guards it).
- Shifts from the measurement onto the rendered surface: prom-w 1.95 m landward (the measured point is 1 m seaward of
  the paver edge, beyond the rail, where Roads renders nothing), prom-e 0.65 m landward and 0.30 m east (the point was
  0.1 m outside the rail; now 1.27 m from the 30 sign post), flag 0.10 m (centre of the 0.85 m grass strip at the ramp
  wall foot), udc-1 0.30 m (off an open 0.2 m seam between the walk and the grass in the Roads mesh).
- The median pole replaces the bay's double swan-neck (the one at -2004.15, -287.52). Its cones keep the bay rhythm;
  the ribbon gap moves to the new base. Nothing else in the layer moves: the poles are outside the instance budget
  used by `thin`, and an instance diff against the previous build shows only the six poles, the removed lamp and the
  ribbon gap.
- Flags are Qatar maroon (0.54, 0.08, 0.22) and white, hung by the hoist: white band, nine white serration points into
  the maroon, soft vertical folds with darker valleys. The film's visiting-team flags are not reproduced. The panel and
  pennant carry no lettering.
- Collision: one Lamp solid per pole (0.30 m promenade plinth, 0.24 m cast base). Poles skip a site within 2.2 m of a
  supplied parked car, as the rest of the layer does.

Checks: `bash tests/check-gatewaypoles.sh` (lane test, Linux; add `probe` for the Roads cross-section through each
site): template validity, plain Cloth/Sign UVs, measured heights and sides, luminaire towards the road; every base on
the rendered pavement or grass of the expected material, nothing taller than 0.2 m within 0.32 m (0.42 m for the
plinth) of the base, no asphalt within 0.6 m, nothing of the pole under a road surface (deck, ramp, wall coping), no
cloth or panel less than 5 m over a carriageway, a collision solid per pole, 1.2 m from the 30 sign post.
LandscapeTest excludes the measured poles from the "no flags before the span" rule.
