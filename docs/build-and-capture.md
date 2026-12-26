# Building, capturing and checking

For the **browser edition**, see [WebGPU build, capture and checks](Browser.md).

## Build on a Mac

The ready-to-play bundle needs no developer tools. To rebuild from source use Xcode with the C++23 and Metal compilers available through `xcrun`. Since Xcode 26 the Metal compiler is a separate download: `xcodebuild -downloadComponent MetalToolchain`. From the source directory, unpack the lighting files once, then build the app.

```sh
gzip -dk assets/ambient/groundlight.pgl.gz assets/sky/probes.prb.gz
bash tools/build.sh
```

The last line gives the signed app location. By default the script uses the configured development build directory or a local `build/the-pearl-qatar` folder. Set `PEARL_OUT` to choose a different folder. The source archive includes the portable daylight and reflection data, so a local rebuild can run offline.

The app needs macOS 27. The build passes 27.0 to every compiler and writes it into `Info.plist`, whatever the build Mac runs. `PEARL_MACOS_MIN` sets another minimum for a test build. Lower the default only after a test on that macOS.

## Sign and notarise a release

Without further settings the app is signed for the Mac that built it. A release that opens after a download needs a "Developer ID Application" certificate in the login keychain, and a keychain profile for Apple's notary service. Make the profile once. The command asks for the Apple ID, the team and an app-specific password, and keeps them in the keychain.

```sh
xcrun notarytool store-credentials
security find-identity -v -p codesigning
```

The second command lists the full names of the certificates. Give the build both names, the certificate and the profile. It refuses one without the other.

```sh
PEARL_SIGN_IDENTITY="Developer ID Application: NAME (TEAM)" PEARL_NOTARY_PROFILE="PROFILE" \
  PEARL_FULL=1 PEARL_OUT=/path/to/a/new/folder bash tools/build.sh
```

The build signs with the hardened runtime and a secure time stamp, sends a ZIP of the app to Apple and waits for the answer, staples the ticket to the app and asks Gatekeeper about it. If a step fails, the build stops and an earlier app in that folder stays. The app needs no entitlements.

Make the ZIP for the release from the finished app, so that it carries the ticket.

```sh
ditto -c -k --keepParent "/path/to/a/new/folder/The Pearl Qatar.app" The-Pearl.zip
```

Before you publish it, download that ZIP through a browser on another Mac and open the app. It should start after the usual question about a download. Then take the **Open Anyway** steps out of the README and [the playing guide](play.md).

`bash tests/check-macsigning.sh` covers the order of the steps and every refusal with stand-ins for Apple's tools. It needs no certificate.

## Capture a drive

The executable lives inside the app. A local build is named `The Pearl Qatar.app` and the download unpacks to `The-Pearl-Bahriya.app`. Set `app` to the copy you want to use. These examples and the film commands below expect it in the current folder. A capture simulates time in fixed steps, independent of the time the computer takes to generate each frame.

```sh
app="./The Pearl Qatar.app"  # or "./The-Pearl-Bahriya.app" for the download
pearl="$app/Contents/MacOS/Pearl"
"$pearl" --tour --time 20.5 --shot canal.png --size 3840 2160
"$pearl" --tour --haze --video route.mp4 --audio route.wav --seconds 60 --fps 30 --size 3840 2160
"$pearl" --tour --benchmark 1800 --fps 60 --size 2560 1440
```

Video and audio are written separately for editing. Read [capture options](Capture.md) and [camera tracks](CameraTrack.md) for custom lenses, stills, light direction, free camera paths and filming from outside the vehicle.

## Recreate the four films

Each script takes the app, using the `app` variable set above, and a new output directory. The recordings use FFmpeg and ffprobe. The island, Corso Venezia and Viva Bahriya films also use C++23 to create the [waterfront](Waterfront.md) and [street sound](VeneziaSound.md) around the driving clips.

```sh
bash tools/film/drive.sh "$app" canal
bash tools/film/render.sh "$app" island
bash tools/film/venezia.sh "$app" venezia
bash tools/film/bahriya.sh "$app" bahriya
```

All four last a minute at 3840 by 2160. The canal drive, Corso Venezia and Viva Bahriya play at 30 frames per second. The island survey plays at 24. Append `hd` to the island, Venezia or Bahriya command for a 1920 by 1080 preview. Each folder retains the camera settings or log, original clips, stereo sound and loudness report.

Open `canal/drive-sound.mp4`, `island/island.mp4`, `venezia/venezia.mp4` or `bahriya/bahriya.mp4`. The nine shots in Venezia include the G approach from Porto Arabia and the V crossing in Qanat Quartier. The final four shots follow the Cruiser past the golden disc, pass through the marina and cross the fountains at Souq Al Medina. Both street films use the app's own renderer throughout.

Viva Bahriya follows the E drive east past Sevilla Street and the roundabout gardens. The camera moves between the driver’s seat, the roadside and the pools. Four shots use the driving sound recorded during that very take. The other five feature a separate stereo mix of the fountain, marina and surrounding streets.

## Portable checks

The Bahriya build passed 368 of 370 Linux checks. Two traffic tests (`check-exitproof` and `check-exitrelease`) missed the 900 m distance target on a modified junction layout. The car covered 834 m in 120 seconds.

With a C++23 compiler on Linux, run the portable checks from the source folder. The optional second command drives all ten starts for 20 minutes with and without traffic, recording position, impacts, road departures and the longest standstill. The last argument limits concurrent workers.

```sh
bash tests/run.sh
bash tools/measure/endurance.sh 1200 12345 "0 1" 20
```

`run.sh` compiles each engine file once per set of compiler flags and shares the result between the checks. A check started on its own, such as `bash tests/check-motion.sh`, compiles what it needs. Add names to run only some checks, and `-j` to run several at once. A few checks have time limits or measure time, so leave cores free.

```sh
bash tests/run.sh -j 3
bash tests/run.sh motion map junctions
```

GitHub runs the syntax check of all scripts and a small part of the suite on every pull request and every change of `main` (`.github/workflows/checks.yml`). The full suite and the Mac checks are run by hand. The `tests/run-*.sh` scripts are not part of the suite: they repeat a group of checks for one feature, or trace a drive.

The normal test suite uses shorter journeys. The endurance script prints its output folder. Read `summary.txt` there and the individual trace for any location that needs attention. Successful execution means the measurements were collected, so check the actual impact counts and stop times.

Daylight and reflections can be recomputed from the scene using the [ground light](GroundLight.md) and [reflection probe](Probes.md) tools. The Mac reads the finished files at startup and handles moving shadows, mirrors, steering, sound and rendering locally.
