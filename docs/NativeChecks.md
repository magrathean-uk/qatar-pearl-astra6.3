# Native checks (Mac)

The Mac lane has two entry points. Both need `CLEAN_DEV_BUILDS`; every build output and log stays under it.

| Command | What it runs | When |
| --- | --- | --- |
| `bash tools/native-test.sh` | App.mm syntax, `bash -n` of every native script, the audio generator check, `tests/native-capture.sh` | quick lane, unchanged default |
| `bash tools/native-test.sh --all` | the quick checks, then every `tests/native-*.sh` through `tools/native-fixtures.sh` | release gate |
| `bash tools/native-fixtures.sh night driverinput` | only the named fixtures (`native-<name>.sh`) | focused reruns |

## Release gate (`--all`)

- The scripts run directly and do not queue. Do not run two gates at once: they share the GPU and some output folders, so both the timings and the results would be unreliable.
- The fixture set is `tests/native-*.sh` at run time: new fixtures join automatically; an empty set fails.
- Every fixture runs even after a failure. Each prints `PASS name (s)` or `FAIL name exit N (s) log PATH` with the log tail; the summary names every failure and the run exits 1.
- Each fixture may take `PEARL_FIXTURE_LIMIT` seconds, 600 by default. One that takes longer is stopped and reported as `FAIL name timed out`.
- A fixture that leaves out a check prints a line that starts with `SKIPPED`, for example when `ffprobe` is not installed. The runner repeats these lines and counts them in the summary. A run with skipped checks is not a full pass.
- `RECESS_VALIDATION` is cleared so Metal validation stays on.
- Everything the fixtures write goes into the run folder, `pearl-native-fixtures.*`. When all of them passed, the runner deletes their folders and its app build and keeps the logs. After a failure it keeps everything and prints the path. `PEARL_FIXTURE_KEEP=1` keeps the pictures of a good run too. A fixture script that is started on its own keeps its folder.
- The source fingerprint (SHA-256 over `src/`, `assets/`, `tools/build.sh`, `tools/normals.mm`) is taken at the start and again at the end; a change in between fails the run.

## Building the app

`tools/build.sh` compiles only what changed since the last build in the same `PEARL_OUT`. Beside each object is a list with the SHA-256 of the object, its source and every header in the compiler's dependency file. An object is used again only if all of them are unchanged. Different flags, another macOS target, compiler, SDK or macOS version, and an added or removed header start from nothing, and so does `PEARL_FULL=1`. The shader library is made again after a change to the shader or any header. `PEARL_JOBS` sets how many compilers run at once, two by default. A release build uses a new folder or `PEARL_FULL=1`. The runner below always builds into a new folder. Test builds are always signed for local use, even when the two names for a notarised release ([how](build-and-capture.md#sign-and-notarise-a-release)) are set.

Seven normal maps are 16-bit PNG files, but the renderer keeps 8 bits per channel. The build puts 8-bit copies of them into the app; the files in `assets/textures/` stay as they are. `tools/normals.mm` writes a copy with the renderer's own `readTile` and accepts it only if `readTile` gives the same bytes for the copy as for the original. Otherwise the original goes into the app and the build says so.

## One app build (PEARL_OUT)

Fixtures that read `PEARL_OUT` (`native-driverinput.sh`, `native-rearview-city.sh`, `native-recessfile.sh`) share one `tools/build.sh` output.

- No `PEARL_OUT`: the runner builds once into its run directory, and refuses if sources changed during the build. `tools/build.sh` stamps a complete build with the fingerprint in `pearl-source.sha256`.
- Supplied `PEARL_OUT` (a staged build): `tools/native-fixtures.sh --verify-build DIR` must pass first. It requires the executable, `Pearl.metallib`, `pearl.map`, `recess.pao` and an object for every `src/*.cpp` and `src/*.mm`. A stamped build must match the current fingerprint exactly. An unstamped build must have every artefact newer than every file in `src/`, `tools/build.sh` and `tools/normals.mm` (fails safe: rebuild or unset `PEARL_OUT`). In both cases the bundle resources must equal the tracked files in `assets/` byte for byte, without the `.gz` files, which the app does not carry. For a 16-bit normal map the 8-bit copy counts as well, if the build's own `obj/normals` finds that both give the renderer the same bytes. `groundlight.pgl` and `probes.prb` must be there and match their unpacked `.gz` files. Any other file fails the check, except `Pearl.metallib`. A checkout without Git has no tracked list, so there every file in `assets/` counts. A new asset reaches the app only after `git add`.
- `tests/native-driverinput.sh` run alone applies the same check to a supplied `PEARL_OUT`. Its own cached build is reused only while the content fingerprint (except `src/App.mm`, which the test compiles itself) is unchanged; file times no longer decide.

## Driver input (J and N)

`tests/native-driverinput.mm` sends real `NSEvent` key events through `PearlView keyDown`, as for H and L, and reads Engine state:

- J (kVK 38): Command-J ignored; first press starts the St Regis route on Street 110 (about -1134.6, -93.1) with the glance on, held repeat ignored at the start and mid-drive, the route drives itself, a second J restarts at the identical pose.
- Transfer to manual: W between ticks ends J in place (no reset), the next tick drives on manual throttle with the glance off; a brief S tap also takes over in place; Shift-J after manual restarts the route.
- Selection: P during J stops hands-free in place; P, T and I each replace J and J replaces each of them; Shift-Delete ends J at the default start and clears the glance.
- N (kVK 45): Command-N ignored; one toggle per fresh press (repeat ignored), the drive, pose, haze, sun slot, camera and mute stay as they were, night persists while J drives and across a J restart; a second N restores day and keeps the L sun; L after N selects daylight.
- The block ends parked at the default start with haze, sun slot, camera and mute as found, so later checks are unaffected.
