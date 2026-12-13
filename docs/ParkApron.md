# Qanat park brick entrance

The service drive 771916794 opens to the right of Street 201 just before the zebra. In Drive 01 (Q_0870 to Q_0879) and in the approved mock, the mouth beyond the broken edge dashes is a short paved apron: about 0.85 m of asphalt and gutter beyond the dashes, a pale grey concrete edge course, then dusty rose, terracotta, grey and pale rose clay pavers. The chain posts stand on the bricks at the ends of the kerb returns.

[ParkApron.metal.h](../src/ParkApron.metal.h) shades this in world space in the material pass. There are no new meshes, textures, material IDs or constants. It uses the station u,s and the kerb foot from [VergeWater.metal.h](../src/VergeWater.metal.h). u is metres east of the Street 201 centre line, and the kerb line is at 3.10. s is metres north of the drive's junction node.

## Layout

| Part | u (m) | Notes |
| --- | ---: | --- |
| Edge dashes (Street201Paint) | 2.62 to 2.77 | Not touched |
| Asphalt and 0.3 m gutter | 2.77 to 3.62 | Not touched |
| Edge course, 0.5 m blocks | 3.62 to 3.86 | Grey concrete, no white line |
| Pavers | 3.86 to 10.90 | 200 x 100 mm, running bond, courses across the mouth |
| Back edge course | 10.90 to 11.14 | Asphalt continues beyond it |

Across the mouth the paving runs to the stone foot of both kerb returns (`vergeWater::kerb` at least -0.05 m) and never beyond |s + 0.089u| = 3.35 m. On the built mesh the 15 kerb-foot vertices inside the span lie within 0.020 m of that line.

## Guards and cost

Each guard rejects before the next one runs. The pixel must be within 150 m of the mouth, inside a 9.8 m by 9.7 m world box, on static `Asphalt` (not a dynamic object), level (n.y above 0.99) and at |y| below 1 mm. Cars, paint and road marks, the 5 mm concrete gutter decal, grass, stone, buildings, the tunnel and all other materials are left alone. The 27 level asphalt vertices under the bricks and the absence of marks in the area are checked against the built roads.

On Linux the scalar `look()` takes 75 ns for each in-mouth sample at -O1. It takes 20 ns on the Mac CPU. There are no texture fetches or derivatives. It reuses the `coarse.r` and `fine.a` noise the material pass has already sampled. Outside the box the cost is one distance test and four compares.

## Filtering

The pixel footprint is analytic: 1.5 times the VergeWater pixel span, stretched by 1/cos of the incidence along the horizontal view direction, then projected on u and s. It needs no derivatives in divergent control flow. Edges and joints are box-filtered. Beyond about a third of a brick per pixel, joints fade to their exact area mean (8.8 % on the lattice test) and brick colours fade to the exact palette mean. Far and grazing pixels therefore stay flat, with a luma range of 0.0000 in the test, and have the same average colour as close-up pixels (within 1 %). The whole effect fades out from 110 to 150 m.

## Look

The linear albedo means are rose (0.30, 0.195, 0.17), terracotta (0.33, 0.19, 0.145), grey (0.25, 0.215, 0.20) and pale rose (0.35, 0.255, 0.225). Their shares are 44, 26, 12 and 18 %. Each brick varies in value by plus or minus 10 %. Dust lightens worn areas towards (0.47, 0.40, 0.34) by up to 28 %. Joints are 6 mm wide, dark, rougher (0.86 against 0.72), and have a shallow 8 mm chamfer tilting the normal up to 0.3. The wet verge film runs afterwards, so the damp, standing water and kerb reflections are applied on top of the bricks.

## A/B and caveats

`PEARL_PARK_APRON=0` compiles the effect out, and the Metal library builds both ways. The material code stays `Asphalt`, so later passes that branch on asphalt still treat these pixels as road: aggregate sparkle in lighting, road specular and the VergeWater reflection gate. The reflection gate ignores the dry bricks because its sheen is zero above roughness 0.49. The depth of the apron and its back edge course at u 10.90 to 11.14 are inferred from the mock and Q_0876, because the footage does not show the far end. The edge course position (u 3.62) is read by eye from Q_0875 and Q_0877, not triangulated. The colours are albedo estimates from compressed video under haze. Test: `bash tests/check-parkapron.sh`.
