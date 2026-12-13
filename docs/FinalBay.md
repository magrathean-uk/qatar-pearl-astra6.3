# A full cul-de-sac beyond a short link

On the Mac G drive at density 1 and seed 3201, car 1152 turned off the main road via 7522.
It reached lane 2933 with just one choice left, connector 11652 to lane 2931. Car 1163 had
already taken the space there. The terminal has 12.89 m beyond the trim, less than the
combined standing room of those two vehicles. The existing full-lane hold correctly stopped
1152, but its tail obstructed the junction. Car 1160 waited on 855, 1183 on 2935 and the
Cruiser on 857. The opposing car 1168 could not leave either.

## Decision

Include `FinalBay.inl` inside `Motion::Impl` beside `LaneSupply.inl`. Call
`avoidFinalBay(c)` at the start of `avoidFullSpur`, both when a driver reaches a new lane
and on approach. Like the existing check it takes a reference to a car in `cars`.

* Look ahead one forced link from a through-road fork. The link must have less than
  one car's standing room before its stop line, even before deducting the entry trim.
  The destination must have no exit and be long enough to take the arriving car when empty.
* Use the existing length allowance per car. Count the terminal, its incoming turns, the
  forced feeder and turns already entering that feeder. A direct turn from a second road
  (here 3484) also accounts for cars committed to a short feeder into the same terminal.
  The connector conflict list already identifies the other entrances. Tentative route
  choices reserve nothing.
* Within normal braking distance plus one standing space of the line, if the total would
  exceed capacity, choose the straightest gentle through turn still ahead by at least
  0.25 m. Clear any permission to follow the previous turn. The ordinary room, conflict,
  braking and swept-body checks still decide whether the driver can move.

This adds no network traversal, persistent reservation, random draw or pilot input.
Only nearby decisions for eligible exits use the existing bounded fleet scans. A longer
queueing link, a fork on the link itself or a driver already committed to the spur falls
outside this rule. With no suitable alternative the usual holds remain in force.

## Reproduction

Run `bash tests/check-finalbay.sh` on Linux after applying the Motion hook. The probe
uses the shipped map, checks all three upstream approaches and the competing direct
entrance, then steps the normal controllers at 120 Hz. It measures body gaps at ticks
and midpoints. On the original code the lead car enters the full spur after 1.75 s.
With the change the Cruiser reaches the through lane in 5.32 s. With a stationary car
in that lane the lead driver gives way and stays on the approach for the eight-second control.

In the 1,860 s Mac replay the Cruiser passed the old queue and travelled 15,225.8 m
with an 8.5 s longest stop, up from 7,495.1 m with a 929.2 s stop. Both runs recorded
zero hits, fixture contacts and time off road. The first differing track sample was at
754 s, so the local replay isolates the decision independently of the later traffic mix.
