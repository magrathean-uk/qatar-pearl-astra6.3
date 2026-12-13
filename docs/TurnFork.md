# Turn fork: two ring entries a link apart

## The hold

Mac arm64 -O2, endurance key 6, seed 12345, density 1. At the small Abraj ring
near -2360,188 two entry turns meet. Entry 12135 (lane 3285 to ring lane 3286)
and entry 12139 (lane 4916 to ring lane 3287, a 122 degree hairpin) sit at
nodes 1783 and 1784. Ring lane 3286 joins them and has 0.30 m of free
centreline between the end of 12135 and the start of ring turn 12137. Ring turn 12137 gives way to
12139.

Car 1110 waited on 12139 behind ring car 1101. At 1001.55 s it moved off. At
1001.9 s car 1133 started 12135 at 3.5 m/s. Its only give-way check covers
12136. The 12137 check runs only on lane 3286, which has no room to stand on.
The hairpin sweeps across the end of 12135. At 1002.45 s both drivers braked
for each other. 1133 stopped at s=4.0. The lane corridor of 1110 lost 1133 between
its 2 m samples, so 1110 rolled on to s=6.8 and the step check froze it there.
Each held the other at gap 0 from 1005 s to the end. The Cruiser queued
behind them at 1016.2 s.

## Rule (src/TurnFork.inl)

`turnForkBlocked` is called by `mustYield` before a traffic driver starts turn C.
Sometimes the link after a turn is shorter than the car (free centreline
`turnForkRoom` under 2 hl). Then starting the turn commits the driver to the
next turn as well. That pair of turns then counts as a conflicting pair at one node. The
rule works in both arrival orders:

1. Some next turn N after C's link gives way to turn T. Another car is on T or
   committed to it. Its remaining sweep along T meets our body swept along C,
   plus 0.15 m. We give way at C's line.
2. Another car is on turn T, or committed to it. Some next turn after T's
   short link conflicts with C. Our swept body along C meets its remaining
   sweep along T. We give way at C's line.

Committed means the evalDrv test: over 2 m/s and inside 5.5 m/s² braking of
its line. A car that waits on us directly or through its leader chain
(`waitsOn`) is ignored. Other decks and cars over 60 m away are ignored too.
A driver waiting at its own line never blocks another waiting driver, so this
rule cannot form a wait cycle by itself. The wait is recorded as
`why=100000+turn` with `roomDbg` set, like an occupied conflicting turn.

Traffic only. The Cruiser keeps its own rules. Moving traffic, priorities, pair
forecasts, corridors, passes, withdrawals and contact checks are unchanged.
Nothing despawns, teleports or reverses, and no contact is suppressed. The
rule has no ids, coordinates, path numbers, time, seed or platform in it.

Cost: one loop over the fleet with integer path tests. The sweep pair test
runs only when another car is on, or committed to, a qualifying turn. It
uses 0.25 m steps over two connectors, about 900 box tests at worst, with a
distance reject first.

Where it can act: of 2,540 turn pairs behind links too short to stand on,
475 have swept bodies that meet (4.95 x 1.98 m car). Those 475 involve 483 of
13,780 paths. Other junctions are never affected.

## Hook (lead integrates, Motion.cpp not committed here)

```
mustYield:  after the C.conflicts / occupiedConn loop
    if (turnForkBlocked(d, conn, B)) return true;
Impl body:  after #include "LanePinch.inl"
    #include "TurnFork.inl"
```

## Regression

Run `BASE=<dir with pristine Motion.cpp> bash tests/check-turnfork.sh` on
Linux with the hook in `src/Motion.cpp`. It needs `src/` and
`assets/pearl.map`. Leave BASE unset to run only the hooked build.

- Decisions on the frozen site. The entrant gives way while the hairpin is in
  use or committed. The controls are: the hairpin car still far back, already
  merged, waiting on us, or on another deck; and the Cruiser. Order 2 is
  covered both ways. The check also proves that `mustYield` reaches the hook.
- Recorded replay. Every car in the pocket at 999.000 s comes from the 40 Hz
  Mac dump: path, s, speed, acc, yaw, lateral offset, size, vScale, T, decT
  phase, waits and idle. The player starts at its logged pose and speed and
  follows the same route at 120 Hz for 40 s.
- Grid. A reduced reconstruction (1110, 1101, 1133, 1141) runs 7 x 7 body
  styles x 5 arrival offsets of 1133, from -2 to +2 m.

Linux results on 2b865e3:

| Case | Baseline | With hook |
| --- | --- | --- |
| Recorded, both turns clear | 16.25 s, after a withdrawal | 10.07 s, none |
| Recorded, 1110/1133 standoff at gap 0 | 5.52 s | 0 s |
| Recorded, min gap / max step / max braking | 0.274 m / 0.077 m / 9.50 | 0.817 m / 0.065 m / 9.50 |
| Grid held at 40 s | 43 of 245 | 0 of 245 |
| Grid needing pass or withdrawal | 135 | 0 |
| Grid unsafe (gap < 0.25 m, step > 0.3 m, braking > 9.5) | 102 | 0 |
| Grid longest standoff / slowest clear | 34.30 s / 22.96 s | 0 s / 9.76 s |
| Grid min gap | 0.001 m | 0.922 m |

The baseline braking peak of 140 m/s² is the step check zeroing a moving car.
The hooked build never triggers it.

## Limitations

- On Linux the recorded replay forms the same mutual hold (1133 at s=4.0,
  1110 at s=6.3, both at gap 0), but a withdrawal frees it after 5.5 s. On the
  Mac 1110 rolled on to 6.8 and the hold stayed. The cars in the Mac dump are
  only those inside the pocket, and the player's control history is not
  replayed. The permanent hold is reproduced in 43 grid cases.
- A driver already committed when the other car arrives still relies on the
  existing pair rules. The rule acts only before a turn starts.
- Not yet measured on full endurance drives; journeys through the 483 turns
  above can change.
