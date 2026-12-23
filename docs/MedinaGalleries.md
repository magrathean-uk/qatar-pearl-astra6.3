# The southern galleries at Medina Centrale

Two covered seating terraces face the splash court. On the opposite side of each terrace, a curved wall feeds the narrow basin facing Andalucia Way. The old map extrusion left a solid beige roof at 4 to 5 m with nothing underneath it.

| Side | Roof way | Fountain way | Extent east (m) | Extent south (m) |
| --- | ---: | ---: | ---: | ---: |
| West | 771591891 | 771591892 | 97.97 to 109.80 | 178.95 to 198.01 |
| East | 771591890 | 771591889 | 130.55 to 142.56 | 185.63 to 204.82 |

The [private builder](../src/MedinaGalleries.hpp) checks each pair independently. Both ways must be unique, closed and correctly tagged. It checks the roof heights and all 11 roof and nine water vertices against the survey within 75 mm. Either winding and any start vertex work. A missing partner, a split or a changed footprint leaves that roof on the usual Districts path. Only the two matched roof extrusions are skipped. The new meshes follow the normal Districts flush, with no random draws or changes to the shared scene interface.

## Fit to the film

The supplied Q_0148, Q_0151 and Q_0154 frames show five bays, a shallow roll on each shoulder of the canvas and a narrow raised crown. The two eaves have different lengths. Measuring each independently along the map puts a pair of posts at both ends and at each of the four internal divisions. Shared sections run from the 4 m girders to the 5 m crown. Three lighter bows divide each bay. The main ribs have pierced webs. The scallops, small finials and central pediment follow the plaza elevation in Q_0191.

Q_0157 and Q_0206 show the handrail returns, the collared feet and the turned planter bases. Q_0191 to Q_0200 show the wooden seats and the gallery steps. The limestone landing is 0.42 m high, with two lower treads. The shoes at the low ends of the handrails reach below bare ground at −0.105 m. The steps finish outside the central 10 m radius around (120, 192). There are no changes to the plaza surface, spray deck, pedestrians, roads, underground geometry or other water features.

The ashlar follows the three long wall chords, with the bends rounded above the kerb. Seven pots sit either side of a raised crest. Fourteen small round masks flank a central shield. Outlet heights, planter profiles, hidden fixings and seat dimensions are estimates from the film. The masks, narrow red-brown rails, fluted aggregate bowls and six courses of small blue tiles are modelled in geometry. The plants use the existing branch atlas.

## Water and distance

Terrain triangulates each original nine-point outline at 0.340 m. The gallery uses the same points **in the original order** and the same triangulator, so every diagonal agrees. A cobalt `Paint` surface sits 25 mm above the green water. The existing sheltered `Water` shader would turn the whole surface green again. A continuous tiled inner face runs below the new surface and the cream bullnose hides the joints of the separate Terrain strips. Only the street lip rounds off the intermediate corners. The full blue surface keeps the original footprint.

The streams are static parabolas with broken ripple rings. Their impact caps use the existing animated `Water` material. No new time input, dynamic instance, texture or shader is required. Small mosaic faces and streams end at 44 and 45 m. The shaft changes at 81 m. Beyond 172 m the canopy retains its full cross-section with the sag between bows removed. The wall and outer mouldings end at 640 m. The posts, girders, landing, cover and blue surface persist to the district horizon.

## Contact

The mapped ways are roofs, which the car passes under. The edge of each 0.42 m deck is solid and keeps it off the columns, benches and planters. The lower treads are not. Each of the four handrails has a post at its foot. The basins behind are solid on the mapped line.

## Portable checks

Run `bash tests/check-medinagalleries.sh` on Linux with the real map. A directory argument saves CPU projections as PPMs. The script compiles at most four files at a time.

The [test](../tests/MedinaGalleriesTest.cpp) reproduces the old floating slabs by withholding a fountain, then checks the installed pair. It probes the bearings, girders, vault profile and projected cover area at three distances, compares the 14 bed triangles with the live Terrain build and samples every original kerb segment. A second Districts build omitting just the two roof ways checks the other meshes and placements. The clearance check uses the road footprint and the pelvis and both soles of each pedestrian every quarter second for 200 seconds.

On the supplied map, all placed vertices clear the paved roads by at least 1 m. The nearest sampled pedestrian was 1.19 m outside the rectangular bounds of either gallery. Even the innermost stair edge leaves a clear strip of at least 10.19 m each side of the centre line.

The two galleries share their fittings. The 28 meshes use 1,175,556 bytes and 442 placements, including distance variants. The complete pair contributes 118,302 triangles close up and 2,352 beyond the masonry cut. The 4K culling check sampled 266 driver positions at 25 km/h on the two one-way sections of Andalucia Way. The galleries peaked at 59,151 triangles and 20 batches. The separate Districts test measured 108,406,548 bytes and a peak of 694,188 triangles across its 80 views.

The 13 depth-tested views include the surrounding buildings, roads, Terrain, Landscape and static StreetLife. The four approach views use the leftmost lane and the contracted driver's eye. The gallery appears to the left on both approaches. A roadside tree briefly obscures much of the northbound canopy. The blue wall remains visible. These projections use the portable rasteriser, which treats branch cards as opaque and omits Metal lighting, moving traffic and the cabin.
