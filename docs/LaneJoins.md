# Joins of two ways with different widths

The builder joins ways that meet end to end into one chain and resamples it at about 6 m. A section takes the road of the vertex after it. Where a wide way hands over to a narrower one, the last section of the wide way therefore had the narrow half width already. The outer lanes lost their asphalt over the last 6 m or so, while Motion keeps every lane at full offset up to the shared point. [HayrTaper](HayrTaper.md) and [LaneFlare](LaneFlare.md) repaired this fault at surveyed sites. `src/LaneJoins.hpp`, private to `Roads.cpp`, does it at every other join.

| Join, wide to narrow | Lanes | Half width |
| --- | --- | --- |
| Lusail Street 563391885 to 1275703896 | 5 to 4 | 9.00 to 7.20 m |
| Legtaifiya Street 558493033 to 1033931569 | 3 to 2 | 4.95 to 3.30 m |
| Ras Bu Omran 770034965 to 770034966 | two-way to one-way | 3.10 to 1.55 m |
| Garage aisle 1054586899 to 770072516 | two-way to one-way | 2.90 to 1.45 m |
| Golf Course Street 1041555929 and service road 1308121141 | 3 and 1 | 5.25 and 1.45 m |

## Construction

* The wide way holds its half width up to the shared point. The narrow way tapers from it in a straight line and reaches its own width at the first existing section at least 10 m on, or at the end of the chain. No sections are added and their road labels stay as they are.
* The near and distant ribbons, kerbs, walks, gutters, grates and service covers use the same sections. The outline also goes into the public footprint.
* Lane dividers change at the shared point instead of up to two sections early. On major roads the edge lines follow the taper.
* A step of half a metre or less in half width is left alone. It takes no wheel off the asphalt.
* Joins that come before a wider way need nothing. The wide road already starts one section early there.
* The receiving ways of LaneFlare, HayrTaper and the Lusail feeder are left to those repairs, which start from the uncorrected sections. A join inside a junction belongs to the junction's patch.

Golf Course Street and its service road leave the same point in nearly the same direction, at the edge of the map. One ribbon round that fold turned its section sideways over the start of both roads. Two ways of different widths that double back by more than 120° are now two chains with square ends. This also applies to 548585877 with 449855341 and to 615985492 with 365818038. The first part keeps its chain number and the second goes to the end of the list, so dashes, patches and covers on the second part move.

## Check

`bash tests/check-lanejoins.sh` finds every point where exactly two road ways of different widths meet. It follows Motion's own lanes and connectors for 14 m either side. Each lane centre must have asphalt at deck height. Wheels and connectors must too, with nothing raised above 40 mm on them, except at bends of more than 45°, where every ribbon in the city narrows at the mitre. The five joins above are checked in the distant band as well, and the kerbs beside the wide way at Lusail Street and Legtaifiya Street must be closed.
