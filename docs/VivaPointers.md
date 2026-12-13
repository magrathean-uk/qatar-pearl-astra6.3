# Viva Bahriya pointers (Drive 23)

Two blue signs at the Viva Bahriya circle (ring 151530026), private to the Signs layer in `src/VivaPointers.hpp`.
Hooks: `Signs.cpp` (`vivapointers::append` just before `boulevardsigns::append`, `vivapointers::contacts` in
`obstacles`) and `SignsModels.cpp` (`vivapointers::model` in `makeTemplate`). No public interface changes.

| key | where | what |
| --- | --- | --- |
| `viva_chevron` | garden lawn, u -3.75 v 21.0 in the basin grid (x708.45 z-201.18), turf y 0.17 | 1.30 x 0.43 m white board, blue tail cap on the left and three right-pointing blue chevrons, centre 1.18 m above the grass, two black cast posts with eight-flute bells, galvanised reverse. Faces west into the entry from 1028088163; board runs left to right along (+.242, +.970). |
| `viva_fork` | east splitter nose, x761.92 z-206.38, grade y 0.17 | 0.70 m blue disc, 30 mm white border, white stem splitting into two 45 deg arrowheads, centre 1.10 m, one black fluted post. 2.94 m south of the EastDates 2275 standard; faces traffic rounding the south of the circle towards exit 151530016 (yaw 61.9 deg). |

## Sources
- Close crops ringBoard26.jpg (Q_8930..8938), ringArrow26.jpg (Q_8974..8992), vivaSign26.jpg; signTri26.txt.
- The chevron triangulates to x702.04 z-200.24, on the circulating asphalt (camera drift). It is pulled in onto the lawn
  inside 22.4 m and slid about 3 m round the ring to the middle of the outer sector between the u=-7.5 and u=0 garden
  paths, outside the v=+15 path (basinPlan26: 7.5 m grid at 36.44 deg centred on the ring fit x723.945 z-215.842; the
  satellite offset of 6.2 m in basinPlan26.txt is image registration, the listed jet and palm cells are ring-centred).
  Posts sit at r 21.19 and 21.48 m, kerb apron starts at r 23.2 m.
- The fork disc uses the measured offset from the lamp cluster (+2.96 m south), not the noisier absolute triangulation.

## Guard
Centimetre fingerprints of ring road and area 151530026, garden 1037325235, entry 1028088163, exit 151530016 and
return 151530018, plus roundabout, lane, garden and grade tags. Any change, duplicate or loss drops both signs; a new
road through either seat (Planner::clear, 0.40 m) also drops both.

## Cost and checks
Two templates, 49,956 bytes together (24,912 + 25,044), 787 triangles, no atlas use. With pearl/medinaheads applied on top
(local stage) the Signs set is 55 templates, 1,596,996 bytes, under the 80 template and 2 MiB budgets.
`tests/check-vivapointers.sh` (Linux): placement, orientation from the entry and the ring, median ground under each
plinth from the built Roads/Terrain/Landscape meshes, basin cells and paths, clearances to landscape solids and other sign
contacts, face colours read by ray from the driver, changed-map guard, unrelated placements unchanged, byte budget.
