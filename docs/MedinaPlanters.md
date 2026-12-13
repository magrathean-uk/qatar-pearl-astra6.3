# Medina Centrale court planting

Four low limestone beds turn back towards the [gallery steps](MedinaGalleries.md) on either side of the [splash court](MedinaSplash.md). The south hedge is the taller, darker one on the left when walking west. The two lower beds stop on the court side of the Debs W Remman walk. The restaurant terrace, the cross paths, the two flights of steps and the eight painted flowers remain clear.

## Setting out

The axes are the same as the registered pad, centred at world (120.836, 190.857). Local u increases east along the line (0.984, 0.178), local v south along (−0.178, 0.984). The 36 pixel/m floor mosaic sets the scale and the outer petals locate each sweep. Film 05 at Q_0157 to Q_0177 shows the difference in height across the court. Q_0188, Q_0191 and Q_0194 show the rounded ends and narrow cream cap. Q_0197 to Q_0209 show the hedge shoulders, dark soil and scattered rose colour near the stairs.

The curves are fitted estimates between the visible corners. The stretched foliage and dark occlusions in the mosaic give no reliable ground positions. Five setbacks per side define the changing curvature, with a shallower scallop north and a shorter return at the south-east steps. The two wall prototypes have different depths and each instance fits the available width.

## Tree centres

These are the centres of the six open planting bowls in the generated beds. They are suggested trunk positions, not surveyed trunk locations. World x and z are in metres. Start trunks slightly below the recessed soil at y = 0.332 m. Each has a clear radius of at least 0.30 m before any shrub or coping. No tree is part of this layer.

| Bed | Local u | Local v | World x | World z |
| --- | ---: | ---: | ---: | ---: |
| South-west, gallery | −10.4192 | 11.0900 | 108.6091 | 199.9152 |
| South-west, walk | −4.5882 | 11.1200 | 114.3417 | 200.9827 |
| South-east, walk | 4.4143 | 11.1900 | 123.1879 | 202.6541 |
| South-east, gallery | 9.5730 | 11.2200 | 128.2589 | 203.6019 |
| North-west | −5.4400 | −10.4300 | 117.3395 | 179.6252 |
| North-east | 8.9030 | −10.4650 | 131.4596 | 182.1439 |

## Cap and floor seam

The front face is bedded to y = −0.133 m. A shaded joint at 0.305 m runs under the projecting cap. Its eased shoulders reach a flat 224 mm top at 0.438 m, 18 mm higher than the gallery landing. The inner rebate ends on the exact triangulated soil boundary at 0.360 m. Each root bowl replaces a hole in the soil and slopes down 28 mm. The soil, rim and bowl share edges with no concealed flat lid.

The original jade rubber ends at |v| = 8.65 m. The infill starts on that edge at the same y = 0.05172 m with the same tint and texture coordinates. The original sandstone threshold falls away beneath it. The infill reaches inside the toe of the curved wall. A short chamfer and buried skirt close each exposed return. The gallery risers, nosings and pots retain their own geometry. The new wall never caps a step or the adjacent basin.

The solid clipped bodies use the [hedge material](Hedge.md). Separate fans of leaves soften the upper edges. Low rounded shrubs occupy the rear of the beds, with folded rose and pale pink blossoms in small groups. The highest tips reach 1.476 m south and 0.947 m north. The southern beds stop at v = 12.182 m and the northern ones at −11.277 m. The nearest mapped walk centre is 1.613 m away, leaving 0.613 m beyond the edge of the 2 m walk.

## Integration

The private call is in `medina_splash::build`. A fresh Scene exports just the isolated pad. During Terrain assembly the scene already contains instances and the call adds the dry beds before the pad. This distinction keeps the surface export usable on its own. The current hook relies on Terrain retaining that build order.

Both layers require the surveyed node, ring, connecting paths and the two registered gallery and basin pairs. The fountain amenity controls only the wet court. If that tag changes on an otherwise unchanged site, the dry beds remain. The planting also requires the surveyed return walks 771591896 and 771591897. A missing or ambiguous return, or a path or water feature crossing a reserved bed strip, suppresses the garden without suppressing a valid pad. No changes to TerrainField, the street graph, Landscape, shaders or assets are needed.

The wall, soil, apron and clipped bodies run to 420 m. Smaller shrubs end at 130 m. Rear blossom sprays end at 74 m, the hedge flowers at 58 m, masonry joints at 52 m and the leaf sprigs at 48 m. The shared shapes use eight meshes, 353 placements and 273,984 bytes of vertex and index data. Their combined triangle counts are 29,584 up close, 19,664 at 60 m and 8,504 at 200 m.

## Portable checks

Run `bash tests/check-medinaplanters.sh` on Linux. It checks registration and fallback, outward winding, welded boundaries, top area, texture coordinates, instancing and distance cuts. A 1 cm plan projects the indexed geometry of the actual gallery steps, rubber, petals and planting. It checks 660 cross sections through the seam and six 300 mm clear root radii. The full Terrain comparison disables only the dry layer and checks every other mesh and placement. The map retains 1,009 paths and unchanged water geometry.

The existing checks are `bash tests/check-medinasplash.sh` and `bash tests/check-terrain.sh`. For native review, the supplied piazza21 m6 view looks west at both profiles, m19 checks the north restaurant opening and m18 shows the two curved edges from above.
