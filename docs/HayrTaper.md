# Hayr Al Khirregana lane drop

Street 101 runs north as a one-way carriageway. Way 1034262493 has three 3.1 m lanes (9.3 m) and hands over to the two-lane way 1034262494 (6.2 m) at the shared node at x −43.67, z −85.06. Motion keeps all three lanes at full offset up to 0.8 m before that node. The three connectors 12644 to 12646 then reach the two receiving lanes within 2.4 m.

The builder resamples each chain at about 6 m. A section takes the road of the following vertex, so the last incoming section at 35.19 m already used the receiving 3.1 m half width. The incoming carriageway closed in over 6 m, starting 12 m before the node. Both outer lanes lost their asphalt. The kerb probe then found the wider incoming cover just beyond the narrow edge and opened both verges at that section. Kerbs and paving disappeared on both sides, and the native views show the abrupt notch.

The approved native views (k1034262493A to F), `hayrLane22.jpg` and the north-up aerials `hayrFlare22.jpg` and `hayrTrio22.jpg` show one continuous kerb on both sides. The mapped centreline and the five Motion lane paths are symmetric about it, so the taper is symmetric too.

## Road construction

`HayrTaper.hpp` is private to `Roads.cpp`. It checks both ways (geometry, class, lanes, widths, walks), the southbound way 1027487499 and the five chain vertices around the node. All five must be untrimmed, level, stored with traffic and on the two straight mapped segments. Any mismatch leaves the generic road.

* The two incoming sections before the node keep the incoming 4.65 m half width.
* The receiving road tapers linearly from 4.65 m at the node to 3.1 m at its first mapped vertex, 11.43 m on. It passes through the existing intermediate section at 3.875 m. That is a 1:7.4 taper on each side. No sections are added.
* Section road labels are unchanged. The kerb rows, walks, gutters, grates, service covers, public footprint (`onCarriageway`, `onPaved`) and the distant ribbon all use the same sections.
* Paint: the incoming dividers at ±1.55 m now run to the node, and the receiving centre dashes start there. One stray centre dash in the middle lane, 5.3 to 2.3 m before the node, goes. Dashes are phased on chain arc length, so every other dash stays where it was.
* The generic build restarted both kerbs after the false opening. Rows from the node on keep that restart's wear phase, so the kerbs beyond the site keep their exact tint.
* Travel left (median): the widened walk would have crossed the southbound carriageway's walk by up to 0.23 m. Each straight walk panel between sections is held under that walk's rear line, 2 mm clear. The walk narrows to 1.77 m at the node and is back to 2.0 m by 5.7 m on. The two walks meet with a joint of 3 cm or less at the node. Past the node the planted joint widens with the receiving kerb, as it does further along.

Other joins of two widths use [LaneJoins](LaneJoins.md), which leaves this one alone.

No map, Motion, traffic, lane count or public API changes. The two LaneFlare sites are unaffected.

## Linux measurements

Run `bash tests/check-hayrtaper.sh` from the project root. It builds the real map twice, the generic baseline negating 1034262493's id in memory. It intersects the instanced triangles against Motion's real paths and requires the following:

| Check | Before | After |
| --- | ---: | ---: |
| Incoming three lanes, centre (484 samples at 0.25 m) | 44 missing | 0 |
| Incoming lanes, tyres ±0.806 m (968) | 68 missing, 16 raised | 0 |
| Incoming lanes, tyres ±0.818 m (968) | 70 missing, 16 raised | 0 |
| Lane-drop connectors 12644 to 12646, centre (33) | 2 missing | 0 |
| Connectors, tyres ±0.806 m and ±0.818 m (66 each) | 8 missing, 8 raised | 0 |
| Receiving lanes 3811 and 3812 near the site | 0 | 0 |
| All five lanes and three drops at 0.10 m, detail band (6,191) | 528 missing, 140 raised | 0 |
| Same, distant band (6,191) | 728 missing | 0 |

The lead's tour probe (`centreCoverage21c`) counted 36 centre and 104 tyre misses for the same street with its own sampling.

* There are 1,565 neighbouring traffic points within 14 m, with no regressions and no duplicate decks.
* There are 1,100 cross sections from 24 m before the node to 15 m after it, on both sides. Each has continuous asphalt to the expected width within 6 cm and steps of 3 cm or less. The kerb is at full height and the walk paving or utility strip stays continuous. The footprint queries agree, and there are no overlaps, holes or far-band gaps.
* Both Landscape lanterns in the site (−48.355, −79.323 and −42.238, −95.148) stand fully on one walk.
* There are 28 paint triangles in the site, all seated on asphalt at 10 mm. The dividers run on to the node, with no centre dash before it.
* All 16 grates and covers sit on asphalt or on the walk.
* Every triangle outside the site is byte-identical to the generic build.
* Road meshes go from 102,023,004 to 102,018,852 bytes, under the 98 MiB cap.
* Fallbacks: a shifted approach, a changed lane count, a truncated receiving way and a missing receiving way each give the generic mesh exactly.

`check-laneflare`, `check-roads` and `check-roadpaint` also pass.
