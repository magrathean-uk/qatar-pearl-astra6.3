# Street 201 after the bridge

The second marked crossing is node 7213686202 on way 256499042. Q_4108 to Q_4155 and Q_0900 to Q_0957 show two high fan palms either side of a chained driveway. A dark crown reaches out over the zebra, then there is daylight beside the temporary screen before the next spreading tree. Single black lanterns follow the west pavement. The old four tall hedge sections between the second palm and the zebra covered the open strip beside the walk.

## Survey and placement

I used the world coordinates on the TREE lines in `treePos20b.txt`, the drive stills and the surface samples in `gardenFloor20.log`. The high residual on the second palm's top makes the 11.55 m estimate preferable to the raw solve. The photo heights and the simulator's paving diverge on the descent. Both measured palm feet fall at the foot of the bank on grass at −0.055 m. I shifted them 0.72 m and 0.92 m onto the supported shoulder. The standard [Washingtonia](Washingtonia.md) stocks 2 and 6 provide the ringed shafts and split fans. The second stock has a whitewashed foot.

| Item | Model x, z (m) | Ground y (m) | Crown tip or lamp centre y (m) |
| --- | --- | ---: | ---: |
| First fan | −325.78, −894.17 | 1.329 | 12.38 |
| Second fan | −318.70, −905.81 | 0.698 | 11.55 |
| Crossing crown | −313.40, −912.40 | −0.055 | 12.88 |
| Behind the walk | −306.91, −905.94 | −0.055 | 11.75 |
| Park interior | −296.40, −918.30 | −0.055 | 11.15 |
| Fork between the drives | −291.66, −940.99 | −0.055 | 13.50 |
| West, first | −329.63, −908.76 | −0.105 | 9.028 |
| West, second | −315.92, −928.92 | 0.149 | 8.162 |
| West, third | −300.42, −950.37 | 0.146 | 7.891 |

The last three broadleaf heights and the crown widths are estimates. Two pairs of generic trees give way to the two trees behind the walk. The low limb turns through the measured elbow at (−293.45, 1.896, −939.645). The trunk stands 13 cm from the solved foot, clear of the end of the existing clipped bed. The marker at (−309.6, −919.12) and the flat screen between (−305.884, −925.579) and (−300.37, −933.126) remain separate from this planting.

The near west lamp solve falls 11 cm inside the mapped parking area. Moving 1.69 m towards the bridge seats the plinth on the lower paving between the parking and the parapet. The middle lamp uses the solve. The third moves 36 cm towards the road to keep its whole base on paving and clear the views to the lions. The measured single standards reuse the [causeway lantern](MalazLanterns.md) with the lamp material at the solved optical height. The ordinary single lantern remains available for extracts missing the causeway. The four misplaced east lamps, including the short one at the driveway, lose both their contacts and their night lights.

## Integration

The driveway here is 1301449674 and 772666892. The earlier crossing beside 1301449579 and 771916795 keeps its own [graded garden](ParkGrade.md). The replacement requires the second road, access arms, crossing, walk, parking and garden to match the map. It runs after placement and thinning so it cannot change random choices or spend the decoration allowance elsewhere. It uses the normal tree and palm detail levels, far crown chunks and collision rounds. A single bark mesh adds the low fork. The crest adjustment on the collision rounds is applied once.

Run `bash tests/check-garden201.sh` on Linux. Add `--related` to reuse the same objects for the gate planting, gatehouses, landscape, verge clearance, Washingtonia, opening fan row, first garden grade and causeway lantern checks. The gate planting check still measures both complete beds and both pier lanterns. It distinguishes the new fork from the hedge in that pocket and keeps the tree in the sign and pier sightline tests.

## Linux measurements

The test samples the highest near terrain and road triangles at each base, around each collision circle and under the flared feet. The largest height difference around a circle was 8.5 mm. Motion kept all nine contacts. The lowest 3.2 m of the new geometry cleared the edges of the mapped roads by at least 0.36 m across the three detail levels. Low vertices also cleared the mapped footpaths and the crossing by at least 0.38 m. The night collector returned a single emitter at each of the three west heads. No old lamp, contact or pool remained at the four east positions.

The upper bark collars reached 10.21 m and 9.47 m against the two node estimates of 10.09 m and 9.54 m. These are the caps of the stock trunks. The projected crown edges below are the leftmost leaf vertices within the frame height, at 1280 × 720 using the comparison cameras and a 1087 px focal length. They include the full branch cards before cutouts and ignore occlusion by other objects.

| Frame | Crown | Approximate film edge (px) | Model edge (px) |
| --- | --- | ---: | ---: |
| Q_4116 | First fan from the bridge | 700 | 701 |
| Q_4124 | First fan above the drive | 740 | 726 |
| Q_4132 | Second fan | 794 | 759 |
| Q_4139 | Dark crown at the zebra | 665 | 635 |
| Q_4148 | Fork beyond the screen | 465 | 464 |

With the comparison sun (0.807, 0.52, 0.281), the test casts rays every half metre along the driver's lane. The sample windows follow the street from the bridge towards the gate. The near mesh intercepted 1, 18, 14, 0 and 20 rays in the open approach, shade before the zebra, shade at the crossing, gap and last crown. The other two levels gave 1, 18, 15, 0 and 20. This tests geometric cover. Actual dapple, colour, breeze, material cutouts and lighting need the integrated Metal view.

A control with only the crossing path ID changed reverts to generic placement. It matched 64,221 unrelated instance transforms and 17,069 unrelated collision solids. Six later mesh references moved by one slot because of the added limb. The referenced geometry was byte-identical. The check compares unaffected vertices in shared horizon chunks as well. The landscape uses 64,246 instances and 36,694,800 mesh bytes, leaving 5,360 bytes under 35 MiB.
