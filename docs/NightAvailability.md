# Night availability on Metal

The renderer tries to create `nightOcclusion`, the `driveBlockers` compute pipeline and the private `beamStops` buffer once at initialisation. If any fails, the renderer logs the failed item and selects daylight for its lifetime. The next renderer initialisation retries setup.

Both `--night` and **N** can still set `Frame.night`. The renderer leaves the request untouched. It uses daylight for the main view, cabin mirrors and waterfront, keeps the supplied sun and haze, renders the solar cascades and selects daylight probes and occlusion. Unavailable night requests leave daylight temporal history intact. With all three resources present, switching still resets colour, jitter and shutter history.

## Shared bindings

The `lighting`, `rearMaterial` and `waterfront` fragments declare the same buffers in both modes. Daylight skips the night reads. When night setup failed, each draw still binds valid data.

| Fragment slots | Daylight fallback |
| --- | --- |
| 3–6 | The existing 32-byte empty [street light](NightLights.md) record in each slot. Skip scene light collection. |
| 7 | A zeroed 1,376-byte [driving light](DriveBeams.md) block, even if the caller supplied cars. |
| 8 | A full 2,688-byte zero visibility profile via `setFragmentBytes`. No second buffer allocation or compute dispatch is needed. |

The shader library, empty street light record, shared pipelines and daylight resources remain required. A failed normal night compute encoder still fails the draw. This fallback only handles the three setup failures above.

## Focused check

Run `bash tests/native-nightfallback.sh` on a Mac with Metal. It takes a small xcode slot under hostload unless one is already held. The fixture compiles the production Metal library and a private Objective-C++ test build under `$CLEAN_DEV_BUILDS`. No app, map or textures are needed.

A test device returns nil at each selected creation call. The command queue, draw device and shared 320 × 180 target are real. Metal API validation runs throughout. The test checks the pre-upload sky and six frames of repeated mode requests against an uninterrupted daylight sequence, byte for byte. The scene includes a reflected quay, a tagged cabin mirror, a street lamp and a moving light source. The healthy control checks the visible rear wall, night contrast, dipped beam and return to day. A second buffer failure covers FXAA and plain chrome. Rejection of daylight occlusion or the empty shared record must still fail initialisation. The script also checks one fallback warning per affected renderer.
