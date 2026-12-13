# Keeping the Street 181 box clear

The eastern end of the eastbound left bay has an unusual return path. A vehicle can enter on one green, turn back through two short links and have to give way to the next car coming from its own bay. The junction checks at each node are too late to prevent that queue. The yellow box spans several nodes.

## Entry trace

In the original Linux key 9 drive, the two eastbound queues started moving on green at 50 seconds. The bay leader took connector 12043, then 12010 and 12012. By 57 seconds it was waiting on lane 3224 to cross its own entrance via 12039. The next few drivers had already passed their signal or were following on green. A through driver turned from lane 5136 via 11997 and stopped on 3203 by 61 seconds.

With the approach full, the first follower crept onto 12043 at about 87 seconds. The through driver then reached 12012 across its nose. At 108 and 145 seconds each was waiting for the other. The Cruiser was behind a third car. Releasing a vehicle at that point would leave no safe space for its turn.

## Decision

Motion builds the decision once from the fitted graph at the [seven registered signals](MedinaCycle.md). From each entrance it follows possible continuations until there is a standing space between the end of the entry connector and a downstream give-way line. This includes the intervening connector lengths and excludes the trimmed portions of the lanes. It keeps only entrances where a reachable movement conflicts with the entrance itself. On this map only the inner bay's 12043 qualifies. No graph index is used for selection.

On green, a driver who can still stop waits at the existing bar for a vehicle already past the line in the bay, a committed crossing, or a queue on the intervening links. A car entering a short feeder with a single conflicting continuation counts before it changes paths. A car behind its own signal has no such claim. The rear of a departing car must clear the receiving connector. A slow exit queue must leave a whole standing space for the arriving car.

The check uses the existing braking curve and the same commitment limit as amber for a newly occupied box. The red stop, signal clock, driver controls, junction priorities and collision checks are unchanged. The check never grants a turn. It can only reduce acceleration before the line. It chooses no routes and draws no random numbers. Different arrival order can change subsequent traffic choices because the fleet shares a random stream.

## Linux reproduction

Run `bash tests/check-medinarelease.sh` and `bash tests/check-medinacycle.sh` from the project root. The first test finds the return and the competing approach by connectivity, places cars before and after the line and on the intervening links, and exercises the actual braking decision. On the original code the first follower was free to enter while the preceding car was still between the bar and its connector.

The test also drives key 9 at 120 Hz for 160 seconds at normal density. It checks leading corners against the signal planes, tests full vehicle rectangles for overlap in the junction and requires the Cruiser to progress beyond the box. The existing cycle check covers all seven bars, the four slip roads, manual controls, amber and the gateway start.

The full comparison uses `bash tools/measure/endurance.sh 1860 "3201" 1 4 "9 G"` with C++20 at `-O3`, 11,312 wall faces and 17,490 fixtures.

| Key 9 | Distance | Longest stop | Impacts | Off road | Fixture contacts |
| --- | ---: | ---: | ---: | ---: | ---: |
| Original | 750.5 m | 1,759.9 s | 0 | 0 s | 0 |
| With entry check | 14,621.0 m | 25.8 s | 0 | 0 s | 0 |
