# Resume The Pearl, Qatar

**26 December 2026** · [Browser edition](../Browser.md) · [Community buildings and villa roofs](../CommunitySites.md)

**Bahriya · 14 December 2026** · [Visual plan](The-Pearl-realism-plan.pdf) · [Road coverage](Coverage.md) · [Reference footage](Footage.md) · [Mac game and 4K film](https://github.com/magrathean-uk/qatar-pearl-astra6.3/releases/tag/bahriya)

Start with the first block of Street 201 in Qanat Quartier. The [design reference](../ref/Qanat-driver-mock.png) shows the intended view from the Land Cruiser. Keep the clear windscreen, narrow strip of dashboard and no HUD. The [actual opening view](baseline/k1.png) is the comparison baseline.

## Recover from GitHub

Use an Apple silicon Mac with Xcode and its Metal toolchain. Since Xcode 26 the Metal compiler is a separate download: `xcodebuild -downloadComponent MetalToolchain`. The map, surface art, sky, sound synthesis, C++23 engine, tests and precomputed lighting are in Git. The build works offline once cloned. These commands start in a directory without an existing checkout.

```sh
git clone https://github.com/magrathean-uk/qatar-pearl-astra6.3.git
cd qatar-pearl-astra6.3
xcrun -find metal
gzip -dk assets/ambient/groundlight.pgl.gz assets/sky/probes.prb.gz
shasum -a 256 -c docs/continuation/evidence/assets.sha256
PEARL_OUT="$PWD/build" bash tools/build.sh
codesign --verify --strict --deep "build/The Pearl Qatar.app"
open "build/The Pearl Qatar.app"
```

Unpack the two compressed files once per clone. The recess lighting is already uncompressed. Check the five asset hashes before comparing renders. The renderer can fall back to simpler lighting when files are missing. Use the GitHub release for a ready-to-play copy. For future edits, start on `main` with these notes. The `bahriya` tag preserves the original game source.

## Repeat the recovery check

From the repository root, run the following in a fresh output directory. The first command group renders five day views, the second captures the St Regis arrival at 108 seconds. The six [original PNGs](baseline/) are included.

```sh
root="$PWD"
game="$root/build/The Pearl Qatar.app/Contents/MacOS/Pearl"
checks="$root/docs/continuation"
(
  set -e
  cd "$(mktemp -d "$root/build/comparison.XXXXXX")"
  pwd
  "$game" --size 1920 1080 --shots "$checks/cameras/compare-day.txt"
  "$game" --size 1600 900 --arrival --shots "$checks/cameras/compare-night.txt"
  shasum -a 256 -c "$checks/baseline/SHA256SUMS"
)
```

An independent GitHub clone rebuilt on an M3 Pro with macOS 27.2 and Xcode 27.2 reproduced all six PNGs byte for byte. That was the `bahriya` renderer. The temporal samples are now centred vertically as well, which moves accumulated surfaces by about 0.06 pixels, and raised water, distant small shadows and blue-sky reflections changed too. A current build will not match these checksums. Compare the pictures by eye until they are recorded again. Other GPU or SDK versions may encode the files differently. If a checksum differs, compare decoded images, camera settings, lighting files and build version before changing the scene.

## First work after recovery

1. **Street 201, then Al Safliya.** Freeze camera, traffic seed and sun. Record one minute in each direction. Test tyre contact, kerb wear and filtered light beneath trees separately. Recheck the winning changes on the approach to the twin towers. Keep colour fidelity around 80% when recordings disagree.
2. **Check the silhouette.** The [blue sign](evidence/Entrance-alignment.csv) misses its centre by 12.9 pixels on average at 1,280 pixels wide. Its projected height averages 15.8% short in four frames. Check the lens and corners on a second approach before resizing it. Use the [gantry measurements](evidence/Gantry-alignment.csv) for the overhead panels.
3. **Check the turns.** Work through [65 priority road records](Pearl-road-audit.csv) in groups A–D. Compare the first 48 nearby [building records](Pearl-building-review.csv) with the custom models. Check each road layer, return view and permitted direction. Keep visual quality and lane coverage separate.
4. **Test depth and motion.** Try six recessed Medina shops, then the hotel doors at night, the canal reflections on a turn and motion vectors on one passing vehicle. Keep a change only if it improves at least four of six held-out clips without ghosting or losing sign detail.
5. **Widen the survey.** Use the ten-area checklist on page 5 of the plan. Recompute affected light fields after the geometry settles. Repeat the same drives and controls. Target 1440p at 60 fps and 4K at 30 fps, including a sustained live test.

The [street lighting helper](../../src/Streets.metal.h) receives a flat grade from the [daylight pass](../../src/Pearl.metal#L1513-L1518). A check at 1,437 positions across the 2.35 m Street 201 crest found no altitude fade. The field there encoded heights of 22–28 m and only starts fading at 65% of that height. Leave that change out of the first experiment. Test other bridges separately.

## Reusable measurements

| Material | How to use it |
| --- | --- |
| [Day survey](cameras/survey.txt) and [entrance](cameras/dawnGate36.txt) | Use `--size 1920 1080 --shots FILE`. The day survey includes the seven Qanat views and nine entrance poses. |
| [Night](cameras/fullNight20.txt) and [hotel arrival](cameras/fullNight20J.txt) | Use `--size 1600 900 --shots FILE`. Add `--arrival` for the hotel file only. |
| [Floresta](cameras/floresta.txt) | Use `--size 1824 1026 --shots FILE`. Run each set in a different empty folder. Several sets reuse filenames. |
| [Driving results](evidence/Drives.csv) and [test map](evidence/Bahriya-test-drives.pdf) | The 60 runs covered 748.62 km with repeats, zero impacts, roadside contacts or off-road time. The longest slow spell reached 51.2 s. [Tour endpoints](evidence/Tour-ends.txt) cover T, I and J separately. |
| [Pedal tests](evidence/Pedals.csv) and [physics traces](evidence/Pedal-traces.csv) | S and Down reverse from rest. From speed they brake and wait roughly 0.9 seconds at rest before reversing. Keep all 27 tests. A physical controller remains unverified. |
| [Route timings](evidence/Route-performance.csv) and [frame times](evidence/Frame-timings.csv) | M3 Pro off-screen means were 79.69 fps at 1440p and 48.03 fps at 4K. Repeat the same seven-second segments before judging live performance. |
| [Mac results](evidence/Mac-suite.txt) and [Linux results](evidence/Linux-suite.txt) | Archived results were 37/37 and 368/370. [Exit proof](evidence/check-exitproof.txt) and [exit release](evidence/check-exitrelease.txt) reached 834.1 of 900 m at 120 s on a modified legacy junction, start 7, seed 3201. Preserve the assertions. The shipped junction passed its separate test. |
| [Capture](../Capture.md), [eight-drive script](evidence/Eight-Drives.sh) and [chapters](evidence/Chapters.csv) | Use Bash with the app path and a new folder for the eight-drive edit. Recording uses FFmpeg. |

## Source guide

- [Map and survey](../map.md) · [Camera reconstruction](../Survey.md) · [Districts](../Districts.md) · [Street life](../StreetLife.md) · [Building signs](../Shopfronts.md) · [Shop interiors](../Merchants.md)
- [Lighting](../Illumination.md) · [Day exposure](../StreetExposure.md) · [Ground lighting](../GroundLight.md) · [Reflection probes](../Probes.md) · [Irrigation](../VergeWater.md) · [Water](../WaterOptics.md) · [Frame stability](../Temporal.md)
- [C++ world](../../src/World.hpp) · [Metal renderer](../../src/Renderer.mm) · [Shaders](../../src/Pearl.metal) · [Vehicle and traffic](../../src/Motion.cpp) · [Build script](../../tools/build.sh) · [Portable checks](../../tests/run.sh)

The design and engineering notes describe the original experiments. Some historical test commands refer to the author's local scheduling tools. The clean build and comparison commands above use standard macOS tools and Xcode.

## What lives outside Git

The 24 original videos (99.28 GB) and intermediate photogrammetry projects are external. The [index](Footage.md) records the source links and timestamps. Availability can change. Keep a separate copy of the originals if you need to repeat the camera surveys exactly. The map input `pearl-wide.osm.pbf` (6.5 MB, SHA-256 `6a78c4a05bb895694b3e7d6401da6a500c100453848c243b72b61b5ac0283fa2`) is external too. Keep a copy: `assets/pearl.map` and `src/CoastData.hpp` can be made again only from it ([how](../map.md)), and it stays under the Open Database Licence 1.0. The repository includes the solved camera poses, measured data and comparison frames needed to resume the simulator. Private machine settings, account details, chat transcripts and worker logs are excluded.
