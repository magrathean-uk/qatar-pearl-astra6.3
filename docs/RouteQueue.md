# Releasing two-party holds with the Cruiser

After the Gewan exit realignment two hands-free drives stood still with the Cruiser and one traffic car each waiting on the other. Both now drive on. On seed 12345 key 2 covers 7,071.8 m in 1,200 s instead of 2,710.1 m, with a longest stop of 5.19 s instead of 972.31 s. Key 7 covers 6,773.0 m instead of 6,159.6 m, with a longest stop of 9.77 s instead of 223.94 s. The other 28 drives of the matrix are unchanged to the decimetre.

## The two holds

Both were reproduced on Linux Hostman at `12176c8` (wait-cycle logic as at `2d35140`), normal density, 120 Hz steps.

* **Key 2, 229.7 s, (151, -181).** The Cruiser on 2599 approached its merge through 15475. Car 417 on 4110, bound for 15476, had the priority by `mustYield`, so the Cruiser gave way (why 300053). Car 417 stood about 2 m behind the Cruiser's body, which lay in its lane corridor, and waited on it. The gap rule already skips a car whose standing leader chain comes back to the deciding driver (`waitsOn`), but `waitsOn` returned false for the Cruiser, which traffic records as leader -1.
* **Key 7, 978 s, (-2020, 447).** On the turning bend of 4699 car 1077 stood level with the Cruiser on 4698, the two heading in opposite directions with 0.8 m between their sides. The Cruiser's predicted sweep met car 1077 2.5 m ahead even without margin, and car 1077 saw the Cruiser in its lane corridor. Car 1077 could not back off: the reverse poses on the bend either touched the Cruiser's cushion or stayed in its sweep. Its own swept path cleared the Cruiser by 0.303 m, but the pass past the standing Cruiser required 0.35 m. When granted with less, the pass lapsed as soon as the Cruiser rolled into the space the car had just left, and the car braked alongside again.

## Decisions in Motion.cpp

* `waitsOn` accepts -1 as the Cruiser. In `mustYield`'s gap loop the Cruiser skips a car that has stood at least 2 s in a leader chain that ends at the Cruiser. Other callers are unchanged.
* In `sideLockCheck` a car may take the pass past the standing Cruiser with a 0.30 m swept margin, just over the 0.25 m contact cushion that stuns a car in `collide`, only in a confirmed two-party lock. Both have stood more than 4 s, each records the other as its wait, and the Cruiser's own sweep meets the car's body with zero margin. Every other pass still needs 0.35 m.
* While a car holds such a pass and is moving or accelerating, still alongside or head-on, and not stunned, the standing Cruiser stays stopped (gentle -1 m/s² hold, why 6). A car with the pass that has no positive acceleration releases the hold, so a blocked passer cannot create a new lock.

No stop limit, density, seed, start, spawn, route choice, map or geometry changed. The Cruiser is never ghosted and no car is removed or moved other than by its normal driving model and step checks.

## Results

Seed 12345, 1,200 s, Linux Hostman, `tests/check-pairclear.sh --matrix` with world fixtures (17,403), `HOSTMAN_JOBS=20`:

| Drive | Metres | Longest stop (s) | Player gap (m) | Fleet gap (m) | Overlaps | Hits |
|:---|---:|---:|---:|---:|---:|---:|
| Key 2 | 2,710.1 → 7,071.8 | 972.31 → 5.19 | 0.499 | 0.231 | 0 | 0 |
| Key 7 | 6,159.6 → 6,773.0 | 223.94 → 9.77 | 0.363 | 0.115 | 0 | 0 |

All 30 drives passed: zero hits, zero fixture contacts, zero overlapping pair samples, positive fleet gaps (smallest 0.002 m on key 6 seed 12345, as in stock) and a longest stop of 14.30 s (key 4 seed 12345, as in stock). Seed 12345 rose from 53,658.7 to 58,633.8 m; seeds 451 and 3201 are identical at 36,672.2 and 35,749.4 m.

In `--routequeue` the moving-car, step and braking limits also hold: key 2 300 s, 3,285.1 m, 48.9 mean moving cars, largest step 0.196 m; key 7, 39.1 cars, 0.230 m. Peak traffic deceleration is 9.50 m/s², the same as the other pair checks. The key 0 90 s encounter extension from `14b9075` is kept and passes (952.8 m, 1.995 m closest vehicle), as do the default queue recovery drives and the three meeting drives.

## Reproduction

```sh
bash tests/check-routequeue.sh
bash tests/check-queue-recovery.sh --fleet 7 12345 1200
HOSTMAN_JOBS=20 bash tests/check-pairclear.sh --matrix
```

Results depend on the platform's floating point. The stock holds reproduce on Linux; a macOS build of the same stock source drove key 2 without the hold.
