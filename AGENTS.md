# The Pearl, Qatar

This is the development tree for the native Mac driving simulator, published at https://github.com/magrathean-uk/qatar-pearl-astra6.3. Since 16 December 2026 the full development history and the public snapshot are one repository on main. Paid work needs G's approval.

## Before changing the world

Read the relevant decision in `docs/DECISIONS.md` and the section of `docs/CONTRACT.md` for the affected layer. Check the declarations in `src/Pearl.hpp` before changing a shared type. The engine uses C++20, metres and radians. East is positive X, up is positive Y and south is positive Z.

For a driving fault, record the start position, input and expected motion. Use a deterministic case in `tests/` before judging the rendering. For a visual fault, hold the camera, route, time and weather constant for comparison.

## Check the change

Run these from the repository root. Choose the smallest check that tests the behaviour.

- For motion, run `bash tests/check-motion.sh`. It creates a disposable executable and tests a synthetic city.
- For Mac build scripts, run `bash -n tools/build.sh` and `bash -n tools/native-test.sh` separately.
- For a local app build, first confirm Xcode can find Metal and the three lighting files below are present. Set `PEARL_OUT` to a fresh build directory outside this repository and run `bash tools/build.sh`. The script signs the app locally. A successful build establishes neither frame quality nor driving behaviour.

The renderer expects `assets/ambient/groundlight.pgl`, `assets/ambient/recess.pao` and `assets/sky/probes.prb`. They are local build inputs here. Recover them from the matching public snapshot when missing. Never start a remote bake as a routine build step.

Keep the native engine and Metal renderer. Preserve source attribution and the approved Qanat driver reference. Report the scenario, command and observed result. Leave release and sharing to a separate decision.
