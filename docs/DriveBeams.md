# Moving lights after dark

Set `Frame.night` and call `vehicles::setPlayerBraking` before `drawVehicles`, as the app already does. Rebuild the C++ objects, renderer and metallib together. The last field in `Frame` is now a default-empty `render::DriveLights drivingLights`. Every fleet draw replaces it, even in daylight or with an unbuilt fleet. Independent eyes and tracked cameras retain traffic and use the existing hidden player sentinel. Cockpit, chase and `--show-car` keep the player's lights. Parked instances never join the list.

## Sources

Each row group describes one car. The model's two front lenses and two rear units sit at their respective midpoints plus or minus the rolled right axis times the half spacing. The LC300 uses the middle of its three reflector wells and the tailgate LED strip. The traffic models use the first dipped projector, the shuttle's larger reflector and each model's own brake faces. The axes follow the same roll, pitch and yaw as `carToWorld`, including the exterior model's fallback lean. The cockpit uses its supplied pose.

The player takes priority. Up to seven cars share the list. Traffic is selected by distance to the eye with stable ID and pose tie breaks. Fade starts at 54 m for the default 88 m limit. The next car outside the list sets a second fade across the final five metres of the ranking. Cars exactly tied at the capacity boundary contribute zero. Looking around does not aim the lights.

## Metal

| Slot | Payload | Bytes |
| --- | --- | ---: |
| 7 | Seven car records, count, grid origin and 28 × 28 one-byte masks | 1,376 |
| 8 | Per-side blocker distance and coverage for 88 front and 8 rear directions | 2,688 |

Both slots are valid in `lighting`, `rearMaterial` and `waterfront`. Daylight skips the light calculation. A 14 m world cell lists only cars whose conservative beam boxes touch it. The surface shader tests the indicated bits and evaluates the pairs in car space. The mask also covers a distant player viewed with `--show-car`.

With lights present, `driveBlockers` reads the existing overhead depth and material pass before the rear and water views. It runs once per direction, up to 1,344 threads, with no extra geometry pass. The nearest substantial obstruction softens the beam beyond its face. Comparing neighbouring directions before interpolation keeps the wall itself lit. Narrow high masonry can block the light while a broad roof stays open. The 64 m overhead square follows the main view. Blocker coverage fades towards its edges and from 39 to 46 m along each beam. Thin posts, overhead decks, objects beneath foliage and distant cars can still give approximate shadows. Rear visibility uses a coarser fan over six metres.

The dipped pattern blends two hot spots with a wider foreground skirt. Its upper edge rises gently to the right. Road paint and signs return more light than ordinary surfaces. The pair fades between 43 and 76 m from the lenses. The short red spill responds to braking. Glass, facades, lamp emitters, the cabin interior, water and sky receive no direct spill. Water can reflect lit geometry. These are artistic values guided by the night survey and lamp-only driving captures.

## Focused checks

- On Linux run `bash tests/check-drivebeams.sh`. It builds the real fleet and motion code, checks all eight models against the lamp geometry and exercises the selection, transforms, camera modes, mask and empty cases.
- On a Mac run `bash tests/native-drivebeams.sh`. It builds a private 768 × 432 Metal fixture under `$CLEAN_DEV_BUILDS` with API validation and writes PNGs there. It checks the lane at 48 m, the twin pattern, cut-off, yaw, bank, grade, vehicle and wall shadows, running and brake light, mirror, quay, inactive materials and daylight controls.
- `MTL_DEBUG_LAYER=1 bash tests/native-night.sh` exercises the previous empty-list paths. The isolated fixtures leave the city shots and 1440p timing to integration.
