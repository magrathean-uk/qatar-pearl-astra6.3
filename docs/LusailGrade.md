# Lusail interchanges

The map clips a flyover in mid-air and splits several continuous ramps at lane changes. The generic per-way rise and fall put the northern deck through live traffic and the mouth of the eastern tunnel under Al Safliya Street. The canal bridge also had parapets across lanes where two arms still shared the same slab.

## Evidence and fit

I checked the mapped lane widths, shared nodes and crossings against the three supplied Qatar GIS aerials, `lusailnorth.jpg`, `lusailmiddle.jpg` and `lusailmouth.jpg`, and their source bounds. They establish the order of the crossings and the shape of the splits. The heights below are engineering estimates in the simulator's street datum. The imagery supplies no measured elevations.

* **Northern flyover.** The last 130 m of 321137033 and the first 60 m of 479805773 lift the road onto the 9.50 m deck. Way 321101060 stays at that height up to the map boundary. No terminal descent is visible in the mapped area. Piers avoid both the raised carriageway and the First Street box.
* **First Street.** The westbound fork through 321115330, 321115333 and 321130354 sits at −6 m. The box widens by 0.90 m on each side of the first bend to clear the Cruiser's front corner. The loop and the west exit rise separately after the walls clear one another. The loop reaches the 2.90 m level of 1029847476 before their shoulders overlap. The first 54 m of 321130348 span the eastbound cut on 321115328. This shorter cut preserves the planting on the long approach, reaches −4.90 m and comes back to grade on 321115329.
* **Canal.** The two directions reach 2.10 m independently. The southbound split on 26137569 carries 618291785 and 26137567. In the other direction 618291775 and 944199539 join 618291772 alongside the separate through road 26137568. Moving the wall ends out to the first clear cross-sections leaves the two forks open, with continuous asphalt and a soffit 0.95 m below.
* **Tunnel mouth.** The third lane has its full width when 1030203800 begins. The cut starts on that approach to get underneath 228146431. Way 563391869 rises in two stages, with a −4.55 m landing under the skew crossing. The side walls and roof use the same last covered row. The open climb continues onto 563391868 and levels out before the existing Pearl gantry. The Abraj start retains its plan position and heading and now sits on the climb.

`src/LusailGrade.hpp` supplies the way profiles and fork stations. Each constant gradient has a parabolic transition at either end. Motion, Roads and Terrain use the same `wayHeight` and `isTunnel` queries. A negative approach continues the terrain cut until the road comes out of it. At-grade merges beyond the cut keep their asphalt separators. The source map, lane counts, routing and scene interfaces are unchanged.

## Linux regression

Run `bash tests/check-lusailgrade.sh` and `bash tests/check-roads.sh` against the shipped map. The first check casts rays at lane centres and both tyre tracks every 0.25 m or less, tests 26 pairs of connecting ways for steps and changes of gradient, and drives the Cruiser at 120 Hz with exported walls and no other traffic. The eight crossing checks require two distinct asphalt surfaces and a concrete underside between them.

| Lower road and crossing | Original clearance (m) | Fitted clearance (m) |
| --- | ---: | ---: |
| 1029847476 below the clipped flyover | 0.80 | 5.65 |
| 321137034 below the flyover at the loop exit | 1.28 | 5.65 |
| 321108240 below the western ramp | Intersecting decks | 8.55 |
| 321115330 below the northern merge | 0.15 | 5.50 |
| 321115328 below the main carriageway | 2.67 | 4.69 |
| 321115328 below the local road | 0.86 | 4.40 |
| 563391869 below Al Safliya | 0.89 | 4.10 |
| 563391869 below 228146431 | 4.22 | 5.48 |

Clearance is the first road triangle more than 7 cm above the lower Motion sample. On the original build some first hits were the upper asphalt itself, with the soffit already below the lower road. At the western ramp the two asphalt surfaces were only 7 cm apart.

On the fitted map 149,700 samples found no gaps or eye hits. Maximum deviation from the profile was 41 mm for asphalt and 48 mm for Motion. Peak gradient was 7.13%. The minimum measured overhead clearance was 4.007 m at the eastern tunnel mouth. Twenty-one drives covered 8.33 km with no hits or off-road ticks. The largest vertical step was 19 mm and peak car-to-asphalt separation was 55.7 mm.

In a separate 37-way crop of the driving survey, the 37,270 lane centres and 74,540 tyre positions went from 69 gaps, 1,709 height offsets and 52 raised surfaces to zero of each. The 11,307 eye rays went from 51 road hits to zero. The same 13,780 paths kept their lane indices and connections.

The road buffers use 101,893,548 bytes, leaving 866,900 bytes below 98 MiB. Within each chunk the first bit-identical copy of a complete 48-byte vertex is kept. A Linux comparison against the same geometry without compaction saved 28,028 vertices and produced identical expanded triangle streams, chunk translations, distance bands and wall contacts.
