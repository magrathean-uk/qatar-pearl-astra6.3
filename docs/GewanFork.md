# Gewan fork on Al Safliya Street

Video 03 passes the blue post **before** the 3196 s view. The old centreline started at (−1981.90, −270.73), ahead of that view. In the new plan the optional turn shares Al Safliya's existing node (−2038.92, −287.77), swings out over the dark asphalt and runs parallel to the street through the guardrail ends. The through centreline, the white hatching on the other side and all nine [comparison poses](AbrajRoad.md) stay fixed.

## Plan and height

The local controls come from [RampSurvey.md](RampSurvey.md). I compared Q_12768 to Q_12794 with the CGIS plan, using the 1.10 vertical scale correction for the geographic export. The four measured landmarks fix the opening. The curve between them and the mapped road, the shoulder widths and the vertical profile are fits for driving.

* Only way 1034237764 changes. It is 173.58 m long. Its last six points, starting at (−1944.92, −249.50), are unchanged. The registration in `tools/survey.py` checks the original eleven points and the shared node on 615999327. A different source geometry needs remeasurement.
* The mesh follows the actual outer edge of the two through lanes. A single surface fills the flare out to the promenade. The new strip starts at the landward kerb of the slip once the island begins. At the rail ends it hands over to the normal ramp ribbon. Both levels of detail and the road footprint use these sections.
* The lane remains 3.30 m wide in Motion. At the rail section there is 1.00 m of hard shoulder on each side, making 5.30 m of asphalt. The shoulders narrow smoothly to zero from x = −1964 to −1904. The walks widen to meet the deck. The through kerb is 4.00 m from Al Safliya's centreline beside the island.
* The road follows the street bed to the nose. In Q_12784 the landward wall is already above the driver's eye. Keeping the old low toe exposed the high bend behind it. A cubic rise reaches y = 0.93 m at the reflectors with a 5.8% gradient. A second cubic rejoins the original grade and tangent 14 m before the abutment. The deck, pillars and far ramp use their original profile. Use `wayHeight(way,s,wayLength(way))` with the new map distance. The constant `kGewanEntryL` is a station in the old vertical profile.

## Fittings and lamps

In [GewanSplitter.hpp](../src/GewanSplitter.hpp), `pearl::splitter::at(s,d)` gives the horizontal position for the straight mouth of the ramp. Its origin is (−1980.965, −260.945). Positive s follows the road towards the deck along (0.965355, 0.260938). Positive d points towards the water along (−0.260938, 0.965355). The facing direction for an arriving driver is the negative tangent. The constants below have y = 0 in the header. Use the listed base levels for the fittings.

| Anchor | x | z | s | d | Base y |
| --- | ---: | ---: | ---: | ---: | ---: |
| `blue`, island paving | −1995.72 | −269.75 | −16.541 | −4.650 | 0.454 |
| `speed`, promenade paving | −1993.09 | −260.98 | −11.714 | +3.130 | 0.547 |
| `land`, landward wall axis | −1979.85 | −265.07 | 0 | −4.273 | 1.072 |
| `sea`, seaward wall axis | −1982.08 | −256.82 | 0 | +4.273 | 1.072 |

The two yellow controls are 8.546 m apart. Their transverse plane is 16.541 m ahead of the post when projected on the ramp tangent. To keep the measured points and the 15.80 m taper, the short nose carries the post. The nose starts at s = −17.30 and the straight taper starts at s = −15.80. From there to zero, `innerOffset(s)` gives the landward asphalt edge, from d = −3.85 to −2.65. The seaward edge is d = +2.65. The six yellow bars lie on this asphalt.

At s = 0 the wall faces are 0.16 m either side of each axis. The kerb is 0.24 m wide, the walk is 1.223 m and the coping is 0.92 m above the back of the walk, giving y = 1.992 m at the ends. The cream walls, kerbs, banked island, promenade and grass up to the retaining wall are already built. The small metal terminals, yellow panels, signs, top rails and lamps are separate work. Keep their feet clear of the travel lanes.

Beyond the straight, follow the actual entry polyline. Use the local right normal and `±wall(x)` for the wall axes. The height at the back of either walk is the road height plus `0.124 + 0.015 * walk(x)`. Station zero here is 64.34 m along the entry way. The signed s coordinate from the straight is a projection and stops tracking arc length in the bend.

## Verification

Run `bash tests/check-splitter.sh` on the Linux test lane. It checks the post seats, taper, asphalt and paint triangles, physical sight lines, terrain, wheel paths and vehicle envelopes. It drives over both abutments to the far landing. `check-abraj.sh` steers into the exit from the right lane before the new node. `check-roads.sh` checks the grade, deck clearance and all nine fixed comparisons. Set `ABRAJ_PPM` and `ROADS_PPM` to an existing output directory for portable road projections and plans.

The road footprint includes the shoulders. Motion still uses the nominal running lane for grip plus its usual tolerance. Its collision system takes mapped solids and registered fixtures. The cream meshes do not create collision segments by themselves. The tests check that vehicles following the routes clear them. A deliberately steered impact with the new walls would require collider integration in Motion.
