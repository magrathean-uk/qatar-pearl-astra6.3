# Viva Bahriya entrance wall

The garden entrance wall on the paved island right of the driver leaving the east circle (151530026) onto Pearl Boulevard (151530016), filmed in Drive 23 frames Q_8967 to Q_8980. Before this change the island was blank in the Q_8976 view.

`src/VivaWall.hpp` is private to Terrain. `buildTerrainStats` calls `vivawall::build(scene, w)` after the East Lawn gardens. It appends two meshes and two instances and changes nothing else.

## Measurements and fit

- The front cap corners were triangulated across the film views (builds/scripts/triWall26.txt). The top left corner is at x 759.204, z -186.719 and the top right at x 752.377, z -179.403. The cap is 10.0 m long on the bearing (-0.682, 0.731), with an RMS of 0.8 px. The cap is 1.78 m above the turf.
- Along the cap, the crest centre is at 1.63 m, the first V at 2.78 m and the last A at 7.80 m. These are used exactly.
- Offsets across the wall are reliable only to 1 to 3 m. The wall keeps its measured bearing and line, then slides back from the kerb in 5 cm steps, up to 1.5 m. It stops at the first position where every 0.5 m station of the flower bed has at least 1.20 m of depth before the mapped footway 911474338 ribbon (half width plus 0.12 m). The footprint must also stay clear of the carriageway, the road paving and buildings. Each station keeps up to 1.55 m of bed, so the front edge follows the footway. On the shipped map the wall slides back 0.40 m and the bed is 1.35 to 1.55 m deep.
- The base is the highest terrain under the wall and both extensions. On the shipped map this is -0.055, the garden grass behind the right end. The worst step to the bare land in front is 5 cm. The footing is buried 0.22 m and the bed edging 0.12 m, so nothing floats.
- Registration uses exact centimetre fingerprints of footway 911474338, road 151530016, circle road 151530026 and garden 1033522181. If any of these changes, nothing is built. `vivawall::enabled()` is a local A/B switch for tests.

## Geometry (local x along the cap, y up, z out of the face)

| Part | Size |
| --- | --- |
| Footing and plinth step | x -0.12 to 10.12, y -0.22 to 0.36 |
| Limestone body, 0.46 m thick | y 0.36 to 1.60 |
| End piers (returns), 35 mm proud | 0.47 m wide, to 1.62 |
| Narrow band under the cap | y 1.47 to 1.53 |
| Drip moulding and cap with front bevel | y 1.60 to 1.78, x -0.04 to 10.04 |
| Bronze capitals VIVA BAHRIYA | 0.34 m high, 32 mm relief, 50 mm strokes with serifs, drop shadow, tracking 0.33 m or more between centres |
| Crest | ring 0.215 m radius with a relief date palm and lateen sail, at 1.63 m, height 1.25 m |
| Front bed | mounded foliage to 0.37 m under dark leaf hummocks rising towards the wall, clustered rich orange and deep yellow marigold heads to 1.11 m (the lower third of the capitals), stone edging (see Planting) |
| Left extension | raised strip 3.3 m with low cream, pink and red planting, plus the dark cut hedge (1.50 m) running back 2.5 m |
| Right return planter | 4.8 m low wall with coping at 0.62 m, plus a cream and red strip |

There are no photo planes. The materials are Stone, Metal (bronze tint, not the reserved falcon UV pair) and Leaves. Solid foliage uses U >= 4, and the hedge uses the clipped hedge contract (U in [0,1], V = -65536). The separate lamp standard in front (mast, 7.99 m along and 2.34 m out) is not built. It belongs to Landscape and was not measured for safety. No physical barrier is added, because Terrain does not emit `Scene::barriers`.

LOD: the near mesh (1,290 KB, 0 to 150 m) and the far mesh (14 KB, same silhouette in boxes with the bed as colour, 140 to 1200 m). The total delta is 1.244 MB against the 1.3 MB target. The Terrain layer is 50.4 MB of its 55 MB budget.

## Planting

Matched to the Drive 23 views (VivaWallP26, Q_8976) rather than a geometric row: each bed is a low mound carrying staggered plants on a jittered grid. A plant is a deep green leaf hummock (top, an irregular seven-vertex shoulder and a skirt sunk 2 cm into the mound, so nothing floats) with a cluster of flower heads on it. Each head is seven vertices: a deeper centre and six petals at uneven radii, tilted on its own normal up, outwards and slightly towards the road, with the underside petals in their own shade. Plant size, leaf height, head count, head size, tilt and colour all vary per plant; colours come in drifts of rich orange and deep yellow. All plant vertices are solid Leaves at u 6.5 (still under the breeze, outside the atlas and petal-light ranges); no glow.

- Main bed: 0.26 m spacing, leaf height 0.70 m at the wall falling to 0.36 m at the edging, 2 to 4 heads up to 55 mm radius. The tallest heads reach 1.107 m (lower third of the capitals ends at 1.143 m), 90% are under 0.87 m. The front line overhangs the inner lip of the edging unevenly but never passes its outer face.
- Return strips: 0.24 m spacing, 0.11 to 0.15 m leaves, 2 or 3 cream, rose or red heads; tops stay under 0.38 m.
- 449 plants and 1,273 heads (Stats::clumps counts heads) across the three beds.

## Evidence

`bash tests/check-vivawall.sh` (Linux lane) checks the following:
- Registration and the 1 cm control.
- With the switch off, all other Terrain meshes are byte-identical.
- The byte delta and budgets.
- The cap at 1.78 m and the 10.0 m front.
- The inscription text, order and stations.
- The LOD bands and the transform.
- From the Q_8976 eye (circleShots26.txt), the face turns towards the camera and the letters read left to right in frame. The first V is at (1290, 668) against (1265, 648) filmed.
- No vertex or centroid lies on the carriageway, the road paving, a marked footway (closest 0.05 m) or a building.
- Seating.
- Planting: every plant triangle faces its normals, bloom tops reach the lower third of the capitals and no higher, the bed rises towards the wall, varied heights (SD 0.12 m), orange and deep yellow both above a quarter, low return strips, leaf mass and flowers in every 25 cm of the main bed, and an uneven front line.
- Every Landscape solid, Landscape instance and sign post stays at least 0.3 m outside the footprint. The two nearest palms are at local (-2.5, 4.9) and (-9.8, -0.4), and the lamp is at (-4.4, 7.4).
