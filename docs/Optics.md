# Daylight optics

The interactive view and continuous film use the same Metal finish in `Renderer::draw`. The effect is on by default. Set these environment variables before creating the renderer. The two component controls accept numbers from 0 to 2, default to 1 and can be combined.

| Setting | Result |
| --- | --- |
| `PEARL_OPTICS=0` | Original output pass. Skips the optics pipelines and light targets. |
| `PEARL_OPTICS_LIGHT=0` | Shutter alone. No light targets or diffusion passes. |
| `PEARL_OPTICS_SHUTTER=0` | Local light spill alone. |
| `PEARL_OPTICS_LIGHT=0.7 PEARL_OPTICS_SHUTTER=0.8` | Reduce light gain by 30% and exposure duration by 20%, subject to the caps below. |

For an island comparison, keep the route, sun, frame rate, TAA and output size fixed. Use the launch and canal view to check plaster, reflective highlights and sky edges. Use a continuous sequence through the head turn and left bend to judge shutter motion. An independent still resets the view and repeats its timestamp for warm-up, so it always has zero shutter motion.

## Highlights

After reflections, `develop` extracts a bounded luminance response from linear scene light before the film curve. Diffuse surfaces have a higher knee than static reflectors. Sky has its own soft shoulder. The otherwise unused alpha of the developed image carries this scalar. The temporal resolve reads only the original RGB.

The surface buffer's two-bit alpha uses 0 for protected geometry and 1/3 for static reflectors when light collection is active. Both retain the existing temporal rejection below 0.5. The car, moving objects, mirror images and close foreground cannot emit light into the filter. Reflectors can supply highlights while retaining their original sharp image.

Four bilinear samples reduce each 4×4 footprint with a small peak contribution on the first reduction. A weighted filter at quarter and sixteenth dimensions gives the short and broad scales. Four private R16Float targets together cost about 0.93 MiB at 2560×1440 and 2.10 MiB at 3840×2160. The output pass adds a slightly warm core and neutral skirt where a darker neighbour can receive light. Deep black and bright detail have little or no response. No scene-wide exposure, grading or new noise is applied.

## Shutter

The shader reconstructs the static sightline from current reverse depth and expresses it in the previous view. It subtracts each view's subpixel jitter before measuring motion. Translation scales with inverse eye depth and vanishes at sky depth. Rotation still moves the skyline. The symmetric exposure is 1/220 second by default, limited to half a frame interval. The radius scales with image height and is capped at 4.7 pixels. The last sample is within four pixels of the centre.

The current resolved image supplies all colour. The existing edge filter supplies a sharp centre, weighted more strongly towards the middle of the windscreen. Two symmetric pairs sample the motion direction. Short spans collapse to a single pair. Every bilinear footprint must agree in depth and class on both sides. The response fades between 1.2% and 3.8% relative depth error and stops at the image boundary. Thin geometry or a steep depth gradient can therefore stay sharp. The filter deliberately leaves surfaces with unreliable motion, including dynamic traffic and reflective materials, unchanged.

The normal path reads the signed depth produced by this frame's temporal resolve. With `PEARL_TAA=0` or missing temporal targets, a specialised shader checks depth and the surface class directly. Neither path writes optical results into history. The first draw, upload, explicit reset, resize, camera cut, stationary view, repeated or reversed time, gaps over 100 ms and implausible camera speeds suppress shutter motion. Missing light resources skip diffusion. Missing finish pipelines fall back to the original edge filter.

## Native checks

Run the scoped chart on a Mac with Metal and a routed build directory.

```sh
hostload run --pool xcode --wait 180 --strict -- bash tests/native-optics.sh
```

The script prints the directory containing `off.png` and `on.png`. It compares a 1280×720 chart with the same renderer settings, then measures short interleaved runs of simulated forward motion and panning at 1440p and 4K. `PEARL_OPTICS_QUICK=1` skips timings. Set `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1` for a validation run. Optionally point `PEARL_OPTICS_REFERENCE` at a directory containing only the earlier `Pearl.metallib`. This checks master-off parity and deliberately exercises the missing-shader fallback, which logs a missing `finishOptics` message.

The companion fixtures are `tests/native-temporal.sh` and `tests/native-rearview.sh`. These checks exercise Metal on synthetic geometry. Island renders and film timing remain separate integration checks.

### M3 Pro observations

On 12 December 2026, the master-off image matched the original shader byte for byte. The combined effect left the active mirror, wheel, dashboard, bonnet and moving test target unchanged. The small lamp lifted neighbouring pixels by 4.91 levels on average out of 255, the chrome glint by 4.83 and the sky edge by 2.93. The white wall interior and distant shadow had zero peak difference. With TAA, translation changed the near pattern by 15.83 levels and the far pattern by zero. A pan changed them by 17.58 and 16.76. The depth step stayed sharp while the same edge on a continuous plane softened.

The table gives additional GPU milliseconds per frame. Each sample spans the first GPU start through the last GPU end for three queued frames, divided by three. It compares identical poses with optics on and off. Each row uses nine pairs with alternating submission order after three warm-up pairs.

| Motion | Resolution | Paired median | Middle 50% of paired differences |
| --- | --- | ---: | ---: |
| Drive | 2560×1440 | 0.298 | −0.051 to 0.512 |
| Pan | 2560×1440 | 0.355 | 0.177 to 0.651 |
| Drive | 3840×2160 | 0.251 | 0.047 to 1.095 |
| Pan | 3840×2160 | 0.843 | 0.749 to 1.124 |

These are short shared-machine samples. The negative lower quartile reflects timing noise. Earlier single-frame waits gave considerably wider variation, including a 2.43 ms paired median for a 1440p pan. Check both interactive and serial film cost on the integrated island.

## Technique references

The brief drew on `finish/render.cpp` and `skyline/shutter.h` in [Twelve Steps from the Sea](https://github.com/petergpt/cpp-3d-styles/tree/main/films/twelve-steps-from-the-sea). This implementation uses Pearl's own projection, lighting, motion classes and Metal passes. No source code or assets from that film are included.
