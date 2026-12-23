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
- The source fingerprint (SHA-256 over `src/`, `assets/`, `tools/build.sh`) is taken at the start and again at the end; a change in between fails the run.

## One app build (PEARL_OUT)

Fixtures that read `PEARL_OUT` (today `native-driverinput.sh`) share one `tools/build.sh` output.

- No `PEARL_OUT`: the runner builds once into its run directory, refuses if sources changed during the build, and stamps `pearl-source.sha256` in the output.
- Supplied `PEARL_OUT` (a staged build): `tools/native-fixtures.sh --verify-build DIR` must pass first. It requires the executable, `Pearl.metallib`, `pearl.map`, `recess.pao` and an object for every `src/*.cpp` and `src/*.mm`. A stamped build must match the current fingerprint exactly. An unstamped build must have every artefact newer than every file in `src/` and `tools/build.sh` (fails safe: rebuild or unset `PEARL_OUT`). In both cases the bundle resources must equal the tracked files in `assets/` byte for byte, without the `.gz` files, which the app does not carry. `groundlight.pgl` and `probes.prb` must be there and match their unpacked `.gz` files. Any other file fails the check, except `Pearl.metallib`. A checkout without Git has no tracked list, so there every file in `assets/` counts. A new asset reaches the app only after `git add`.
- `tests/native-driverinput.sh` run alone applies the same check to a supplied `PEARL_OUT`. Its own cached build is reused only while the content fingerprint (except `src/App.mm`, which the test compiles itself) is unchanged; file times no longer decide.

## Driver input (J and N)

`tests/native-driverinput.mm` sends real `NSEvent` key events through `PearlView keyDown`, as for H and L, and reads Engine state:

- J (kVK 38): Command-J ignored; first press starts the St Regis route on Street 110 (about -1134.6, -93.1) with the glance on, held repeat ignored at the start and mid-drive, the route drives itself, a second J restarts at the identical pose.
- Transfer to manual: W between ticks ends J in place (no reset), the next tick drives on manual throttle with the glance off; a brief S tap also takes over in place; J after manual restarts the route.
- Selection: P during J stops hands-free in place; P, T and I each replace J and J replaces each of them; Delete ends J at the default start and clears the glance.
- N (kVK 45): Command-N ignored; one toggle per fresh press (repeat ignored), the drive, pose, haze, sun slot, camera and mute stay as they were, night persists while J drives and across a J restart; a second N restores day and keeps the L sun; L after N selects daylight.
- The block ends parked at the default start with haze, sun slot, camera and mute as found, so later checks are unaffected.
