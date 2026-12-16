# Registration of the reference drives

All of the driving views are 3D. The nine reference films were used for measurement, local detail and comparison. No video runs inside the simulator. The estimates below are for visual alignment, with metre-scale uncertainty in occluded areas and a larger uncertainty on rooflines.

## Street 201

I extracted 162 frames at 3 Hz from video 01, starting 04:30. A single-camera incremental reconstruction in COLMAP registered all 162, with 29,568 sparse 3D points, 214,973 observations and a mean reprojection error of 0.468 pixels at 1280 × 720. The camera fit gives a focal length of 1560.5 pixels and radial distortion coefficient of −0.0045. This corresponds to 44.60° horizontally and 25.98° vertically. A low image error alone does not establish map accuracy.

The pairs of pedestrian warning posts on either side of the bridge constrain the scale and bearing. Their midpoints were fitted to mapped crossings 2621574361 and 7213686202, 142 m apart. A right-handed rotation uses their vertical posts to set up. The changing fitted camera height gives a relative crest of around 2.35 m at z = −858. That rise is already visible before the water and it continues across the short side streets. The direction of the pavement, post bases, kerbs and parked cars are independent checks on placement.

| Video time | East | South | Yaw | Pitch |
| --- | ---: | ---: | ---: | ---: |
| 04:50 | −389.34 | −743.64 | 10.49° | 4.48° |
| 04:54 | −382.41 | −773.86 | 13.91° | 4.89° |
| 05:00 | −366.90 | −819.42 | 21.77° | 8.00° |
| 05:10 | −329.11 | −896.71 | 29.52° | 2.68° |

Over 2,400 recovered features around Carnaval Palazzo 5 put most wall points 5.5 m behind the old east frontage. Their cornice clusters around 22 m. This also clears the local access aisle, formerly only 1.6 m from the façade centreline. Across the canal, the front of Gondola Palazzo 3 recedes by approximately 2.7 m from the mapped face with a similar eave height. These estimates informed four map adjustments. The two short blocks to the south have poorer coverage. Their heights and offsets are inferred from the visible wall line. Original OpenStreetMap tags are retained alongside the local derived heights. The first guarded hydrant triangulates near (−377.8, −810.7). Ground shadows, vegetation and the far gate provide visual checks.

## Abraj and Gewan

The entrance survey covers video 03 at 53:00–53:46, 4 Hz. It registered 184 out of 184 frames, with 15,291 points, 111,526 observations and a mean error of 0.477 pixels. Focal length is 860.6 pixels at 1280 × 720, with radial distortion coefficient −0.171. The undistorted vertical field of view is about 45°. The lens distortion visibly changes the outer edges.

The [UDC Tower](https://www.thepearlqatar.com/en/Inside-the-Island/Projects/List/UDC-Tower) and [Tower 121](https://tower121.com/tower-121/) are both about 201 m and 42 floors. The derived model heights use these published figures. Tower 121 stands to the left of an arriving driver. UDC is on the right. The upper signs are around 116 m above street level in the registered images.

The [Gewan entrance designer](https://www.dar.com/projects/gewan-island) describes a 250 m cable-stayed bridge with two 43 m pylons. [Midmac](https://www.midmac.net/project/gewan-island-main-entrance-bridge-works-package-pk4-bridges/) also gives 250 m. The mapped central arc is 208.6 m, with separately mapped entry and exit ramps. Do not add a second straight bridge. Use the actual curved road 1034237765 plus adjoining roads 1034237764 and 1050980426. The crowns were reconstructed at roughly 43–46 m. The right-hand pylon sits closer to the camera. Placement along the OSM centreline is approximate. Both the render and motion simulation use the same deck profile and the two markers in MotionRoad.hpp. The curved bridge has a clear driveable section beneath the arches, with structural legs at the sides. A different crossing farther east carries a roundabout above the centre lanes of Pearl Boulevard.

A pose near the approach in video 03 at 53:16 is x −1992.8, z −272.5, yaw 103.36°, pitch 10.85°. The camera travels on Al Safliya Street and then Street 100, beside the central route. At 53:24 the corresponding pose is about (−1850.3, −238.7) at yaw 101.2°. Distinguish the side road with views of the tower entrances from the sunken through lanes.

## Repeating the measurements

The game has no Python dependency. These are offline survey tools. Each data set needs its own fresh directory, with the two solver files from tools/measure and a frames directory. The [footage index](continuation/Footage.md) links to the source videos. At 1280 × 720, extract video 01 for 53.99 seconds starting at 270 seconds, fps 3, Q_%04d.jpg starting 810. For video 03, extract 45.985 seconds from 3180 seconds at fps 4, Q_%05d.jpg starting 12720. The source of the timestamps is the matching frame numbers.

Run bash run.sh in each directory, setting INITIAL_FOCAL to 975 for video 03. In a separate output directory with Python, NumPy and SciPy, pass the solutions subdirectory as the sole argument to tools/measure/qanat.py or tools/measure/gateway.py. The latter writes abfit.npz into the current working directory. The optical centre is held at image centre. Landmark readings are manually selected image points. Comparing full-resolution 3D captures from the same lens reveals mistakes more readily than the sparse cloud alone.
