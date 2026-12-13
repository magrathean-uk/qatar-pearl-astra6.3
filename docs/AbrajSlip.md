# Abraj Street western exit

The exit to the west of the mosque leaves the two-way section of 256498985 at (−1347.64, −265.46). The next split, into 256499035 and 256499036, is just 8.11 m away. The ordinary corner builder cut 29.70 m along 256499046 and only 3.65 m along the short link. A straight kerb between the cuts ran down the exit lane. The footway then occupied most of the space where the queue turns west.

## Road construction

The Qatar overhead centred on (−1352, −253) shows the queue sharing a throat before a narrow island separates it from the through lane. I kept the original trim stations, map, traffic lanes and give-way positions. The private `AbrajSlip` fit replaces the two slip corners in the junction polygon before the road footprint is indexed. The near and distant meshes use that polygon and the actual seven columns of each adjoining ribbon. A shared edge runs along the short link and into the through corner until the rounded nose clears both turns. Paired sections follow the 3.30 m exit around the bend. The distant mesh keeps the intervening bend samples up to the first ordinary 14 m interval.

One 240 mm stone course surrounds the refuge. Its brick paving supports the existing lamp at (−1348.892, −251.709). The outer walk and island meet the unmarked 2 m footway 1047538509 along its mapped bearing. Kerbs drop from 120 mm to 12 mm at the crossing. The road stays at zero and the paint stays 10 mm above it. No extra asphalt layer covers the old kerb.

The fit checks the paired three-arm junctions, measured nodes, street directions, widths, trims, through-road landing, footway and triangle winding before replacing any geometry. Incomplete or incompatible sites keep the generic builder. No shared interface changes.

## Linux regression

`tests/check-abrajslip.sh` reads Motion's actual lane and connector samples, including both ways onto the slip. It selects by way and connection, independent of path numbering. On this map the exit is path 1839 and the incoming turns are 9521 and 9523. Only the test translation unit uses `-fno-access-control`. The script leaves the shared sources untouched.

A second scene retains identical roads and changes just the footway identifier in memory to exercise the generic builder. Vertical probes intersect the indexed road triangles in world space and check for missing deck, height errors, raised obstructions and overlapping asphalt. The quarter-metre survey uses both the requested 806 mm tyre offset and the original probe's 818 mm offset.

| Failed samples | Generic | Rebuilt |
| --- | ---: | ---: |
| Exit centre | 62 of 510, including 58 raised | 0 |
| Exit tyres at 806 mm | 94 of 1,020 | 0 |
| Exit tyres at 818 mm | 95 of 1,020 | 0 |
| Incoming turn centres | 11 of 59 | 0 |
| Incoming turn tyres at 806 mm | 11 of 118 | 0 |
| Incoming turn tyres at 818 mm | 10 of 118 | 0 |
| Neighbouring lanes and turns, both offsets and centre | 0 of 1,570 | 0 |

A second sweep covers stations 3.5 to 44 m every 50 mm, across ±1.30 m every 100 mm. It checks 21,897 points at each detail level. Transverse slices check the taper, kerbs and pavements. The test also checks the lamp footprint, the unmarked crossing, 36 nearby paint triangles, all paint and out-of-site road vertex signatures, and the generic fallback on a tiny map. The wider portable road check is `tests/check-roads.sh`.
