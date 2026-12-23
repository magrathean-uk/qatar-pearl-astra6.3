# EarlySpace: why the through lane bunches before 25 s (start 7 / 3201, incident geometry)

Outcome: no production change. The early loss against d7e7a62 starts with a genuine detection of a crossing car and
continues as correct junction yields and a different route draw. Nothing in it is a physically wrong obstruction, and
every candidate fix would relax a forecast ghost or a junction yield, both out of bounds.

## Chain (f336caf against d7e7a62, Linux, 10 Hz traffic dumps and tests/EarlySpaceTest.cpp)

1. 8.575 s. Car 16 on lane 2779 (next connector 11067, 5.81 m/s, about 2 m before its stop line). Car 11 is on 2524
   heading into connector 11065, which conflicts with 11067. BrakeWatch's fine walk (added after d7e7a62) meets car
   11's 0.6 s forecast ghost between two coarse samples on the tight bend: gap 4.0 m. Real bodies alone: no hit.
   The coarse corridor first meets the same ghost at 8.700 s (gap 7.0 m, actually a wider envelope at the 8 m sample
   for a ghost that lies about 4.25 m along the corridor). Both builds then brake at -9.5 m/s2; the new one starts
   0.125 s earlier.
2. Old: car 16 rolled about 1.4 m past its stop line and stood 0.68 m inside connector 11067, 1 m from the ghost of
   the car crossing in front, then left on gap at 9.6 s. New: car 16 stands 0.17 m short of its stop line (lane 2779
   len 24.08, stop trim 7.36), so the junction yield applies: why 111065, connector 11065 occupied by car 11 until it
   clears, entry at 10.9 s instead of 9.0 s. Stopping at the line for a car crossing the box is the right behaviour;
   the old one entered the box.
3. 14.0 s. Car 16 is still on 11067 (about 1 m behind its old position). Car 55 on 2524 for 11065 holds for the
   occupied 11067 (why 111067, a real crossing car). Car 33 behind car 16 holds for car 31 (why 300031), then for 55
   on 11065 (why 111065). Car 23 on 3089 waits for room (why 2).
4. About 20 s. Car 23 enters 2524 0.8 s later than before and draws 11065 instead of 11066, then holds for 11067
   occupied by car 33 (why 111067). It goes on to stay ahead of the Cruiser along 2525, where before it turned out.
   The Cruiser follows it: 3.7 s lost before 180 m and 5.7 s by 500 m.

## What was ruled out

- Relaxing car 11's ghost in BrakeWatch: forbidden (forecast ghosts stay) and the ghost marks a real crossing car.
- Letting a car within 0.5 m of its stop line ignore an occupied conflicting connector: that is the junction yield,
  the kind of broad priority change that was unsound at crossings before.
- Steering car 23's draw: a route difference, not a physical obstruction; route and RNG are out of scope.

## Trace

`bash tests/run-earlyspace.sh` (Linux) builds tests/EarlySpaceTest.cpp against the sources and prints car 16 from 8.3
to 9.4 s, the first brake in step 1. With `<car-id> <t0> <t1>` it traces any one driver: the coarse corridor beside the
full evalDrv, and whether the fine walk meets a real body or only a ghost. It is a tool, not a check, and passes no
verdict: the chain above belongs to one build, and a sound traffic change may move this car. Car ids are test-only;
nothing in production names them.
