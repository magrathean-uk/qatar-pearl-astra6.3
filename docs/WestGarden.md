# Street 201 west garden

The ivory and navy saloons, shuttle, empty bay and flower van belong to Motion. The cone and bin belong to StreetLife. This change leaves them in place. Landscape supplies the missing raised ground, low planting, tree and two lanterns.

## Survey and fit

In video 01, Q_0866 and Q_0869 show the short clipped return under the flowering tree and a curved lip passing the cone. Q_0873 shows open turf in front of the shuttle and flower van, with a small clipped end by the rising walk. W_2037 shows the tall lantern profile. In the seven westBlue17 views, particularly the parallel and low views, grey paving continued through this space and the hedge bases were about 153 mm above it.

The local origin is the south-east corner of lot 1034551142 at X −393.42, Z −770.30. Station s runs north along its long side and u runs towards Street 201. The numbered sections in WestGarden.hpp use the raised Pavers back edges from the actual Roads mesh. The road diverges from the parking outline. A constant-width verge would spill onto the brick walk at the north end. The site is enabled only for the matching lot, Street 201, service street and parking aisle.

The exposed bay edge has a 138 mm cream stone coping with two bevels. The turf rolls down to the brick edge at Y 0.154 m and the side-street walk at 0.1465 m. A short flat shoulder supports the existing bin. The two existing skew joints in the road panels have closed lawn edges. The service-street cut drops to a flat landing under the cone, then meets both the parking slab at −0.035 m and the lower paving at −0.105 m. A clear strip at least 1.2 m wide passes the cone. The small opposite bed stops short of the crossing.

## Surveyed fixtures

| Fixture | World X, Z in metres | Height above soil | Horizontal shift |
| --- | --- | --- | --- |
| Flowering shade tree | −396.080, −770.110 | 5.97 m, fork at 2.12 m | None |
| Fluted lantern | −394.844, −768.322 | 4.80 m | 0.94 m along the row |
| Tall lantern | −391.790, −770.190 | 8.30 m | None |

The surveyed short lamp at −395.14, −767.43 fell 0.70 m inside the modelled walk. Moving it 0.94 m towards the bays leaves about 60 mm between the plinth and the brick edge. The tree turns a gap in its crown towards this lamp. The three collision discs use the normal landscapeSolids and fixtureOf route. No new interfaces or runtime assets are required.

Both lanterns use non-emissive glass. Each placed optic lights the new static ground, kerb and path through a cosine and inverse-square contribution to vertex colours at scene build. Removing either lamp removes its contribution. Scene and Frame have no point-light list. Dynamic illumination of vehicles and surfaces owned by other layers would require renderer work.

## Verification

Run `bash tests/check-westgarden.sh` on Linux from a stage containing the sources named in the script, their headers and assets/pearl.map. The optional `--landscape` also runs LandscapeTest.cpp. The test builds the real map and compares every new ground triangle against local road, paint and walk triangles and oriented Motion car rectangles. It probes both sides of the paved seams and the clipped bodies, checks the cone, bin, signs and fixtures, and suppresses each lamp separately. A control build with the lot ID changed verifies that shared meshes, all earlier solids and every instance outside the seven old hedge seats are unchanged.

### Hostman measurements

| Measure | Result |
| --- | --- |
| New grass, projected horizontal area | 88.49 m² across three beds |
| Main, opposite and side walk samples | 579, 123 and 173, maximum height difference 0.128 mm measured 1 mm either side |
| Horizontal overlap with Roads, including 65 paint faces | 0.000 mm at reported precision |
| Minimum separating-axis clearance to 11 local parked cars | 219.6 mm for lawn and stone, 184.2 mm including the path |
| Lowest clearance from planting vertices below Y 2.05 m to car footprints | 521.1 mm |
| Clipped bodies | 12, with all 6,336 sampled feet below turf by at least 26.64 mm |
| Cone and bin | Both seated, cone on its original footprint with 5 mm inset |
| Short lantern to nearest sampled crown point | 260.4 mm from the lamp axis up to the finial |
| Motion | All three new fixtures retained, including when built with real parked-car centres |
| Preserved outside the replacement | 63,840 instances, 545 shared meshes and 17,263 solids |
| Full landscape | 63,893 instances, 36,636,444 mesh bytes, 63,716 bytes below 35 MiB |

The 201 opening and lamp positions were checked in the generated CPU meshes. A native render and the full integration gates remain with the lead.
