# St Regis bridge landing

The west approach retains the blue keep-right sign at 9.58 m. The hotel end has a small black head on a slender post and two short black posts with fine gold collars. The earlier second disc in [MarsaPavilions.md](MarsaPavilions.md) is superseded here. Everything is static.

## Placement

The existing paired-way check in `landmarks::marsaspan::build` guards the private `regislanding::build` call. It uses the crossing yaw and `marsa_span::point(s,d,walkY)`. Station increases towards the hotel and positive offset is on the arriving driver's right. All feet meet the existing 0.14 m stone surface. The median ends at 185.9 m and the brick paving ends at 186.4 m.

| Part | Station (m) | Offset (m) | Appearance |
| --- | ---: | ---: | --- |
| Median post | 182.92 | −0.045 | 52 mm shaft, clipped corners on a 190 mm wide head, 54 mm pale glass lens facing the bridge at 1.79 m above the deck |
| Tip pair | 185.62 | −0.20, +0.12 | 0.95 m above the stone, small flared caps and separate base plates |
| Left terminal | 185.30 | −5.91 | Orange cabinet, dark latch and amber cap, upright ivory arm with six diagonal red marks on each face |
| Right terminal | 185.24 | +5.91 | Same model turned through half a turn, with the arm towards the carriageway |
| Bougainvillea | 182.43 | ±5.93 | Tapered 432 mm square charcoal tubs. The right spray is taller and brighter |

I used the supplied DrainSight18 sheet and Q_5174, 5178, 5182, 5184, 5186, 5188, 5190, 5191 and 5197. The surveyed cabinet centres were approximately (185.27, −5.78) and (185.06, +5.50), with about 0.25 m horizontal uncertainty plus map drift. I moved the cabinets out to clear the 5.57 m lane check and along the walk to clear the pavilion corners. The right centre moved out 0.41 m. The nearest bracket edge is at 5.607 m. The cabinet feet use the actual walk height in place of the survey estimates of 0.13 and 0.18 m.

The right tip post follows the survey. The second post, detector, arm dimensions, flower shapes and tub positions are estimates from the stills. The tubs stand on the approach side of the last pavilions. The existing cast rows retain their spacing and stop at 180.13 m. The three following positions on each side would put posts in the tubs, beside the cabinets and beyond the drain. No road geometry, contact surfaces, routing, map data or simulation state changes.

The cabinets, tubs and signal post have round contacts. The two flexible posts at the tip bend, so the car passes them.

## Drawing and checks

The kit adds four meshes and seven static placements including the two distant planter instances. The median parts share one mesh and the two cabinets share another. Each planter uses the same square pot in both bands. Individual leaves and bracts give way at 48 m to small solids fitted to each spray. The planters drop out at 130 m, the median at 145 m and the terminals at 260 m. All colour and shape data comes from C++.

Run `bash tests/check-regislanding.sh` on Linux. It checks the transformed geometry, sightlines, fit against the octagonal pavilions, material use, shared instances, bounds and draw costs. An optional output filename writes the 1280 × 720 CPU approach view as a PPM. This view isolates the crossing kit at the filmed eye height, with no road, hotel, textures or Metal lighting. The gate uses visible pixels for the lens and the continuity of both arms.

Run `bash tests/check-marsapavilions.sh` for the registered span, including the real west arrow and east replacement. Run `bash tests/check-landmarks.sh` for the map-wide lane intersection and drawing budgets.
