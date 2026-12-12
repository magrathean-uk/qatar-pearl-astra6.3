# Piers A and B: measured western berths

Pier A (way 1056573586) and Pier B (way 1056573585) carry the berths measured in [WestBerths.md](WestBerths.md) and [ref/WestBerths.csv](ref/WestBerths.csv) instead of the generic pontoon rows. Code: `src/StreetLife.cpp` (pontoon and berth sections) with the table in `src/WestBerths.hpp`. Test: `tests/check-berths.sh` (`tests/BerthsTest.cpp`).

## Guard and fallback

- The table applies to a pier only while its way matches the recorded outline point for point (count and every vertex within 2 cm, `man_made=pier`, `floating=yes`). A changed way adds the note `measured berths skipped: pier way …` and keeps the generic berths there. A map without the piers builds as before.
- With both outlines matched they close one ring. The ring is drawn as one full-width wooden walk at float height with its rubbing strip and grey float on every face and service pedestals every 12 m. The old split outline strips (2 m each, gaps over 4.5 m not paired) are not drawn there any more, so no water is decked over and nothing raises water under any other bridge. With only one pier matched, each edge pairs with the facing edge up to 16 m away and draws a half-width trapezoid to the midline.

## Rows

| Row | Edge | Boats | Rule |
| --- | --- | ---: | --- |
| Pier A | NE face, segments 1–11 | 13 | stern-to |
| Pier B west | inner west face, 30–36 | 12 | stern-to |
| Pier B east | inner east face, 21–28 | 12 | stern-to |
| Pier B outer | outer east face, 12–19 | 12 | alongside |
| Pier B top | outer north face, 11 | 6 | alongside (from west-k15n.jpg, no survey points) |

- Stern-to: the transom stands on the surveyed spot along the edge, 1.15 m off the pontoon face plus the extra the oblique stern corners need. The heading is the survey's; within 4° of the local perpendicular (chord of the edge over the beam) it snaps to the perpendicular, and is capped at 26° off it. Crossed stern lines to deck cleats, lazy lines from the bow and an 11 m fairway box ahead of each bow, as the generic rows.
- Alongside: the hull follows the chord of the real edge under its whole length (continuous arc length over the way, not one short mapped segment), clear of any bulge, 0.42 m off the face. Past the end of a pontoon the hull keeps the last face direction and overhangs. Bow and stern lines to the edge.
- Designs come from the shared fleet kit (no dhow in the motor-yacht rows), scaled 0.88–1.08 to the measured length, avoiding the last two designs in the row.
- When a berth does not fit (hull, deck, land, another hull or a fairway box), it tries shifts of up to 3 m along the face, then up to 6° towards the perpendicular, then 93 % and 86 % of the length. The observed gaps win over an exact count.
- The middle of Pier B's cross arm stays clear on the basin side, as in the aerial.

## Kept unchanged

- Every other berth, design, scale and paint. On these two piers the generic rows still run unseen, then are removed with their fairway boxes, so all later berths draw the same numbers. Paint is chosen by a stable id per boat (`World::tintId`).
- The two cruising launches. On Piers A and B their lanes now start from the 56 m offsets only. Without that the Pier B launch moved to the 18 m lane north of the cross arm, among the top craft and the footbridge. With it both routes are identical to before (same samples at t = 0, 50, 100, 200 s). They stay pure functions of time.

## Remeasured (real map)

- 37/37 yachts within 4.5 m and 10° of the surveyed centre and heading: mean centre error 1.85 m (max 4.08 m), mean heading error 1.1° (max 3.9°), mean length error 0.21 m.
- 11/12 outer launches within 4 m. The southernmost survey point (−828.7, 218.6) lies over the deck tip, so that launch sits 4.8 m away, alongside the tip.
- 55 boats on Piers A and B (was 115 generic, many broadside or on the cross arm), 778 boats in all (was 838). No hull pairs closer than 0.3 m, none over the deck or land, none crosswise. The basin fairway is at least 96 m wide, and the launches stay at least 12 m from a measured hull end.

## Caveats

- The georeferenced aerial is a few metres off in places. Stern-to transoms are normalised to the face, so centres move by up to 4 m where the survey put a transom 3–4 m off.
- Heights, types and crews are art choices from the fleet kit, not survey data.
