# Via Marsa Arabia Way

The crossing from Porto Arabia to the St Regis has a single slab and two independent one-way routes. The lamp line, kiosk centres and fence stay at **±6.00, ±7.92 and ±9.70 m** respectively. All three stand on the walk, 0.14 m above the local road. The keep-right sign stands on the divider at the same lift. Furniture belongs to Landmarks.

## Survey frame

World coordinates below are (x, z) in metres. Station zero is (−929.09, −29.49). The unit axis follows (0.9491, 0.3150) towards the hotel, with (−0.3150, 0.9491) to the driver's right. The nominal bridge length is 188.6 m. Source line ends differ slightly from those stations.

| OSM way | Travel | Start | End |
| --- | --- | --- | --- |
| 618658227 | East towards the hotel | (−930.32, −26.33) | (−751.32, 32.69) |
| 135192368 | West towards Porto Arabia | (−748.88, 27.13) | (−927.86, −32.65) |

The supplied 183-frame solve reports 0.446 px mean reprojection error. The estimate uses a 1.23 m driver eye with level landings, excluding Q_5104. The marker pairs in the footage locate the first three supports. The later positions follow the [Qatar GIS orthophoto](https://services.gisqatar.org.qa/server/rest/services/Imagery/QatarSatelitte_WGS84/MapServer) in the supplied viaMarsa survey. The road finish and transitions follow the Q_5079 to Q_5190 stills, the St Regis approach and the reverse view v01-1812.

The table gives station and road elevation in metres. Piecewise cubic Hermite interpolation shares each tangent between the two adjoining intervals. The end flats and crest have zero slope.

| Station | Height | Station | Height | Station | Height |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 0 | 73.96 | 2.004 | 116.44 | 1.237 |
| 39 | 0 | 79.685 | 2.434 | 124.07 | 0.627 |
| 42 | 0.041 | 85.31 | 2.663 | 131.81 | 0.126 |
| 48.58 | 0.231 | 91.05 | 2.730 | 139.45 | 0 |
| 54.87 | 0.558 | 96.89 | 2.597 | 188.7 | 0 |
| 61.29 | 1.029 | 102.97 | 2.294 | | |
| 67.77 | 1.526 | 109.60 | 1.777 | | |

## Building and driving

`MarsaGrade.hpp` exposes `pearl::marsa_span::point(station, offset, lift)`, `height(station)`, `station(worldPoint)` and `lateral(worldPoint)`. The point function includes the grade. Use a 0.14 m lift for furniture. Both ways use `wayHeight` in the direction of travel, starting at their own projected station. A single lane stays on each original OSM line. The 5.03 m width per direction includes the gutters. The motion graph samples elevated ways at intervals of up to 8 m and interpolates linearly between those positions.

The paired road chains keep their normal junctions. During `buildRoads` the bridge replaces the generic surfaces, paint, kerbs, parapets and supports between the last west street rows and the two hotel junction mouths. The return fillet stays clear of the last pier. Both mesh levels use the same landing sections. `RoadFootprint` includes the whole paved deck and excludes the raised centre and walks from the carriageway.

| Part | Position and finish |
| --- | --- |
| Running surface | Red clay pavers between offsets 0.72 and 4.53 m on each side. Dark transverse joints are flush with the running surface. A dark transverse drain crosses the clay at 186.16 m. The pale aggregate apron begins at 186.4 m. |
| Divider | Centred, 0.78 m across, from 9 to 185.9 m. Cream top, stone bevels and inset drain covers. |
| Outer edges | Stone drainage to ±5.42 m, then a 0.24 m kerb and pale brick walk. The low coping and fascia behind the fence carry the contact faces. |
| Structure | The soffit follows the grade 0.94 m below the road. Paired piers at 17.8, 47.8, 77.8, 101.7, 132, 162.1 and 184.1 m extend below water level. |

Run `bash tests/check-marsaspan.sh` in the integrated Linux stage. It loads the actual map, builds roads, probes both indexed meshes, drives both directions with and without autopilot, tests outer-edge contact and checks filmed eye clearance and renderer visibility. Native lighting, texture filtering and the final furniture pass are separate app checks.
