# Marina Way 30

Road 1054586897 passes through the two-storey arcade between Porto Arabia towers 30 and 31. Building 876258924 used to put a shop wall across each end of the drive. The replacement keeps 45 surveyed corners and their adjoining wings, cuts two full-depth stone arches and leaves the waterfront end of the court open to footway 1413610311.

## Survey and interpretation

The supplied `survey/lanes17/marina30.jpg.source` bounds project to x −796 to −574 m and z 515 to 745 m. That is 222 × 230 m centred on (−685, 630). The image has 804 × 757 pixels, so measuring each axis separately matters. The roundel near pixel (416.5, 255) is about 1.4 m from the last road node. Its outer drive measures roughly 31 m across.

The model centres the court at that node, (−681.64, 591.28). Local positive z points out to (−648.93, 624.91). The inbound heading is −44.2°. The approach is 6.2 m across. The arches span 11.08 m to include both pavements, at 14.65 and 29.40 m from the centre. Piers follow a 16.69 m radius. The shop backs follow a wider arc with the two final bays fitted to the mapped wings. The deck joins those wings at the original 10 m roof height.

The aerial supports the red-brown circular drive, pale border, darker centre, covered walks and quay opening. The compass pattern, bay count, shop finishes, lamps, upper windows, numerals and vertical proportions are architectural estimates. The paving is one tessellated surface with a 6.82 m medallion and a 15.56 m outer radius. It rises locally over the existing kerbs and eases down across the quay side. Straight driving stays on the low centre strip.

## Integration

`src/MarinaThirty.hpp` is private to Districts. Registration checks the way, height, vertex count and six surveyed points relative to a fixed corner. A changed footprint falls back to the usual Districts path. Near and far instances share bounds. Bay trim changes at 116 m, hanging fittings end at 143 m, portal detail changes at 183 m and fine paving at 231 m. The arch openings, gallery floors, shop backs, soffits and roof survive those changes.

The map and traffic are unchanged. The mapped outline is solid across the two mouths only, so the builder also supplies the shop fronts, the portal returns and every pier as contact. The nearest is 2.44 m from the carriageway. Both lanes and an 11.9 m radius lap clear the original collision edges. Wider turns can meet the footprint inside the outer paving. Its nearest two tips flank the court opening at (−670.013, 598.825) and (−674.332, 603.240). The source Landscape layer places a tree at (−680.903, 601.259), 10.0 m from the centre. It occupies the inner turning aisle and needs a separate Landscape adjustment.

## Portable checks

Run `bash tests/check-marina30.sh` on Linux with the source, test and map staged. An optional directory argument saves eight CPU projections. These use solid colours for atlas panes. Look through both arches from the road and court, under the coffers, along the gallery, back from the quay, down the covered walk, vertically over the circle and obliquely across the street wing.

The check clips transformed triangles from every distance band against the drive, circular aisle and waterfront path. It checks arch profiles, shop depth, paving, finishes, pavement, sight lines, the retained corners and roof. Motion drives both lanes and a complete lap using the original map and road barriers. The separate integration run also loaded the world fixtures. The minimum overhead height across a 6.44 m corridor is 5.533 m above the road datum at a pendant.

Linux Districts measurements on 13 December 2026 use the supplied map and the 3840 × 2160 opaque pass.

| Measure | Before | With arcade | Limit |
|---|---:|---:|---:|
| Mesh bytes | 105,481,284 | 106,519,248 | 110,000,000 |
| Instances | 134,840 | 134,897 | 140,000 |
| Peak triangles across 80 standard views | 694,211 | 694,726 | 700,000 |
| Peak batches across 80 standard views | 764 | 771 | 2,000 |

The 24 additional views at the street entrance, in the passage and in the court peak at 443,093 triangles and 525 batches. Native lighting and reflections are left to the integrated Metal capture.
