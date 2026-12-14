# Roundabout entry across a circulating lane end

## The hold

Mac arm64 -O2, endurance key 2, seed 3201, density 1. From about t=550 s car 873 stood 2.2 m into entry turn 6448 (lane 380 to ring lane 422) and car 885 stood on circulating lane 419 at 23.9 m of 30.4, bound for 6446, which joins the same ring lane. Each held the other at gap 0 until the end of the drive. 891, 890, 884, the Cruiser on 381 and the queues behind them stopped as well.

The entry turn starts on top of the last metres of the circulating lanes. Its sweep crosses 419 near its end. The geometry checks in `tests/CircleEntryTest.cpp` show:

- the normal give-way stand of 419 for this merge is at 21.3 m. There the entrant's remaining sweep clears the ring car by 0.95 m, and neither lane corridor sees the other car;
- the hold formed 2.6 m beyond that stand. At 23 m the clearance is 0.5 m. At 24 m both swept bodies meet the other car, and each corridor holds the other at gap 0. Neither car can move forward without contact, so no pass rule can release them.

A car gets into that position in one of two ways. Either the entrant starts its turn while the ring car stands deep in the mouth, or the ring car runs past its line while the turn is occupied. It can run past because it counts as committed when it is inside comfortable braking distance of its line. The Mac log has only the t=570.8 s and t=607.8 s snapshots, so it cannot show which way it happened. Two-car Linux replays of both orders, 159 runs plus a 144-run grid of committed arrivals, never form the hold on the baseline. The other drivers in the Mac run set the timing. The fix therefore closes both ways in.

Correction (13 Dec 2026, docs/EntryRace.md): a 40 Hz Apple dump of the same key and seed showed a third way in. The ring car can be spawned 18 m short of its line at lane speed while the entrant is already committed. It cannot stop before 23.9 m, and none of the rules below can act on it. `circleEntrySpawn` caps such a spawn.

## Rules (src/CircleEntry.inl)

All three apply to traffic only, at turns that join a ring lane. The Cruiser keeps its own rules.

1. **Entry sweep** (`circleEntryBlocked`, called by `mustYield`). A driver about to start a ring entry gives way at its line while any standing car (below 0.3 m/s, within 25 m, on the same deck) lies in its own swept body plus 0.15 m along its turn. Cars on its own lane, its turn and the receiving ring lane are left to ordinary car-following. A car that waits on this driver, directly or through a chain of waits, or passes it, is ignored. Waiting for such a car would close a cycle. The wait is recorded as `why=100000+path` with `roomDbg` set, so the existing cycle tools see it.
2. **Committed arrival** (`circleEntryMustStop`, in `evalDrv`). A driver that counts as committed still gives way at its line when a driver on a conflicting turn into the same ring lane will sweep across the part of its path beyond the line, provided it can stop there at 8 m/s² or less. Otherwise the existing rules stand. Without this, the corridor stops it anyway, deep in the mouth and in the other car's way.
3. **Waiting stand** (`circleEntryHold`, in `evalDrv` when yielding). The give-way stand moves back until the waiting body clears the remaining sweep of every car on a conflicting turn into the same ring by 0.3 m. The move is at most 6 m and only happens where the driver can still stop. At this site the normal stand already clears by 0.95 m, so it is unchanged.

The 0.15 m entry margin is below the 0.3 m stand margin. A car standing back under rule 3 can never block an entrant under rule 1.

Nothing despawns, teleports, reverses or suppresses contacts. No rule depends on coordinates, time, ids, path numbers, platform, the player or map tags. Moving traffic stays with the existing gap rules.

## Hook (lead integrates, Motion.cpp not committed here)

```
mustYield:  after the occupiedConn loop
    if (circleEntryBlocked(d, conn)) return true;
evalDrv:    after "bool committed = ..."
    if (committed && circleEntryMustStop(d, stopConn, dStop)) committed = false;
            after "bool yield = ..."
    if (yield) circleEntryHold(d, stopConn, brake, dStop);
Impl body:  after #include "TurnClash.inl"
    #include "CircleEntry.inl"
```

## Regression

Run `bash tests/check-circleentry.sh` on Linux with the hook in place. It needs `src/` and `assets/pearl.map`.

- Replays of the site with both arrival orders, including committed arrivals at 6 to 8 m/s. Each runs 60 s at 120 Hz with no spawning. A standstill over 30 s or any body overlap fails.
- The frozen hold. The test checks the mutual gap-0 corridor hold and both blocked sweeps at 23.9 m, and that the 21.3 m stand is clear. It checks rule 1 at the site, with controls: a ring car further back, moving traffic, a car waiting on the entrant, and the player. It checks rule 2, including the "no occupant", "occupant waits on us" and "too late to stop" controls, and rule 3 at the normal line and at a deep stand.
- A survey of the map's 231 ring merges, with crossing angles from 2 to 139 degrees. At 54 of them, a car standing at the circulating give-way is in the entry sweep. Rule 1 matches an independent sweep test at every one.

Building with `-DCE_BASELINE -Isrcbase` and a pristine Motion.cpp in `srcbase/` runs only the replays, so the result can be compared with the baseline.
