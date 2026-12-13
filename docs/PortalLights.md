# Street 110 crossing and covered drive

The existing `buildDistricts` call fits the lights and ironwork with the Marsa gateway on footprint 489870262. `PortalFurniture.hpp` is private to `MarsaPortal.hpp`. The four road heads share one mesh and show the steady green phase in the footage. The two pedestrian repeaters show red. No signal controller or new call from the drive is required.

## Survey fit

All positions are in metres in the original `MarsaGrade.hpp` frame. Station `s` increases towards the bridge. Positive `d` is driver-right on approach. Heights are above street datum. Signal coordinates refer to the green lens.

| Fitting | s | Survey d | Fitted d | Height |
| --- | ---: | ---: | ---: | ---: |
| STOP and pedestrian warning | −33.080 | +6.16 | +7.090 | 1.86 and 2.56 |
| First approach light | −24.928 | +6.03 | +6.987 | 2.80 |
| Second approach light | −20.377 | +5.97 | +6.927 | 2.77 |
| Return light by the crossing | −12.33 | about −5.6 | −5.649 | 2.81 |
| Return light by the bridge | −2.81 | about −5.7 | −5.688 | 2.79 |

The three supplied approach centres fall inside the mapped clear opening from d −5.26 to +6.58. The road already extends to +6.36 before its 20 cm margin. I retained the stations and heights, moved both lights 0.957 m out together and moved the sign 0.93 m out. The inner pier shafts step back 238 mm above the plinths so a shaft no longer masks the return signal's outer rim. Moving the fittings back to the survey offsets would require coordinating the road widths, kerbs and shared clearance test.

The return heads, cones and crossing gap are estimates from the entry18 camera poses, point cloud and inlay plot, checked against Q_5010 through Q_5076. The rc16bmac approach, regisPreview18 court views and app18r comparison guided the fit to the existing model. Q_5046 shows the octagon with قف above STOP and the robed pedestrian. Q_5052 and Q_5059 show the visors, small direction plate, dark timber, bright metal edges and alternating brass studs. The lettering and symbols use plain geometry. Surface colours, lamp pattern and hardware dimensions are visual estimates.

## Clearances and detail

- The replacement rails run from −34.86 to −19.61 and from −13.21 to −6.65 on both sides. The 6.40 m break is open for the crossing. The existing bridge railings are unchanged.
- Three cones stand at (s, d) (+0.620, +5.903), (+5.287, +5.973) and (+6.384, −5.725). They clear the existing bollards and lamps. Two corners of the left base sit on the flat stone coping at the same height as the pavers.
- The soffit has two transverse headers, paired bronze-faced bearers, six rows of small ceiling panels and recessed lights. The 24 inner panel lights include ten lit diffusers. Separate rows sit under the headers and galleries.
- Railings, cones, repeaters and the small mast plate drop out at 87 m. Signal heads, entrance plates and the inner ceiling detail drop out at 144 m. The main gateway still changes detail at 112 and 319 m.

The paving, hump, ground studs, staff, planting and divider belong to the integrated route. Check the finished `--arrival` cockpit view for the apparent lateral offset, lens brightness and contact with the final road surface. The Linux projections use flat colours and omit the cockpit and Metal lighting.

## Portable verification

Run `bash tests/check-portallights.sh` from a Linux stage with the real map and the district, road and landmark sources. It samples the placed triangles from both approaches at 1.635 m, checks the sign artwork, mast support, crossing, rails, ceiling and cones, and checks each cone base against the actual bridge geometry. It needs no graphics device.

The unchanged `check-marsaportal.sh` clips all district detail bands against both mapped lanes plus 0.20 m per side. It measures 5.36 m minimum height over both lanes and the full 11.84 m opening, relative to street datum. All 44 roof probes pass. The following figures supersede the original kit counts in [MarsaPortal.md](MarsaPortal.md).

| Portal with its fitted shops | Measured |
| --- | ---: |
| Mesh bytes | 3,468,816 |
| Meshes, placements, detail joins | 32, 69, 24 |
| Placed triangles at 52, 198 and 505 m | 48,244 / 13,938 / 2,644 |
| Peak from 14 driver views | 50,420 triangles, 20 batches |

The unchanged `check-districts.sh` measures 105,654,468 mesh bytes and 134,847 placements on this branch. The 80 views peak at 694,175 triangles and 764 batches. The isolated gateway has room for 579 more visible triangles and no additional placement under its strict limits of fewer than 51,000 triangles and 70 placements.
