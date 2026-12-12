# Qanat parking and service frontages

The cut belongs to the ground floor. The road, pavement, map polygon and driving collision footprint are unchanged. These are closed building entrances. No lane, route or playable car park was added.

## Sight lines

Use the RC16b grid's **k6t36** approach first. Look right along the yellow base on Corso Venezia as the grille bays pass. At a grazing angle the nearest jamb should hide the shutter progressively, leaving two stripes running round the posts. The suspended panel hangs forward of the first return. The double door is on the left when facing the wall.

The following inspection cameras face the middle of the opening. Coordinates are world X and Z in metres with Y at 1.635 m and pitch zero. The last number is clockwise yaw in radians. These are camera positions for checking geometry. Some sit over the parking strip or footway.

| Frontage and way | Garage centre X, Z | Straight on X, Z, yaw | Oblique X, Z, yaw |
| --- | --- | --- | --- |
| Château 1, 10713974, north-west wall by road 256498994 | −545.22, −953.32 | −548.67, −957.47, 2.447 | −554.05, −952.99, 1.533 |
| Carnaval 4, 912649423, east wall on Street 201 | −411.89, −742.33 | −406.54, −741.62, −1.439 | −405.62, −748.56, −2.353 |
| Teatro 4, 912649427, southbound Corso by road 256498987 | −648.11, −624.18 | −642.72, −624.37, −1.605 | −642.96, −631.36, −2.519 |

Video 02 at 1171.8 s shows paired mouths approaching the roundabout. I placed the pair on Teatro 4's east wall from the road alignment and tower beyond it. At 1174–1177 s the conduits, yellow lobby, panel fields, cream columns and door pulls come into view. The fit to mapped bays, recess depths and concealed roll-up screen are inferred. The clearance pictogram replaces written directions and numbers. No sign texture or new text is required.

For the smaller service hatches compare v02-1057 and v02-1089 with k1t36, k1t60 and k6t60. The existing service leaf now has a light, jambs and a switch box. The grilles, awnings, upper stacks and villa shutters around the bridge in k1t87 retain their layouts. The square piers in v02-1137 informed the returns.

## Fit and rendering

`buildDistricts(scene, map)` remains the only call. The private parking header uses the existing 6.6 × 4.4 m ground module. The map fitter scales width and height. Depth stays fixed at 3.94 m for the garage and 1.66 m for the lobby. The opening is cut into the plaster and closed on five sides in the district chunk. A clearance check against other ring edges keeps narrow returns solid. The car park fittings sit inside the building, with the street jamb only 41 mm proud of the wall, inside the old stone trim.

The two kits use the existing three distance bands and common bounds. Near detail ends at 36 m or 52 m, middle detail at 136 m or 204 m, and far detail at 1,100 m. The stepped liner and the suspended teal and ochre board survive through the far band. At longer distances the permanent shell still closes each opening. The original garage mesh remains available to utility buildings.

## Portable checks

`tests/check-parkingdoor.sh` builds the real mapped elevations and traces first hits through both the shell and fittings. It covers the door leaves, inset fields, reader, stripes, height board, oblique views from both sides, permanent closure beyond the last band, a thin wing and a separate utility building. `tests/run.sh` discovers it automatically.

Hostman ran the parking door, district and shopfront checks individually. District vertex and index storage rose from 100,922,544 to 101,324,928 bytes (+402,384). The six extra shared meshes leave 134,947 instances and 91,649 LOD joins unchanged. Peak district geometry across 80 views was 682,279 triangles and 757 batches. Street 201 peaked at 638,718 triangles and the gate and Corso at 640,168.

These checks cover geometry. Actual Metal lighting, reflections, street furniture, moving occluders and the final driving captures remain for native review.
