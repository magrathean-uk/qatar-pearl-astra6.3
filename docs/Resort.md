# Marsa Malaz Kempinski

The two drone views look south over the swimming beach. The club is on the left, east of the hotel. The road bridge, car park and curved annexe are on the right. I compared `survey/drone/v3.jpg` and `v0.jpg` with `marsa3.png`, `malaz05.png` and the two bridge views `marsa.png` and `marsa4.png`. The furnished beach follows v3, where the copper parasols are open.

## Integration

`buildLandmarks` already passes building 10705010 to `marsa(Scene&, const Way&)`. Its existing 88-point guard also gates the new work. The garden wall between survey points 61 and 62 retains its shell. Two runs of original balcony bays flank a glazed arch below a raised central dome and paired lanterns. The roof gardens fit inside the two wings. The footprint, covered entrances, service return and St Regis are unchanged.

All additions are original, static C++23 geometry in `LandmarksResort.hpp`. The header uses the existing mesh, instance, material and leaf atlas interfaces. There are no new public calls, textures, map reads, GPU changes or collision layers. Terrain still supplies the land, sloping shore, sea, paths and underlying pools. StreetLife still supplies both T-piers. Landscape retains the mapped trees.

## Placement

| Feature | Basis for placement |
| --- | --- |
| Beach | Sand 151528202 on island 15. Four staggered bands follow the back of the beach. There are 40 vented parasols, 116 recliners, a slatted crossing, a shaded daybed and 11 kayaks. |
| Water edge | Low limestone armour follows the existing 41 m sand finger west of pier 771941744. The swimming line is the only addition offshore. Its 84 floats sit at the existing sea level of −1.50 m. |
| Pool garden | The four raised finishes follow 10705247, 10705248, 771941727 and 771941733. The private builder receives only the hotel way, so the test compares the copied coordinates and projected surface area against the map. |
| Club | A tennis court fits 1041363411. Two blue padel enclosures share one model rotated separately to fit 1051719361 and 1051719362. |
| Planting | 72 additional date palms frame the garden, courts and promenade. The detailed and reduced crowns share bounds and exchange at 310 m. The far crowns stop at 1,450 m. Clipped borders, beds and six poolside cabanas leave the central walk open. |

The furniture, planting, heights and swimming line are estimates from the photographs. The pools use a turquoise glazed surface with varying normals, inset mosaic courses, steps and grab rails. Using the existing Paint material keeps this finish separate from the sea reflection. The water effect and swimming line are static.

## Portable verification

Run both checks from the repository root on Linux.

```sh
hostman-run the-pearl-qatar --src "$PWD" --name pearl-resort-check -- \
  bash -c 'bash tests/check-resort.sh && bash tests/check-landmarks.sh'
```

The focused check validates the hotel assembly, projected water area, survey boundaries, beach furniture spacing, tree pits, pedestrian clearances, atlas gutters and visibility budgets. It samples transformed vertices and triangle centres for ground placement. The existing landmark check clips whole triangles against driving lanes and the bridge deck, checks repeated faces and tests representative views.

Both Hostman checks passed on 12 December 2026. The grounds alone use 18 meshes, 429 instances and 1,013,544 bytes of vertices and indices. The aerial test at (146, 116, −943) sees 83,313 triangles. At (1050, 150, −2075) the grounds are fully culled. Including the façade and roof, total landmark mesh storage grew from 12,589,968 to 13,817,304 bytes. The key 7 approach sees 492,017 landmark triangles across 43 batches.

For a quick placement view on Linux, the optional diagnostic sends a PPM image to standard output. It accepts `drone`, `plan`, `pool`, `club` and `beach`.

```sh
c++ -std=c++23 -O1 -Isrc tests/ResortView.cpp src/Map.cpp -o "$out/view"
"$out/view" drone > "$out/drone.ppm"
```

Set `out` to a build directory. The CPU diagnostic uses simple land and neighbouring building shapes, flat sea and solid leaf cards. It omits the live terrain slope, texture atlases, lighting and other scene layers. The lead will check the integrated Metal views.
