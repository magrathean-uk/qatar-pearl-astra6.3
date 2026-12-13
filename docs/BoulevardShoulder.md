# Gateway G to the canal

The eastbound slip on way `162348033` now has 5.00 m of asphalt between kerb faces and two continuous white stripes 4.50 m apart. The driving line stays at the centre of the mapped 3.40 m lane. The previous generic treatment placed a solid line 1.25 m to the left and short marks 1.30 m to the right.

## Reading drive 23

I compared the calibrated stills with the iron23 views at Q_7944, 7980, 8004, 8022, 8040, 8064, 8088, 8100 and 8130. Both stripes are solid past the lamps, flowers and speed disc. Past the warning signs the left stripe becomes the near boundary of the diagonal hatching. The deck has a close pair on that side.

The 55 paired observations in `BoulevardWidths23.csv` and `slipAudit23.txt` cover stations 40 to 444 m. At an assumed 1.62 m camera height the median spacing is 4.62 m, with the middle 80% spanning 4.54 to 4.74 m. Ground points suggest an eye height near 1.56 m. Scaling the median by 1.56 / 1.62 gives 4.45 m. I used 4.50 m, centred on the existing path. The separate left and right offsets drift with registration and the car's position. The footage gives less certainty about the exact kerb and drainage widths.

## Built section

Stations follow the slip from its first node. Positive offsets run towards the lawn.

| Station | Geometry |
| --- | --- |
| 0 to 26.50 m | Keep the gateway junction, which ends at 23.21 m, and the ordinary entry width. |
| 26.50 to 51.28 m | Widen on the existing section rows with a smooth taper. Move the two edge lines out with the kerbs. |
| 51.28 to about 425 m | Place the kerbs at ±2.50 m and the 15 cm white stripes at ±2.25 m. The left kerb ends at the divider nose at 317.07 m. |
| Nose to canal | Join the asphalt sheet to the widened left edge. The slip stripe shares its last two vertices with the first hatch section. Fit the 40 cm bars at 6 m intervals, cutting both ends to the actual stripe edges. |
| About 425 to 470.97 m | Return the right kerb to its original deck width. Blend the left stripe into the existing merge pair. Meet the first bridge walk section without moving its parapet. |
| 477.35 m | The continuous right stripe ends at the mapped deck node. The original deck and landing markings continue. |

The nominal 3.30 m verge limit in the garden notes corresponds to an actual paved back edge 3.44 m from the axis in Roads. The old half width, 24 cm kerb and 1.50 m of paving add up to 3.44 m. The new full section keeps this position and height with a 9 cm coping and 85 cm of pavers. This leaves the 30 cm radius around each paved lamp foot on the sloping pavers. A standard 42 cm grate cannot fit in the strip between paint and kerb. It now sits on the asphalt with its outer edge 16 cm inside the stripe centre, retaining its dimensions and RoadIron tags.

`BoulevardShoulder.hpp` uses the two recorded approach traces from `BoulevardGarden.hpp`. The profile requires the seven-way [merge](BoulevardMerge.md), unique ways, matching tags, heights and joins, and an intact forward slip chain. If only the extra checks fail, the existing merge keeps its original shape. If the merge fails, the shoulder also stays off. Both road detail levels, the joined sheet, the carriageway mask and paint use the same widened sections. The general `onPaved` clearance allowance is unchanged. There is no new public API, map edit, collision change or scenery placement.

## Linux measurements

Run `bash tests/check-boulevardshoulder.sh` from the project root. The check cuts through the emitted triangles every 20 cm and compares two controls. Writing the slip width as `3.40` keeps the existing merge but disables the measured profile. Removing the deck ID reproduces the original merge test's generic control.

| Check on the supplied map | Result |
| --- | --- |
| 2,254 cuts including both tapers | 4.4903 to 4.5021 m between stripe centres at full width, 4.9977 to 5.0006 m between the two kerbs before the nose |
| 150 probes around six lamp feet | Pavers at 0.1339 to 0.1437 m, clear ground at the three bed lamps |
| Drain and paint contacts | 24 grates clear of paint, 19 diagonal bars meeting both stripes |
| Merge-only control | Matching exterior hash across 1,573,655 triangles, all 10,593 barrier faces identical |
| Generic control | Matching hash across 1,556,227 triangles outside the slip corridor and original merge box |
| Road mesh size with the merge | 102,003,756 to 101,938,860 bytes, a saving of 64,896 bytes |

The original `check-boulevardmerge.sh` treats the slip west of its merge box as exterior. Its generic control also disables this profile, so its exterior hash now differs there. The physical checks still find both deck lines in 52 of 52 cuts, no broken approach sections and no gaps, steps, duplicate surfaces or raised obstructions in 78,638 samples. The new comparison covers the combined area separately and also checks the deck against the merge-only control.

The native view still needs comparison under the same cameras. These measurements check geometry and vertex tints. They do not establish the final apparent brightness in sunlight or the exact position of individual drains in the film.
