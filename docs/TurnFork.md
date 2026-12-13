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
It acts only on one shape, checked from the road graph (`turnForkPair`):

- C and the other car's turn T both enter a ring from outside it
  (`turnForkEntry`).
- The first entry joins a ring lane with less free centreline than the car
  (`turnForkRoom` under 2 hl), so starting it commits the driver to the next
  ring node.
- A ring turn N from that lane merges onto the ring lane that the second entry
  joins, and N gives way to the second entry.
- The swept bodies of the two entries themselves meet: ours along C plus
  0.15 m, the other car's remaining sweep along T.

Then the two entries count as a conflicting pair at one node, in both arrival
orders: we enter first (our N gives way to T) or the other car entered first
(its N gives way to C). We give way at C's line.

Committed means the evalDrv test: over 2 m/s and inside 5.5 m/s² braking of
its line. A car that waits on us directly or through its leader chain
(`waitsOn`) is ignored. Other decks and cars over 60 m away are ignored too.
A driver waiting at its own line never blocks another waiting driver, so this
rule cannot form a wait cycle by itself. The wait is recorded as
`why=100000+turn` with `roomDbg` set, like an occupied conflicting turn.
Build with `-DPEARL_TURNFORK_TRACE` to print every hold to stderr (time, car,
turn, the other car and its turn, place on it, arrival order).

Traffic only. The Cruiser keeps its own rules. Moving traffic, priorities, pair
forecasts, corridors, passes, withdrawals and contact checks are unchanged.
Nothing despawns, teleports or reverses, and no contact is suppressed. The
rule has no ids, coordinates, path numbers, time, seed or platform in it.

Where it can act: 31 ring entry pairs sit a short ring lane apart; the swept
bodies meet at 5 of them (4.95 x 1.98 m car): Abraj 12135/12139 and four
consecutive entry pairs of the small ring at entries 10223 to 10235. Ordinary
junctions, ring turns, ring exits and entries against circulating traffic keep
the usual right of way.

### Why it was narrowed (wave 29)

The first version took any turn pair behind a link too short to stand on
(2,540 pairs, 475 whose bodies meet, 483 of 13,780 paths), and any next turn
the driver might take after the link. Key 2 seed 12345 over 300 s
(`check-routequeue`) then held traffic 344 times at seven pairs, none of them a
ring entry pair:

| Turn held | For | Shape | Holds | Span |
| --- | --- | --- | --- | --- |
| 12043 | 12016 | ordinary node | 137 | 197.7 to 238.3 s |
| 13300 | 13295 | ring turn for a turn off the ring | 112 | 4.8 to 8.2 s |
| 11359 | 11346 | ordinary node | 31 | 206.2 to 208.2 s |
| 12043 | 12006 | ordinary node | 23 | 268.7 to 269.4 s |
| 6187 | 6836 | entry for a circulating ring turn | 18 | 72.9 to 78.5 s |
| 8833 | 8831 | ordinary node | 17 | 281.5 to 283.0 s |
| 12419 | 12415 | ordinary node | 6 | 225.3 to 226.0 s |

The Cruiser drove 2,994.3 m with a 27.62 s longest stop (the check needs
3,000 m). With the narrowed rule the same drive holds nowhere and gives
3,455.5 m and 21.55 s, identical to the build without the rule.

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

Linux results on 2b865e3 (unchanged with the narrowed rule; the scope run adds the
seven key 2 controls, a circulating-car control and the census of ring entry pairs):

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
- Full drives (Linux, 960 s, density 1, keys 4 and 8, seeds 12345 and 3201,
  fixtures on): the narrowed rule never held anyone. 4/12345 drove 6,794.0 m
  (the wider rule's build, 1bbc20d, stood for good from 271.7 s in a six-car
  wait); 8/3201 drove 7,344.2 m (stood from 843.2 s in a three-car wait).
  4/12345 still has one 55.2 s player stop, a `noRoom` wait (why 2) on lane
  3478 that clears at 211.6 s; this rule plays no part in it.
