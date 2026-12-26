# The Pearl in the browser

The island explorer uses the same C++23 map reader, world generators and simulation as the Mac edition. It builds the scene locally. The sea, skyline, street life and buildings are rendered at the current camera position. The still images in the menu are views from the renderer.

## Run

Install Node.js 26.15.1 or later and run these commands at the repository root.

```sh
npm ci
npm start
```

Open [localhost:3000](http://localhost:3000/). Choose **Explore in 3D** for the full island. Select a card to start closer. The map can also take you directly to a street or landmark. For local development, `npm run dev` serves the source modules, CSS and shaders directly. Use `npm start -- --host 127.0.0.1 --port 3100` to restrict the server to this computer on another port.

| To do this | Use |
| --- | --- |
| Orbit and tilt | Drag or use the arrow keys |
| Pan | Right-drag, Shift-drag, two fingers, or W A S D |
| Zoom | Wheel, pinch, + or − |
| Move closer to a point | Double-click or double-tap |
| Orbit continuously | Space or Orbit |
| Tour all 17 views | Play in the lower toolbar |
| Move between areas | [ and ] |
| Return to the island overview | Home |
| Open the map or pause | Tab or Escape |
| Hide all controls | Z or **Hide controls** in the pause menu. Press Z again or tap the view to restore them. |
| Change the light | Sun icon, N for night, H for haze, B for clear sky |
| Save a photo or toggle recording | O or Y, where supported |

The ten street starts also have aerial views. The seven additional views cover the whole island, Gewan, Marsa Arabia, Giardino Village, Floresta Gardens, Isola Dana and La Plage South. Use `?view=0` for the overview, `?view=1` for Qanat Quartier and `?view=3` for Porto Arabia. For street mode, use **Drive**, a guided route, or a shortcut such as `?start=1`. Desktop street controls stay hidden until you move the pointer to the top edge.

## Distribution

- `npm run build` writes the static site to `build/web/`. Serve that directory with HTTPS or localhost, JavaScript modules as JavaScript and WebAssembly as `application/wasm`. The files ending in `.gz` are read as compressed data by the application. Serve them as binary files without adding a Content-Encoding header for the existing compression.
- The built site caches the complete asset set in a versioned service worker cache. Give the first visit time to finish installing before disconnecting. Storage quotas and private browsing can prevent offline retention.
- `npm run pack` writes `build/The-Pearl.html`. Open that single file in a current browser for a self-contained copy. No server, external map tiles, fonts, API keys or login are required.
- Hardware acceleration is recommended. WebGPU is preferred. WebGL 2 is the fallback and can be forced with `?renderer=webgl`. Software rendering of the full city can be very slow.

## How it works

The checked-in `web/engine/` files let a clean checkout build the site without a compiler. A dedicated worker loads the map and uploads seven layers incrementally. C++ handles placement, visibility, render commands and simulation. The aerial rig in `web/src/island.js` supplies an independent camera to the same visibility pass. The engine limits the work waiting on the GPU and adjusts resolution in automatic mode.

The WebGPU renderer uses reversed depth, a deferred light pass, cascaded shadows, planar water reflections, cached local lighting and temporal accumulation. The WebGL 2 renderer has its own GLSL programs. The scene uses metres with X east, Y up and Z south. Camera heading is measured clockwise from north.

Use `npm run engine` after changing the portable C++ world or `web/Bridge.cpp`. Put Emscripten 7.0.5, Node, GNU Make and a host C++23 compiler on PATH first. This rebuilds the Wasm module and the mesh-specific recess data. `npm run lighting` is a separate, expensive local rebuild of the ground and probe fields using a C++23 compiler with OpenMP and Python 3. Neither command contacts a remote rendering service.

## Verification

```sh
npm test
npm run pack
python3 web/tests/browser.py --swiftshader
bash tests/check-districts.sh
bash tests/check-coastalvillas.sh
bash tools/measure/check-buildings.sh
```

The browser checks require Playwright for Python, Pillow and Chromium. Omit `--swiftshader` on a machine with a working hardware adapter. Restrict to one backend with `--only webgpu`, `--only webgl`, `--only offline` or `--only standalone`. Use `?inspect` for a read-only snapshot at `window.pearl`. The browser test entry points are served only by the test harness.

## Reconstruction limits

The starting point is the project's December 2026 OpenStreetMap extract and its reference surveys. Roof forms and façade detail are modelled or inferred where direct measurements are missing. The map can omit new construction and individual private plots. See the [building review](CommunitySites.md), [visual plan](continuation/The-Pearl-realism-plan.pdf) and [source credits](../assets/guide/Credits.txt).
