# Parallel lanes through a short bend

On the Gateway drive with seed 7, two neighbouring lanes each shift sideways
through a connector about 2.5 m long. Entry and exit headings differ by only
0.3°, yet the tangent swings by about 68° between them. Both connectors are
tight. Their centrelines stay apart and they lead to distinct lanes.

The leading car braked for the other lane as it turned. Its rear corner
swung towards the following car as the body caught up with the tangent.
The following car still saw a 3 m gap in the corridor sampled every 2 m.
It rolled forward until the pair stopped 0.253 m apart. Neither driver
could complete an ordinary pass or plan a withdrawal. The player stopped
behind them at 61.5 s and stayed there for the rest of the 1,860 s drive.

## Intervention

Include `LanePinch.inl` inside `Motion::Impl`. Call `lanePinch(c, q)` in
the parallel branch of `brakeForPair` only for the current traffic leader.
The caller checks that the pilot is active, both movements start on
different lanes of the same edge at the same node and neither car is
reversing. The helper requires two tight, non-ring connectors each no
longer than its car, ending on separate lanes of the same outgoing edge.

The leading car must already be on its connector, braking at the pair
limit for this follower. Project its stopping position along that connector
using speed squared divided by twice the braking limit. If it can stop
before the exit, sample the tangent there and compare its settled footprint
with the follower's present body on the same deck. A separating gap under
0.30 m calls the existing pair brake. This threshold comes from withdrawal
planning. The actual moving gap can briefly be smaller.

In the measured interaction the predicted gap was 0.228 m. The follower
braked before closing the space and both cars reached their original exit
lanes. This costs one additional path sample and box comparison for a
qualifying pair. The helper allocates nothing and changes no route,
priority, pass, collision check or random draw.

## Reproduction

Run `bash tests/check-lanepinch.sh` after applying the Motion hook. The test
replays the two measured approaches from 58.5 s on the real map at 120 Hz
with different vehicle IDs. It also probes the first braking decision and
near misses, including extra space, a stop beyond the bend, separate decks
and an ordinary merge. The stock replay still had both cars trapped at
12 s. With the hook both exited in 4.700 s without a pass or withdrawal.
Independent rectangle checks at steps and midpoints measured a minimum
gap of 0.296 m. The largest step was 0.064 m and peak braking was 9.5 m/s².

Full Linux fixture drives use `-O3`, 120 Hz, density 1, 11,312 wall faces
and 17,483 fixtures. At 250 s G 7 improved from 528.3 m to 2,558.9 m.
Its longest stop fell from 188.5 s to 6.7 s.

| Gateway seed | Stock distance (m) | With hook (m) | Stock longest stop (s) | With hook (s) |
| ---: | ---: | ---: | ---: | ---: |
| 7 | 528.3 | 15,136.3 | 1,798.5 | 15.6 |
| 6 | 14,609.6 | 14,609.6 | 15.2 | 15.2 |
| 8 | 15,017.3 | 15,017.3 | 6.9 | 6.9 |
| 3201 | 15,573.1 | 15,573.1 | 5.6 | 5.6 |
| 12345 | 15,138.5 | 15,138.5 | 28.0 | 28.0 |

All five 1,860 s drives recorded zero hits, fixture contacts and time
off road. The four control logs matched stock byte for byte. These are
Linux measurements on 8772e8f with the isolated hook.

```sh
bash tools/measure/endurance.sh 250 "7" 1 2 "G"
bash tools/measure/endurance.sh 1860 "7 3201 12345 6 8" 1 3 "G"
```

An independent replay checked nearby vehicle rectangles at each step
and midpoint. Across the five drives it found no overlaps or non-finite
traffic poses. On G 7 the minimum sampled traffic gap was 0.063 m and the
minimum player gap was 0.256 m. Peak traffic braking was 9.50 m/s².

A separate issue remains on G 3201. At 145.267 s car 329 on lane 395
dropped from 2.141 m/s to rest in one step behind car 323. This happened
in the same frame on stock and with the hook. The full instrumented logs
matched. This change leaves that incident alone.

## Diverge look-ahead (key 6, seed 3201)

On release candidate 023728e (Linux `-O3`, 120 Hz, density 1) two cars
froze at the gateway diverge near -1265,-175 at 1,250.35 s and held the
Cruiser from 1,256.3 s to the end of the drive. Car 1390 left lane 4557
over connector 8259, bearing right across lane 4558 onto the single exit
lane 1179. Car 1257 ran 3 m behind it on 4558 towards 8263 at 8.6 m/s.
Neither connector is tight or on a ring.

Every moving car above 2 m/s also publishes a look-ahead ghost body 0.6 s
ahead. That ghost was projected straight along the present heading. On a
bend it pointed past the lane being crossed, so 1257 saw nothing of 1390
until 1,249.45 s, when 1390's real body was already in its corridor.
Meanwhile 1390 found 1257's ghost (straight lane, projected correctly) in
its own corridor at 1,249.325 s and braked at 9.5 m/s² on the bend. Both
stopped across each other, 1390 at s 4.38 on 8259 and 1257 at s 2.6 on
8263, each waiting for the other.

The earliest wrong decision is 1257 not yielding at 1,249.1 s. The fix
places the ghost of a car on a non-ring, non-tight connector 0.6 s ahead
along that connector and its exit lane, at the car's lateral offset and
the path tangent. The straight projection stays for lanes, roundabout
connectors and tight doglegs, so the G 7 case above is unchanged by
construction. It changes no route, priority, pass, clearance, collision
check or random draw, and the real bodies stay leaders as before.

### Hook

One line in `buildBodies`, replacing the inline straight ghost:

```cpp
for (size_t i = 0; i < nc; i++) { const Car& c = cars[i]; if (c.speed > 2.0f) B.push_back(pinchGhostBody(c, int(i))); }
```

### Replay

`bash tests/check-pinchbend.sh` builds `LanePinchTest.cpp` twice: against
`src/Motion.cpp` with the straight ghost (`-DLP_BASELINE`) and with the hook
(added to a temporary copy if the tree lacks it). The diverge replay
starts the seven recorded cars at 1,248 s on the real map with the
Cruiser on autopilot from its recorded pose.

| Build | Mutual hold (s) | 1390 exit (s) | 1257 exit (s) | Pass or withdrawal | Overlap (m) |
| --- | ---: | ---: | ---: | --- | ---: |
| Straight ghost | 7.35 | 16.57 | 11.49 | yes | 0 |
| Path ghost | 0 | 2.24 | 5.04 | no | 0 |

With the hook 1257 brakes from 1,249.1 s, stops at s 5.6 on 4558 and
resumes at 1,250.35 s once 1390 has turned. Peak braking stays at the
9.5 m/s² pair limit, peak gain 2.2 m/s² and no step exceeds its speed.
Nine variations shift 1257 by -1.5, -0.75 and +0.75 m along its lane at
-1, 0 and +1 m/s: none hold, overlap or need a pass. In the sandbox the
baseline hold ends by withdrawal after 7.35 s because the Cruiser takes
another line; in the recorded drive it stood behind the pair and the hold
lasted until 1,860 s. The G 7 dogleg replay is identical in both builds
(4.700 s, 0.2959 m gap).

With the hook the TurnFork, EntryRace, InsideTurn, TurnClash, ForkHold,
ForkReserve, OpposingTurns, TurnStand and LanePinch checks all pass on
Linux.
