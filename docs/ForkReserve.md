# Fork reserve between staggered Ts

Two Ts 3.9 m apart on the V drive (seed 12345, 120 Hz, density 1) left
two traffic drivers nose to nose from 1,004 s to the end of the run. The
Cruiser queued behind one of them and never moved again.

## What the Mac replay showed

The link between the two Ts is shorter than a car. Car 1135 came from
the west arm and turned left into it, planning to turn right onto the
east arm at the next T. Car 1260 came from the east arm and turned left
into the opposite lane of the link. They met inside the jog.

At 992.6 s the queue withdrawal (`easeBack`) backed 1260 7.75 m onto
its approach. The withdrawal was checked against 1135's swept path, but
1135 was still on its first connector. Its next exit is only chosen when
it reaches the link, so the sweep followed the default exit (straight
on). 1135 then took the right turn, which passes the end of 1260's
approach, and stopped with 0.045 m between the two front corners. From
there neither could move:

* 1260 could not reverse even 0.25 m inside the 0.30 m reverse margin.
* 1135 could back only 1.25 m before the stopped Cruiser.
* Neither forward sweep cleared the other body.

## Decision

`ForkReserve.inl` is private to `Motion::Impl`. `forkClear` applies only
when the driver to be cleared is on a turning connector (|turn| of at
least 0.5 rad) into a lane that is not a roundabout, has at least two
exits and cannot hold that car plus the 2 m standstill gap. In that case
a planned withdrawal must also clear the car's sweep from the start of
the link through every exit, using the same margin and sample step as
the existing check. Otherwise it returns true and nothing changes.

The hook adds `forkClear` next to the existing `sweepClear` in the two
withdrawal planners: `backRoom` with a traffic partner and `easeBack`
with a partner. It can only make a withdrawal longer or cancel it. It
never shortens one, loosens a margin, or changes braking, turn
forecasts, route choice, passes, handovers or `ShortCrossing`. The
reverse steps and per-step collision checks are unchanged.

On the shipped graph 153 turning connectors lead into such a link (39
of them shorter than 4 m).

## Verification

Mac ARM64 release settings, the e65962d world objects plus the exitR24
pickNext patch, `drive V 1510 1 12345`:

| Build | Travel (m) | Longest stop (s) | Hits | Off road |
| --- | ---: | ---: | ---: | ---: |
| Before | 6,561.7 | 505.6 (ending 1,510) | 0 | 0 |
| After | 9,856.6 | 28.2 (ending 999.9) | 0 | 0 |

The 28.2 s stop is the earlier wait, which is identical in both traces.
The two traces match line for line until 1,001 s. With the change 1260
withdrew 8.24 m, 1135 completed its turn by 1,007.7 s and 1260 followed.
An observer comparing every pair of cars near the jog measured at least
0.103 m between 1135 and 1260 (0.045 m in the original lock). The
1,860 s V run reached 12,116.9 m. G, 2 and 3 at 1,860 s match the
pre-change results exactly.

Run `bash tests/check-forkreserve.sh` for the isolated replay on the
real graph. For three pairs of car sizes it finds where the old rule and
the reserve first accept a withdrawal. It checks that the reserve needs
at least as much room and never accepts a pose blocked by the turn
taken, and that the old pose blocks that turn for the default cars.
It checks that a lane position, the straight connector and a turn into
a long lane are unaffected. It then drives both cars through the 120 Hz
controller from the planned stop, measuring full-size rectangles at
ticks and midpoints. The OpposingTurns, ShortCrossing, queue recovery,
pair clearance and route queue checks give the same results on Linux
with and without the change.
