# The Pearl, Qatar

Drive a Land Cruiser 300 through a real-scale interpretation of The Pearl. You start on Street 201 in Qanat Quartier, facing the canal crossing. The engine draws the view from the car’s current position. You can stop, change direction, leave the guided route and drive back through the same streets.

[Download for Apple silicon](https://github.com/magrathean-uk/qatar-pearl-astra6.3/releases/download/bahriya/The-Pearl-Bahriya.zip) · [Download the 4K film](https://github.com/magrathean-uk/qatar-pearl-astra6.3/releases/download/bahriya/The-Pearl-Bahriya-4K.mp4) · [Driving map](assets/guide/Map.pdf)

[Resume development on a fresh Mac](docs/continuation/README.md) · [Realism plan](docs/continuation/The-Pearl-realism-plan.pdf) · [Progress towards 95% road coverage](docs/continuation/Coverage.md)

![Qanat Quartier canal in the simulator](docs/views/Canal.jpg)

## First minute

Unzip the download and open **The-Pearl-Bahriya.app** on the Mac. It includes the map, sun and sky lighting, vehicle and environmental sound, scenery and controls. There is no account, network connection or third-party engine to start.

The Land Cruiser waits with the parking brake on. Accelerate to move away, or press **T** for a continuous drive that stops at the canal. Any steering, throttle or braking input puts you in control. To try the other approach, press **0** for Al Safliya Street and head for the twin towers.

| Action | Control |
| --- | --- |
| Accelerate, steer, brake | W, A or D, S or use the arrow keys |
| Reverse | Hold S or ↓ at a stop. From speed it brakes, pauses a second, then backs up. R + W also works |
| Handbrake | Space |
| Look around or centre the view | Drag or right-click |
| Cockpit, chase or bonnet view | C |
| Morning, dawn or late afternoon | L |
| Night or return to the previous daylight | N |
| Switch marine haze on or off | H |
| Toggle clear blue sky in bright daylight | B |
| Canal tour or Isola Dana drive | T or I |
| St Regis arrival on Marsa Arabia | J |
| Corso Venezia over the canal | V |
| Porto gateway along Pearl Boulevard | G |
| Street 181 towards Viva Bahriya | E |
| Pearl Boulevard towards Floresta Gardens | F |
| Al Safliya Street through the entrance arch | K |
| Toggle hands-free driving | P |
| Recover the car | Delete |
| Sound | M |
| Open the driving map and controls | ⌘ / or Help → Driving Map and Controls |
| Quit | ⌘ Q |

The [driving map](assets/guide/Map.pdf) shows the ten starts. Select **1** for Qanat Quartier, **2** for Abraj Quartier, **3** for Porto Arabia, **4** for Medina Centrale, **5** for Viva Bahriya, **6** for Corso Venezia, **7** for Marsa Malaz, **8** for Fasht Al Heraif, **9** for Pearl Boulevard and **0** for the outside approach. The [controls](docs/controls.md) include a gamepad layout.

## Drives around the island

Press **I** for the [guided 2.06 km drive](docs/Causeway.md). It crosses the bridge, follows Ras Saihan and stops just before the tip. Press **I** again to start over.

Press **E** to drive east from Street 181 towards Viva Bahriya. **F** starts just past the water garden and follows the park to the Floresta fountain. **V** takes you over the canal on Corso Venezia and **G** starts at the Porto gateway. The Land Cruiser sets off in traffic. Steer or brake to take over. **K** starts before the blue kiosks on Al Safliya Street, facing the Abraj towers. **B** gives all five [drives](docs/DriveStarts.md) a clear blue sky in daylight.

Press **J** for the [598 m hotel approach](docs/ArrivalDrive.md). The Cruiser passes through the arch at Street 110, crosses the bridge and climbs to the St Regis entrance. Allow about two minutes. Press **N** during any drive for [night lighting](docs/Night.md). Press it again to restore daylight, or choose a different sun position with **L**.

To drive there yourself, choose **8** for Fasht Al Heraif. Head east over the Ras Saihan bridge. The causeway continues for about 1.93 kilometres beyond the far abutment. Follow the main road by hand past the private islets to the turning circle. See the [extended chart](assets/guide/Map.pdf).

![Land Cruiser in the simulator](docs/views/Cruiser.jpg)

![The island from above the water](docs/views/Over-water.jpg)

## What is reconstructed

The map supplies the road and building layout. The engine constructs bridge decks, canal crossings and the underpass in 3D. The 159.85 km total counts mapped centrelines, including mainland approaches, individual carriageways, private lanes and service roads. The 3D streets, architecture, vehicles, furniture, people and boats are built in C++ from the map and hand-authored models. The graphics code uses Metal. The supplied reference film, real drives and aerial photos informed modelling and comparison. YouTube footage is external reference material and is unnecessary to play.

Street 201 and the main entrance have the closest survey coverage. The farther parts of the island use more repeated building, planting and street kits. Rooflines, unseen elevations, traffic paths, pool depths and details hidden from the road include estimates. The handling and automatic traffic are simulations of ordinary driving. The local car model and ambient audio are original interpretations.

See the [credits](assets/guide/Credits.txt), [map notes](docs/map.md), [materials](docs/materials.json), [vehicle description](docs/Vehicles.md) and [lighting overview](docs/Illumination.md).

## Build on a Mac

The ready-to-play bundle needs no developer tools. To rebuild from source use Xcode with the C++20 and Metal compilers available through `xcrun`. From the source directory, unpack the lighting files once, then build the app.

```sh
gzip -dk assets/ambient/groundlight.pgl.gz assets/sky/probes.prb.gz
bash tools/build.sh
```

The last line gives the signed app location. By default the script uses the configured development build directory or a local `build/the-pearl-qatar` folder. Set `PEARL_OUT` to choose a different folder. The source archive includes the portable daylight and reflection data, so a local rebuild can run offline.

## Capture a drive

The executable lives inside the app. These examples use an app in the current folder. A capture simulates time in fixed steps, independent of the time the computer takes to generate each frame.

```sh
pearl="./The Pearl Qatar.app/Contents/MacOS/Pearl"
"$pearl" --tour --time 20.5 --shot canal.png --size 3840 2160
"$pearl" --tour --haze --video route.mp4 --audio route.wav --seconds 60 --fps 30 --size 3840 2160
"$pearl" --tour --benchmark 1800 --fps 60 --size 2560 1440
```

Video and audio are written separately for editing. Read [capture options](docs/Capture.md) and [camera tracks](docs/CameraTrack.md) for custom lenses, stills, light direction, free camera paths and filming from outside the vehicle.

## Recreate the four films

Each script takes the app and a new output directory. The recordings use FFmpeg and ffprobe. The island, Corso Venezia and Viva Bahriya films also use C++20 to create the [waterfront](docs/Waterfront.md) and [street sound](docs/VeneziaSound.md) around the driving clips.

```sh
bash tools/film/drive.sh "./The Pearl Qatar.app" canal
bash tools/film/render.sh "./The Pearl Qatar.app" island
bash tools/film/venezia.sh "./The Pearl Qatar.app" venezia
bash tools/film/bahriya.sh "./The Pearl Qatar.app" bahriya
```

All four last a minute at 3840 by 2160. The canal drive, Corso Venezia and Viva Bahriya play at 30 frames per second. The island survey plays at 24. Append `hd` to the island, Venezia or Bahriya command for a 1920 by 1080 preview. Each folder retains the camera settings or log, original clips, stereo sound and loudness report.

Open `canal/drive-sound.mp4`, `island/island.mp4`, `venezia/venezia.mp4` or `bahriya/bahriya.mp4`. The nine shots in Venezia include the G approach from Porto Arabia and the V crossing in Qanat Quartier. The final four shots follow the Cruiser past the golden disc, pass through the marina and cross the fountains at Souq Al Medina. Both street films use the app's own renderer throughout.

Viva Bahriya follows the E drive east past Sevilla Street and the roundabout gardens. The camera moves between the driver’s seat, the roadside and the pools. Four shots use the driving sound recorded during that very take. The other five feature a separate stereo mix of the fountain, marina and surrounding streets.

## Portable checks

The Bahriya build passed 368 of 370 Linux checks. Two traffic tests (`check-exitproof` and `check-exitrelease`) missed the 900 m distance target on a modified junction layout. The car covered 834 m in 120 seconds.


With a C++20 compiler on Linux, run the portable checks from the source folder. The optional second command drives all ten starts for 20 minutes with and without traffic, recording position, impacts, road departures and the longest standstill. The last argument limits concurrent workers.

```sh
bash tests/run.sh
bash tools/measure/endurance.sh 1200 12345 "0 1" 20
```

The normal test suite uses shorter journeys. The endurance script prints its output folder. Read `summary.txt` there and the individual trace for any location that needs attention. Successful execution means the measurements were collected, so check the actual impact counts and stop times.

Daylight and reflections can be recomputed from the scene using the [ground light](docs/GroundLight.md) and [reflection probe](docs/Probes.md) tools. The Mac reads the finished files at startup and handles moving shadows, mirrors, steering, sound and rendering locally.
