# Giardino pair, Pearl Boulevard

Two seven-storey residential blocks stand opposite the outdoor pool, east of the [Giardino row](GiardinoRow.md). The 11 December extract tags both as `building=residential`, `building:levels=7`, `height=35`, with four points each. The generic Districts path drew them as 35 m office glass. Each is replaced, roof included, by a dedicated build in `src/GiardinoPair.hpp`. The six Giardino row houses are unchanged.

## Heights and registration

The sources are the perspective-corrected elevations `face311035280664-{0,3}.jpg` and `face311430847218-{0,3}.jpg` (15 px per metre, 0 to 34 m, 2 m red ticks, a median and a 71st-percentile image of the same plane side by side), the contact sheet `frontMar31.jpg`, `EastFaces26/side.csv` with its B1035280664 and B1430847218 frames at 19 px per metre, and the Drive 23 eastCircle26 frames Q_9102 to Q_9142. `fenceDepth31/Q_9108.png` shows the generic blue glazing being replaced. Wall 0 runs from point 0 to point 1 along the boulevard. Wall 3 runs from point 3 to point 0 and is the west return. Points and tags stay as mapped.

| Way | Wall 0 / 3 (m) | Crown | Lower roof | First floor + pitch |
|---|---|---|---|---|
| 1035280664 | 27.23 / 26.75 | 30.7 top lip of the four corner wings | 29.1 central cornice | 5.90 + 3.55 |
| 1430847218 | 27.24 / 26.75 | 30.5 high centre block | 29.3 wings | 5.40 + 3.62 |

`tools/survey.py` sets only `pearl:height`, and only when id, four points, `building=residential`, `height=35`, `building:levels=7`, `pearl:height=35.0` and `pearl:min_height=0.0` all still match and there is no `building:height`. The raw `height=35` stays. The shipped map differs from the previous one by those two lines only.

## Elevations

* **1035280664**, walls 0 and 3 share one design. Warm ivory wings frame a recessed 7.3 m central band. In that band, 2 m of fine blue curtain glazing with floor bars, transoms and mullions sits between pierced warm-bronze jambs (one storey tile each side per floor), with pierced lintels below and above. A single recessed black accent runs beside each side of the screen. In each wing a raised frame encloses two tall recessed grooves and an outer stack of six windows. Each window has a narrow mullion and transom, a deep projecting stone sill and a perforated bronze spandrel. The ground storey has two dark service grilles under pierced friezes and a deep central entrance under a canopy. There is no shopfront. A mitred stone course caps the ground storey. The wings rise as four corner blocks to a projecting lip at 30.7 m. The cross-shaped roof between them finishes at the 29.1 m cornice. Walls 1 and 2 repeat the deep-sill windows on six axes.
* **1430847218** is cream with a pale pink cast. Wall 0 has three punched axes in the left wing and a slim blue stair strip from the ground to 28.8 m between two shallow piers in the high centre block. Two further punched axes follow, then a raised white frame with a punched axis, a stack of small balconies (projecting slab, glass guard, rail, door pair) and a final punched axis. The centre block rises to 30.5 m and the wings to 29.3 m, each under a coping ledge. Wall 3, the less certain return, alternates punched lights with two balcony stacks. Walls 1 and 2 have six punched axes.

The backs, hidden parts of the returns, recess depths and roof plant are inferred. No photographs or textures are used.

## Integration and checks

One `giardinopair::Kit` per Districts build. It is constructed beside the row kit and tried right after `giardinoRow.build`. Both need a single matching ring with any starting corner and exactly the seven source tags. Otherwise the generic path stays. Openings are shared two-band templates keyed by part, row count and wall tone. Each fills its whole cut, so there is no plane behind the glass and no overlay. At 185 m the pierced bronze, reveals, mullions, transoms, rails and spandrel diamonds switch to flat panes and panels with the same bounds. The shell (walls, ledges, frames, roofs, risers) is shared by both bands. Collisions follow the unchanged footprints.

On the baseline of 109,700,220 bytes and 137,296 instances, Districts is 109,949,148 bytes and 137,382 instances: +248,928 bytes and +86 objects.

Run `bash tests/check-giardinopair.sh` on Linux. It checks the trigger and the split-site fallback, footprint corners, plinth and crown, full roof coverage, projection, glazing on all four walls, seven storeys, bronze screen detail near and none far, LOD seams, holes and covered panes in square views of all eight walls in both bands, and the Districts budget against the generic pair. `--views` writes the eight elevations as PPMs. `--map-guard previous.map` confirms that only the two derived heights changed. On the survey host, `SURVEY_PYTHON=... bash tests/check-giardinopair.sh --survey pearl-wide.osm.pbf previous.map` rebuilds the map and compares it byte for byte. Regenerate the map-dependent horizon and lighting bakes with the integrated change.
