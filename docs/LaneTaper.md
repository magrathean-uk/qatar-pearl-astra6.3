# Lane taper: lane-offset joins on near-straight connectors

Brief (wave35n): the start 7 / seed 3201 spillback drive (tests/check-exitrelease.sh --spillback) crawls through
near-straight connectors that step 1.4-1.7 m sideways in about 2.4 m where the mapped lane layout changes
(docs/ChassisArc.md). The engine has no lane taper: the Motion.cpp candidate below was tried and rejected, and this
note is its record. Owner files: tests/LaneTaper.hpp (pure geometry), tests/LaneTaperTest.cpp,
tests/check-lanetaper.sh, this note.

## Cause

makeConnector trims 0.8 m off each lane end when the turn is under 0.1 rad and lays a cubic Bezier between the two
trimmed ends. When the lane ends sit at different lateral offsets (a lane-count change on a one-way, whose lanes are
centred on the way polyline; or a two-way way whose right lane is 1.55 m off the polyline meeting a one-way centred on
it) the whole step lands in that Bezier. 1.55 m in 2.4 m peaks above 1.3 1/m; the reserve ceiling (0.425 rad on
2.85 m) is 0.159 1/m and the gentlest half-cosine shift of 1.55 m within it needs about 6.9 m along.

## Survey (shipped map, Motion::init only)

`bash tests/check-lanetaper.sh --survey` lists every connector with |turn| <= 0.3 rad and a lateral step of 0.3 m or
more (1,135 on stock), its Bezier peak, the half-cosine length the reserve needs, and the room each lane end has
towards the step under fitLanes' legal bounds (own carriageway; on a two-way way 0.25 m out of the oncoming half).

- Stock: 1,135 such connectors, 559 with a Bezier peak above the reserve, 76 two-way into one-way.
- One-way lane-count changes (3 to 2 lanes, 4.65 to 3.10 m) have metres of legal room on the wider carriageway.
- Two-way into one-way (dual carriageway splits) do not: 0.31 m on the two-way side (oncoming half) plus 0.46 m on
  the one-way side (its kerb) against a 1.55 m step. At the node itself no lateral position is legal for both ways,
  so no connector geometry can be both smooth and legal there; that needs the real split geometry in the map.

## Candidate tried and rejected (hook.patch in the job directory, not applied)

Near-straight (|turn| < 0.1 rad) joins with a step of 0.5 m or more lengthen their trims on a 9 x 9 grid: inbound up
to the stop-line floor (largest half width of the other ways at the node + 0.8 m, so stopTrim is unchanged), outbound
up to 0.45 of the lane, keeping the pair with the lowest Bezier peak whose every point stays inside fitLanes' legal
envelope of the way it lies over. Surveyed Bezier peaks above the reserve fell from 559 to 444.

Linux Hostman, HEAD 0cf3516, stock against candidate:

| drive | stock | candidate |
|-------|-------|-----------|
| 7 / 3201 spillback, 120 s | 834.1 m (FAIL, need 900) | 875.4 m (still FAIL) |
| 7 / 3201 spillback, 170 s | 1463.6 m, stop 1.71 s | 1420.8 m, stop 2.78 s |
| incident 9 / 3201, 120 s | 1153.5 m, stop 0.33 s | 797.8 m, stop 47.42 s, 739.5 m at 75 s (FAIL) |
| incident 9 / 12345 | 1238.0 m | 1245.9 m |
| shipped 7 / 3201 | 641.6 m, stop 7.93 s | 776.9 m, stop 1.71 s |
| shipped 9 / 12345 | 1280.9 m, fleet gap 0.501 m | 1290.7 m, fleet gap 0.049 m |
| check-waitrecovery | exit 0 | exit 123 (2/2004 stop 30.61 s, 3/2004 fleet gap 0.005 m) |
| check-exitpair | pass | pass |

Longer connectors start earlier, so the queue and merge decisions on those approaches change: the 9 / 3201 fork
queue returns and WaitRecovery fails. Not acceptable.

## Recommendation

- Two-way into one-way splits (76 on the map) have no legal smooth path at the node under the current envelope rules;
  the fix belongs to the road builder: model the split taper (the one-way's first metres offset towards the two-way
  lane, or the two-way carriageway widened over a taper) so the lane ends line up before connectors are laid.
- One-way lane-count changes could take a taper on the wider carriageway, but any lengthened connector moves the queue
  and merge timing on its approach; it needs the full endurance and waitrecovery gates per change and probably a
  matching conflict rebuild, not a local trim change.
- Neither is a tolerance or test change; the spillback 900 m target stays failing on stock as before.

## Check

`bash tests/check-lanetaper.sh` (Linux, seconds): geometry checks, LANETAPER PASS. `--survey` adds the map survey
(Motion::init only, about 20 s). Only the survey build includes Motion.cpp, to read the road graph; it is a
diagnostic and changes nothing in Motion.
