# Daylight road paint

The approved driver mock shows a broken grey-white dash with visible aggregate. In the Street 201 stills the wear changes between dashes. The middle of Q_0870 is heavily pitted, while Q_0876 has a more intact core. Q_0882 shows lighter wear on the broad crossing. The Boulevard edge is scuffed at Q_7974 and almost solid at Q_8007 and Q_8022.

Approximate grey levels inside selected stripes, using small slanted samples at the original resolution. Values are mean ± standard deviation on a 0 to 255 scale. These are visual references taken before the change. Exposure, resolution and alignment differ.

| View | Footage | Original simulation | Mock |
| --- | ---: | ---: | ---: |
| Street 201 near dash, 0870 | 143 ± 34 | 224 ± 1 | 175 ± 30 |
| Boulevard right edge, 7974 | 223 ± 20 | 231 ± 1 | |
| Boulevard right edge, 8007 | 236 ± 2 | | |

## Material

Only the main opaque RoadMark case calls `markWear::apply`. Define `PEARL_MARK_WEAR=0` when compiling Pearl.metal for the original material. The default is 1. Night and moving objects bypass the change. All existing geometry, depth, atlas lookups, mirrors, material codes and temporal treatment stay in place.

* Upward neutral paint qualifies. The ochre Marsa Plaza bands, yellow Marsa ramp triangles and forecourt line, and warmer Marina Court inlays retain their authored finish.
* The world gradient of U distinguishes normalised ribbons from world-mapped crossing bars and arrows. Narrow 120 mm lane stripes show the most wear. Wider 150 mm boundaries and brighter pigment retain more paint. This is a material heuristic across the whole map. Broad decals get mottling without a false edge at world U = 0 or 1.
* The material reuses the asphalt grain and pores plus one rotated, mipmapped read of the same noise tile. Clusters roughly 90 mm across expose more aggregate near the edges. A slower variation changes the wear along each run. The shader reduces linear reflectance by at most 88% and increases roughness towards the asphalt value. It never discards fragments or samples the underlying road.
* Pixel footprints come from eye-relative XZ derivatives for precision. The fields stay anchored in world metres. The grain, pits and chips fade separately. Unresolved chips converge to estimated mean coverage so the stripe stays visible as the view recedes.

## Checks

Run `bash tests/check-markwear.sh` on Linux. It exercises the scalar shader functions with synthetic tile channels, skewed gradients, both switches, excluded pigments, edge wear, reflectance bounds and convergence. The native comparison should also check the near dash, crossing and cleaner through lines while moving out to 60 m, with a matching night pair. The portable test does not emulate Metal filtering, lighting or temporal AA.
