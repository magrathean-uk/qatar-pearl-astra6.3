# Qanat canal masonry

The film passes under footway 449691511, the 19.60 m crossing between the green awnings and the blue corner building. The same construction applies to eight more pedestrian arches. The merged crossing on 772099154 has pale stone sides, diagonal ashlar, a dentil course and an open balustrade. Its shop buildings and gates are outside this terrain change.

## What to compare

| RC16 view | Canal walk reference | Look for |
| --- | --- | --- |
| arrival16 and full16 f050 | 04 at 198 and 228 s | Straight flights rise to a level crown. Small horizontal clay courses run behind the narrow stone ring. The ends sit on stepped stone, clear of the green tide edge. |
| arrival16 f051 | 04 at 213 and 228 s | Staggered joints, occasional faded pointing, a projecting key and two narrow mouldings. The top cap carries panelled posts, bracket plates and crossed iron loops. |
| arrival16 f052, brick and stones | 04 at 228 and 468 s | Large vertical slab joints and a darker exposed foot below the clean quay face. Look for a continuous waterline at the corner and no flashing in the reflections. |
| Grand crossing, looking west along the canal towards X -514, Z -683 | 04 at 453 s | Pale diagonal masonry and turned stone spindles under the handrail. No red infill or iron loops. |

An additional grand crossing view can use `--eye -478 0.45 -683 -90 2 --vfov 36`. The named RC16 images show the previous build. Use the same cameras and sun to assess the change in Metal.

## Construction

Terrain selects the ten paths after its existing road, Gewan and parallel-path filtering. Each placement joins the mapped ends. Two ordinary sizes use a longitudinal scale and the grand span uses its merged width. The path end positions, openings in the quay railing, coastline, water, road surfaces and park grade stay with their existing owners. The templates follow straight chords between the ends. The largest intermediate map point offset from its chord is about 16 cm on the wide crossing.

Each size has three meshes. One contains the stepped deck, abutments and concrete soffit. Each face uses the same side mesh, rotated for the opposite side. At 105 m from that face's bounding centre the more detailed side switches to a complete simpler face with matching bounds. It keeps the curve, jambs, posts and handrail. The original 1,500 m and 2,500 m bridge distances remain. The grand bridge reuses Terrain's turned baluster template.

The spandrel is cut into convex strips between the segmented circular arch and the cap. Clipping these strips in course coordinates fits the ends of the units to both slopes. Ordinary courses are 69 mm high with a nominal 267 mm module and a 1.6 mm lip at the bed. The clay and mortar form one tessellated surface. The larger blocks on the grand crossing rake away from the key. The dimensions, tints and weathering are estimates from the supplied images.

Only the eight Qanat canal cut rings select the slab and tide treatment. The wall keeps its original location, coping and rail positions. The upper stone ends at a shadow joint about 54 cm above the water. Muted ochre and olive bands vary locally at the foot. Water and reflections use the existing materials and renderer.

## Portable measurements

On Linux Hostman, `bash tests/check-canalarch.sh` used the shipped map and extracted the four existing 05-bridge keys from `tools/film/render.sh`. The guard disables only the named selections in a second in-memory map to measure the difference against the generic terrain. `bash tests/check-terrain.sh` also passed.

| Terrain measure | Generic | Qanat detail |
| --- | ---: | ---: |
| Unique vertex and index bytes | 46,969,392 | 54,315,432 |
| Triangles | 625,424 | 714,650 |
| Placements | 34,923 | 34,627 |
| Footbridges | 23 | 23 |
| Folded triangles in all terrain | 472 | 472 |

The increase is **7,346,040 bytes** including the adjoining wall treatment. The nine bridge meshes together hold 5,969,592 bytes and 73,514 triangles. The guard validates winding on these meshes and wall strips, compares near and far bounds and clay coverage, checks the landing heights and locates the new wall joints on all eight rings. All water meshes match the generic build byte for byte.

The ten end-to-end distances range from 19.60 to 29.02 m. Central soffit heights range from 2.721 to 2.929 m above water. At half-metre intervals across the central 9 m, the bridge structure cleared 1.8 m above water. On the film route at 24 fps, 18 eye positions were under the structure with a minimum vertical gap of **1.142 m**. These measurements cover the generated bridge surfaces. They do not assess boat hulls or neighbouring building clearance.

The previous blue corner building reaches into the bank at the right landing in f050. Its footprint has not moved. Native lighting, aliasing, reflections and the 105 m detail transition still need the lead's app comparison.
