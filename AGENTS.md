# The Pearl, Qatar

The browser island explorer and the native Apple silicon app share a C++23 world built from OpenStreetMap data and hand-authored models. Both run offline with no account. The browser uses WebAssembly, WebGPU and a WebGL 2 fallback. The Mac app uses Metal.

## Layout

- `web/` contains the browser entry point, scene bridge, renderer, shaders, local engine assets and browser tests. See [the browser guide](docs/Browser.md).
- `src/`: the engine. `Pearl.hpp` declares the shared types, `World.hpp` the build order of the layers, `App.mm` the app, input and captures, `Renderer.mm` and `Pearl.metal` the renderer, `Motion.cpp` with its `.inl` files the car and the traffic.
- `tests/`: `check-*.sh` are portable checks. Most need only a C++23 compiler, some also need `python3`, and a few assume Linux (`timeout` and `ulimit -v`). `run-*.sh` repeat a group of checks or trace a drive by hand, and `run.sh` does not pick them up. `native-*.sh` need a Mac with Metal.
- `tools/`: the app build, the native test runner, measurement drives, films, and the bakers for the lighting files.
- `assets/`: the map, textures, sky, lighting, start positions, driving guide and credits.
- `docs/`: notes on single features, plus the documents named below.

## Before you change the world

- Read the section of `docs/CONTRACT.md` for the layer you touch, and the declarations in `src/Pearl.hpp` before you change a shared type. Every layer reads them, so a silent change breaks a layer you did not open.
- Search `docs/DECISIONS.md` for the place or feature. It is in time order: a later entry replaces an earlier one.
- Units are metres and radians. East is positive X, up is positive Y, south is positive Z. Yaw zero faces north and grows to the right.
- For a driving fault, record the start position, seed, input and expected motion, and reproduce it in a deterministic case under `tests/` before you judge the picture.
- For a visual fault, hold camera, route, time, light and weather constant, so that the two pictures differ only by your change. `docs/Capture.md` has the options.

## Build

For the browser, use Node.js 26.15.1 or later, `npm ci` and `npm start`. Run `npm run pack` to generate both the static site and the single-file build. After editing the portable world or bridge, rebuild the checked-in WebAssembly and mesh lighting with `npm run engine`. The normal browser build uses the tracked outputs.

### Original macOS build

Unpack the two compressed lighting files in each clone or worktree, and again with `gzip -dkf` when a pull changes them. The build stops if one is missing or out of date.

```sh
gzip -dk assets/ambient/groundlight.pgl.gz assets/sky/probes.prb.gz
shasum -a 256 -c docs/continuation/evidence/assets.sha256
xcrun -find metal
PEARL_OUT=/path/outside/this/repository bash tools/build.sh
```

The build takes only tracked assets, so a new one needs `git add` first. The last line of output is the path of the app, which is signed for local use only unless the two names for a release are set (`docs/build-and-capture.md`). A successful build proves neither frame quality nor driving behaviour.

## Check

Run commands from the repository root and choose the smallest check that covers the change.

- Browser changes use `npm test`. For rendering or interaction changes, build with `npm run pack` and run `python3 web/tests/browser.py`. On a CPU adapter use `--swiftshader`.
- Motion, first step: `bash tests/check-motion.sh`. It drives a synthetic city, so it cannot show a fault at a real junction.
- Traffic or driving rules: also the check named after the rule, and a drive on the real map, such as `bash tests/check-drive.sh 75` or `bash tests/check-meet.sh`.
- A layer or feature: `bash tests/check-<name>.sh`. Its note in `docs/` usually names the check.
- Everything portable: `bash tests/run.sh`, on Linux. It is long. It compiles each engine file once per set of flags (`tests/cxx-shared.sh`), so do not edit `src/` while it runs. `-j 3` runs three checks at once, and names such as `motion map` run only those. It carries on after a failure, names what failed at the end and exits 1, which it always does because of the two known failures below. Any other name in that list is new.
- Shell scripts: `bash -n <script>`, one file at a time, because `bash -n` reads only its first argument. There is no other linter or formatter. The Mac runs `tools/` and `tests/native-*.sh` with its own bash 3.2, which rejects some things that pass on Linux, such as a `case` inside `$( )`, `mapfile` and associative arrays.
- GitHub runs browser packaging, engine and waterfront checks alongside shell syntax and a subset of the portable tests on pull requests and `main`. GPU and Mac verification are separate.
- Mac: `bash tools/native-test.sh` is the quick lane, and `--all` is the release gate with every native fixture. Both need `CLEAN_DEV_BUILDS` set to a folder outside the repository. Do not run two at once: they share the GPU and some output folders. `docs/NativeChecks.md` has the details.

`check-exitproof` and `check-exitrelease` are known to fail: the car covers 834 m of the required 900 m on a modified junction layout. Keep the limit. It records a real shortfall, and a looser one would hide the next.

`bash tests/check-drive.sh 75` fails too, at start 7, with 430 m of the required 450 m. It still drives and reports every start. Compare its figures with those of main, not its exit code. The suite runs it for 6 seconds, where the distance limits do not apply. The minimum distances of the suite are in `check-junctions` and `check-crossflow`.

## What must stay true

- Keep the native C++23 and Metal build and capture path intact. The browser compiles the shared city with Emscripten. Both editions must keep working without a third-party engine, network service or account.
- Preserve the unobstructed driver view in `docs/ref/Qanat-driver-mock.png`. Keep browser controls separate from the rendered scene so users can hide them and captures remain clear.
- Everything is deterministic for the same start, seed and input. No uninitialised state, no dependence on frame rate or on container order, and one random draw per statement, because C++ does not fix the order of function arguments. Captures and driving checks rely on it.
- A new reserved UV range goes into `docs/CONTRACT.md` before it is used, because the shader reads some ranges as special materials.
- Attribution stays complete. Map data is under the Open Database Licence 1.0, and `src/CoastData.hpp` is derived from it. A new source goes into `assets/guide/Credits.txt`. Do not add photographs or footage to the repository.
- Do not loosen a test limit or replace a baseline picture to make a change pass. Say why the old value was wrong.

## What needs separate approval

- Anything that costs money or runs on a remote machine. Never start a remote bake as part of a build: the job and upload scripts under `tools/ambient`, `tools/probes`, `tools/horizon` and `tools/vision` do that, and `tools/vision/fetch.py` and `tools/vision/depth.py` download several gigabytes.
- A release, a tag, a published download, or signing with a developer certificate.
- Adding a licence, or changing what the repository says about rights.

## Where things are written down

- `docs/continuation/README.md`: the current state, the ordered work list, baselines and measurements. Other dated notes are records of their time.
- `docs/DECISIONS.md`: decisions, oldest first. Add an entry when you change one.
- `docs/build-and-capture.md` and `docs/play.md`: for people who build or play. Keep them in step with the app.

## Done means

The smallest relevant check ran and passed, the feature's note in `docs/` still describes the code, and the report gives the scenario, the command and the observed result, with anything that failed or was not run.
