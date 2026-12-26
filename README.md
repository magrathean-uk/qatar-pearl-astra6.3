<p align="center">
  <img src=".github/icon.png" width="96" height="96" alt="">
</p>

<h1 align="center">The Pearl, Qatar</h1>

<p align="center">Explore The Pearl in your browser, from the whole island down to its canals, plazas and waterfronts.</p>

<p align="center">
  <a href="https://github.com/magrathean-uk/qatar-pearl-astra6.3/releases">Releases</a> ·
  <a href="https://github.com/magrathean-uk/qatar-pearl-astra6.3/tree/main/docs">Documentation</a> ·
  <a href="https://github.com/magrathean-uk/qatar-pearl-astra6.3/blob/main/assets/guide/Map.pdf">Driving map</a>
</p>

## Explore in 3D

![The Pearl from the browser's WebGPU renderer](web/art/2.webp)

Use Node.js 26.15.1 or later and a current browser with hardware acceleration.

```sh
npm ci
npm start
```

Open [localhost:3000](http://localhost:3000/) and choose **Explore in 3D**.
Drag to orbit, scroll to zoom and right-drag to pan. Choose one of 17 views,
press **Tab** for the map or use the play button to tour the island.
The **Drive** option takes you down to the street.

- **WebGPU** with a WebGL 2 fallback. The original C++23 engine runs in a WebAssembly worker.
- **Offline** after installation. Run `npm run pack` for a self-contained `build/The-Pearl.html` or `npm run build` for a static site in `build/web/`.
- The road and building layout come from **OpenStreetMap** data covering 159.85 km of mapped centrelines.
- Streets, architecture, vehicles, people and boats are built in C++ from the map and hand-authored models.
- The [browser guide](docs/Browser.md) covers controls, deployment and rebuilding the engine. Some elevations, hidden façades and individual plots are estimated.

## Original macOS edition

The native Apple silicon app uses Metal and shares its world with the browser.

[Playing The Pearl, Qatar](docs/play.md) has the controls, the ten starts and the guided
drives. [Building, capturing and checking](docs/build-and-capture.md) covers rebuilding the
app, stills and video capture, the four films and the portable checks. To resume
development on a fresh Mac, start with the [continuation guide](docs/continuation/README.md).

To play, download `The-Pearl-Bahriya.zip` from the
[Bahriya release](https://github.com/magrathean-uk/qatar-pearl-astra6.3/releases/tag/bahriya),
unzip it and open the app. macOS blocks the first launch because the app is signed only for
local use and is not notarised by Apple. To allow it:

1. Open the app once and close the warning without moving the app to the Bin.
2. Open System Settings, then Privacy & Security.
3. Choose **Open Anyway** beside the message about the app, then confirm.

The current download needs macOS 27.2 or later and a Mac with Apple silicon. A build from
source accepts macOS 27.0 or later; it has not been tested on 27.0 or 27.1.

To rebuild from source you need Xcode with the C++23 and Metal compilers. Since Xcode 26 the
Metal compiler is a separate download: `xcodebuild -downloadComponent MetalToolchain`.

```sh
gzip -dk assets/ambient/groundlight.pgl.gz assets/sky/probes.prb.gz
bash tools/build.sh
```

Set `PEARL_OUT` to choose the output folder. Rules for contributors are in [AGENTS.md](AGENTS.md).

## Features

- Ten start positions across the island, from Qanat Quartier to Fasht Al Heraif.
- Guided drives that hand control back as soon as you steer or brake, with hands-free driving.
- Cockpit, chase and bonnet views, day and night lighting, sea haze and a clear-sky option.
- The speed on the car's own display, a menu with every drive, view and light, and 4K pictures.
- Vehicle and environmental sound, and gamepad support.
- Still, video and benchmark capture with a fixed time step, plus scripts to recreate four films.
- Portable Linux checks and an endurance script that records impacts and standstills.

## Screenshots

<p>
  <img src="docs/views/Canal.jpg" width="280" alt="Qanat Quartier canal">
  <img src="docs/views/Cruiser.jpg" width="280" alt="Driving in Qanat Quartier">
  <img src="docs/views/Over-water.jpg" width="280" alt="The island from above the water">
</p>

## Security

Report vulnerabilities privately through GitHub's private vulnerability reporting on this repository.

## Licence

All rights reserved. You may read the source and run the released app. Any other use needs written permission. These parts carry their own terms or involve third-party material:

| Path | What it is | Terms |
| --- | --- | --- |
| `assets/pearl.map`, `src/CoastData.hpp` | Derived from OpenStreetMap, © OpenStreetMap contributors | [Open Database Licence 1.0](https://opendatacommons.org/licenses/odbl/1-0/) |
| `assets/textures`, except `Leaves.png`, `Facade.png`, `Merchants.png` and `Sign.png`, which were made for this project | Surfaces from Poly Haven and `Hedge.png` by Para | CC0 |
| `assets/sky/diffuse.rgba16f`, `spec*.rgba16f`, `twilight.rgb9e5` | Sky panoramas from Poly Haven | CC0 |
| DA3NESTED-GIANT-LARGE weights, fetched by `tools/vision`; not in the repository or the app | Used by the offline measurement tools | [CC BY-NC 4.0](https://huggingface.co/depth-anything/DA3NESTED-GIANT-LARGE); the [Depth Anything 3 code](https://github.com/ByteDance-Seed/Depth-Anything-3) is Apache-2.0 |
| SegFormer B5 Cityscapes weights, fetched by `tools/vision`; not in the repository or the app | Used by the offline measurement tools | [NVIDIA Source Code License for SegFormer](https://github.com/NVlabs/SegFormer/blob/master/LICENSE): non-commercial use only (research or evaluation). Trained on Cityscapes, whose [licence](https://www.cityscapes-dataset.com/license/) is non-commercial |
| Parts of `src`, `docs/ref`, `tools/survey.py`, `tools/coast/bake.cpp`, `assets/pearl.map` and `assets/sky/shore.rg8` (the imagery itself is not included) | Some positions, outlines and shapes were measured, fitted or interpreted from Qatar Centre for GIS aerial imagery, including the Street 151 villas, the Isola Dana turning circle, the western Porto Arabia berths and the Marina Drive compounds | The [imagery service](https://services.gisqatar.org.qa/server/rest/services/Imagery/QatarSatelitte_WGS84/MapServer) has an empty copyright field and states no licence; the gisqatar.org.qa site says all rights reserved and sells map and imagery data |

The Pearl, Qatar is an independent project. It is not connected with, or endorsed by, any car maker, property developer or hotel shown in it. Names and emblems belong to their owners.

See also the [credits](assets/guide/Credits.txt).

## Credits

Map data from [OpenStreetMap](https://www.openstreetmap.org/copyright) contributors, via a
[Geofabrik](https://download.geofabrik.de/asia/gcc-states.html) extract. Qatar Centre for GIS
aerial references, and surface data and sky panoramas from [Poly Haven](https://polyhaven.com/).
The full list is in [assets/guide/Credits.txt](assets/guide/Credits.txt).
