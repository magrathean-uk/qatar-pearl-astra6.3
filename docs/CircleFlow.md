# Clearing a congested roundabout

An isolated inside lane can have no exit of its own. The pilot already looks for a long enough parallel section with a gentle public exit on the next arc. It rejects that transfer if traffic is on the section or could reach it in two seconds.

At Al Safliya, the outside queue stretched beyond the 25 m used to count local capacity. An entry across the queue to the separate inside lane used a different capacity count. Even cars waiting at the ordinary give-way line could prevent a safe transfer. The pilot kept moving round the inside lane, so a stopped-pair recovery could not solve this.

## Entry control

The first time traffic prevents an otherwise valid transfer, remember that outside section. Only another refusal at the same section triggers a hold. This gives ordinary traffic a lap to open a gap.

For up to 25 simulation seconds, meter new arrivals within two ring radii whose destination road carries that outside lane component. This includes drivers heading across it to the inside lane. Move their give-way point back by the Cruiser's half-length plus the standstill gap. The extra space keeps waiting noses away from the transfer. Use the ordinary driver braking model and keep the usual give-way checks. Cars too close to stop at the earlier line keep their normal rules.

Circulating and departing drivers can still move. The existing queue logic can choose a free exit for a slow circulating car. Once a hold expires, another hold requires at least five seconds of normal entry and another refusal. Leaving the roundabout clears the request. Manual driving has no pilot sweep and applies no hold.

A hold never authorises a lane change. The pilot checks the full traffic gap again on arrival and keeps circling if necessary.

## Regression

Run `bash tests/check-circleflow.sh` on Linux with the Motion and PilotTravel hooks in place. The test drives the normal Metro start at full density, waits for a transfer and a public exit, then requires the driver to travel beyond 80 m from the circle. It checks body separation across the fleet, movement continuity, road coverage and hits at 120 Hz. It also replays the actual decision with a stationary car in the lane, then with moving approach traffic inside the two-second margin. Both must keep the pilot on the inside lane.

Seed 451 reproduces the blocked exit on Linux. Seed 3201 exercises the same junction but needs the Mac release build and world geometry to reproduce the reported long recurrence.
