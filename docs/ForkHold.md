# Fork hold

Linux full-geometry stress drive, key 4, seed 2026, density 1, 120 Hz, at
98577ff (`tests/check-noseclear.sh`). From 537.41 s the hands-free Cruiser
stood on lane 1338 at 1210.95,467.41 (s 30.05 of 35.81), 5.8 m short of node
742, and car 681 stood facing it on lane 1341 at 1217.17,463.98 (s 50.29 of
51.30), until the 900 s end: 4,104.1 m, a 362.59 s stop, 0 contacts. Each held
the other (cycle 2); car 699 stood 0.16 m behind car 681, and two more cars
joined that queue later.

## What the replay showed

* Node 742 is a fork: the two-way road (way 1112, lanes 1340 east and 1341
  west, 1.55 m either side of the centreline) splits into two one-way
  carriageways (ways 1110 and 1111, lanes 1338 and 1339) whose centrelines
  start at the same point. In the first metres of the throat the two
  directions overlap.
* At 528 s car 681 had crossed the node onto lane 1339 facing the approaching
  Cruiser. At 531 s easeBack planned a 6.88 m withdrawal for it alone (its
  follower, car 699, was still rolling at 1.6 m/s, so not in the line) and
  gave the Cruiser the way.
* Car 699 stopped where the plan had assumed free space. The per-step reverse
  check (0.1 m box) ended car 681's withdrawal 1.44 m short, 0.16 m from car
  699. The Cruiser crept 4.6 m and stopped again: car 681's body was 0.149 m
  from its sweep, inside the 0.25 to 0.35 m pass margins.
* From then on easeBack found the stopped queue every decision (car 681 head,
  car 699 behind; a 3.5 m common withdrawal clears the sweep by 0.55 m) but
  refused at the first 0.25 m. It judges every backed pose, the line's own
  members included, with the 0.3 m planning box. Both members back by the
  same distance, so their 0.16 m spacing never grows and every distance is
  refused, for good. The executor itself (0.1 m box) would let that spacing
  move.

## Decision

`ForkHold.inl` (rule in `ForkHold.hpp`) adds `forkLineClear`, used in
easeBack only where reverseClear refused a line member's backed pose. A
withdrawal distance goes when all of these hold:

* the line has at least two members;
* every car outside the line and the Cruiser stay outside the backed body's
  0.3 m box, as in reverseClear;
* every line member already 0.3 m or more away stays outside the 0.3 m box;
* every line member standing closer than 0.3 m keeps its spacing after both
  back (no more than 0.02 m polyline sampling drift) and stays at least 0.1 m
  plus one 1 m/s step (0.108 m) apart, so the per-step check accepts the front
  car's step.

The withdrawal still needs the 0.5 m clearance from the Cruiser's sweep for
every member, the per-step reverse check (0.1 m box, reverseClear,
exitBackStep, shoulderBackStep) and the swept per-step check against every
car. Collision margins, passes, give-way timing, density, spawns and manual
driving (no sweep) are unchanged.

## Hooks (src/Motion.cpp)

* `#include "ForkHold.hpp"` after `ShoulderLock.hpp`.
* `#include "ForkHold.inl"` after `ShoulderLock.inl` inside Impl.
* In easeBack's withdrawal loop, `&& !forkLineClear(j, line, x)` joins the
  reverseClear refusal.

## Verification

Linux Hostman, `check-noseclear.sh` (world fixtures, density 1, 900 s, 120 Hz
rectangle, contact and 30 s stop checks):

* Key 4, seed 2026: 4,104.1 m and a 362.59 s stop before; 6,899.5 m, longest
  stop 3.89 s, 0 hits, 0 contacts, 0 overlapping pair samples, player gap
  0.599 m after. Cars 681 and 699 withdrew about 3 m together from about 540.7 s; the
  Cruiser moved off at 541.5 s and passed through the fork at 545 s.
* Key 4, seed 2011 and the other four drives (key 6 seeds 1993, 2022 and 64,
  key 8 seed 64) match the 98577ff baseline exactly in metres, stops and gaps.
* `bash tests/check-forkhold.sh`: the spacing rule, the witnessed queue and
  negative controls (a member at 0.3 m or more keeps the box, spacing under
  0.108 m, shrinking spacing, a member left standing, overlap).
* `bash tests/check-forkhold.sh --adjacent` (with the hook): the noseclear
  drives, wait recovery, queue recovery and the ShoulderLock, ExitOverlap,
  TurnStand, ShortCrossing, OpposingTurns, route queue and pair clearance
  checks.
