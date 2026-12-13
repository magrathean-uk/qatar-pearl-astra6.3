# Turn across the oncoming Cruiser on a short link

G-3201 (Linux, -O3, start G, seed 3201, minute 21, 1384.5,379.2 near the eastern islands): three hits and a 566.5 s standstill.

## What happened

Two junction nodes stand 10.4 m apart. Car 1720 came south on lane 780 at 11.6 m/s, went straight over the first node onto the short link 782 and only then chose its turn at the second node: left over connector 7312 (priority 6.5) across the Cruiser's straight 7313 (priority 6.0) coming north at 11.4 m/s.

At that instant the turn was already inside stopping distance, which is the case `chooseClearTurn` exists for. It asked `turnClipsPlayer` whether the braking car would meet the Cruiser, and the answer was no, because that forecast moves the Cruiser on at its current speed: at held speed it would have been through the crossing about a metre ahead of the car's nose. The Cruiser did not hold speed. `brakeForTraffic` saw the car closing on its corridor 0.1 s later and braked at about 9.5 m/s2, stopping exactly where the car's turn swept. The car, committed and braking at its limit, struck it three times and both stood locked.

First wrong decision: accepting the turn at lane entry (t 1292.35) on a forecast that ignored the Cruiser's own braking.

## Rule

`src/TurnClash.hpp` (portable) and `src/TurnClash.inl` (inside `Motion::Impl`). For an oncoming Cruiser, the turning car's braked motion is tested against every planned Cruiser footprint the Cruiser could occupy at each instant, from braking at once at `kPairBrake` to holding speed. If any overlaps, the turn counts as blocked and `chooseClearTurn` keeps its existing remedy: the least-turning clear exit into the main network, here straight on. When no clear exit exists the choice is unchanged, so no new stops or holds are introduced.

It runs only where `chooseClearTurn` already runs (turn chosen inside stopping distance on a short link, car moving) and only for an oncoming Cruiser, the same gate as `turnClipsPlayer`. No ids, positions, seeds or timings. Collision, braking and yield logic are unchanged.

## Hook

`$BOLYKI_JOB_OUTDIR/hook.patch` against Motion.cpp: include the header, include the .inl beside `turnClipsPlayer`, and `blocked()` in `chooseClearTurn` asks `turnClipsPlayer(test) || turnClashPlayer(test)`.

## Checks

`bash tests/check-turnclash.sh` (Linux): reach bounds, the incident shape (held-speed forecast clear, braking Cruiser met, turn refused) and three safe controls (car can still stop short, Cruiser already past, slow car). Measured runs are in the job result.
