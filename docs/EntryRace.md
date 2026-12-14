# Roundabout entry race at Viva Bahriya (spawn into a committed merge)

## The hold

Mac arm64 -O2, `PEARL_WORLD_MEASURE`, key 2, seed 3201, build 4412489 with the CircleEntry hook active. From t=536.3 s car 873 stood 2.23 m into entry turn 6448 (lane 380 to ring lane 422) and car 885 stood on circulating lane 419 at 23.85 m of 30.4, bound for 6446 into the same ring lane. Each waited on the other until the end of the drive.

The 40 Hz Apple dump of every car in the pocket (`builds/rc23mac/moreTrace28/motion-arm/2-3201.log`) shows how it formed:

- 873 approached on 380 at 17 m/s, slowed behind 855 and was at 6.9 m/s, 2.9 m from the end of its lane and past its stop line, at t=534.50 s. From there it cannot stop before the turn, so it is committed.
- At t=534.517 s the spawner placed 885 on 419 at s=9.09 m, 18 m short of its line, at lane speed x vScale x 0.8 = 16.82 m/s (the dump's first state, one step later, is 16.74 m/s at -9.5 m/s²). 885 is absent from every earlier sample; ids 884 and 886 appeared as spawns in the same second.
- 885 braked at the 9.5 m/s² limit from its first step, waiting for 873. Stopping from 16.8 m/s takes 14.9 m, so it could only stop at 23.85 m, 2.6 m past its normal stand at 21.3 m and inside 873's sweep. 873 entered 6448 at 534.95 s, found 885 in its corridor and stopped at 2.23 m. From there neither can move without contact (docs/CircleEntry.md, frozen hold).

So this pair was never a give-way decision between two drivers. The spawner created a ring car that could not give way. No driving rule can recover it: 873 was past its line and 885 was beyond any stop at its stand from its first step. The CircleEntry rules cannot see this. Rule 1 only considers standing cars, and rule 2 needs the ring car able to stop at its line.

## Rule (src/CircleEntry.inl, `circleEntrySpawn`)

Called at the end of `fitSpawnSpeed`. Spawn speed is never raised.

When a new car's next turn joins a ring lane, the rule checks for a moving car on the same deck that is already in a conflicting turn into the same ring lane, or committed to one. Committed means past its stop line or, as `evalDrv` counts it, inside comfortable braking distance of the line (5.5 m/s², above 2 m/s). If there is one, the new car's speed is capped so it can stop at its give-way stand (stop - hl - 0.8 m, less 0.5 m) at the comfortable 3 m/s². At this site 885 spawns at 8.35 m/s instead of 16.82 m/s.

Everything else is unchanged: driving cars, other spawns, the Cruiser, density, despawning and contacts. The rule costs two lane walks per spawn at a ring merge and runs only at spawn (at most every 0.4 s).

## Hook (lead integrates; Motion.cpp is not committed here)

```
fitSpawnSpeed:  after the loop over cars
    circleEntrySpawn(c);
```

## Regression

`bash tests/check-entryrace.sh` on Linux (needs `src/` with the hook, `assets/pearl.map`). With a pristine Motion.cpp in `srcbase/`, it also builds the baseline and requires that the baseline reproduces the hold.

- **Replay of the Apple dump.** It starts from the states of all five cars in the pocket at t=534.5 s. The three spawns join at their own times through the trySpawn speed formula and the dump's vScale, T and footprint, and 889 enters at t=536.15 s. 120 Hz, 50 s, no other spawning. The Cruiser stands braked on the central island (24.8 m from any lane, within the 40 m that keeps the idle 873 from despawning, as on the Mac where it queued on 381).
  - Baseline: 885 spawns at 16.82 m/s, 873 stands at 2.23 m in 6448 and 885 at 23.99 m on 419. They hold each other for 48.2 s (Mac: 2.23 m and 23.85 m, held to the end).
  - Fixed: 885 spawns at 8.35 m/s and gives way short of its stand. 873 goes through 6448 onto 422 and 885 follows. Neither stands still.
- **Pair grid.** 24 runs with only the two drivers: 885 spawned at s=3..12 m on 419 (the full range the spawner allows) at the Mac speed, and 873 committed 2.9..6 m before its turn or just in it. Baseline: 7 holds. Fixed: 0.
- **Every run, both builds:** no body overlap (above 0.02 m), no car gaining speed faster than the model's 2.2 m/s², and no step longer than its speed allows.
- **Unit controls on the dumped site.** The cap applies with 873 committed and with 873 in the turn. It does not apply with an empty junction, with 873 40 m back, or with 873 standing at its line.

## Limitations

- On Linux, `fitSpawnSpeed`'s braking forecast already caps 885 at 14.03 m/s against 873, but Apple did not. That is a cross-platform difference in an unrelated rule, so the replay seeds each spawn with the Mac speed and then applies only the new rule. The hook placement itself is checked by `grep` in the script.
- The dump only covers cars inside the pocket box. Cars outside it (the Cruiser's own drive) are not replayed.
- No full drive was run here. The lead validates large traffic runs.
