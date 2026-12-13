# Dry road aggregate

Qanat Q_0870 and Q_0882 show small broken highlights close to the camera. At the crossing, the broad patches and wheel tracks carry most of the texture. In the matched rc23mac streetEye25 h_0882 render those patches remain visible but the foreground looks smoother. Boulevard Roll Q_8022 shows a stronger granular band immediately ahead of the car, especially towards the white edge line. These views informed the scale and fade. The chip dimensions are design estimates.

The recent Night Shift short *Right of Way* by Peter inspired two ideas, grading the stone and retaining slopes through filtering. I read [chips.hpp at 839fc738](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film10/pass/water/chips.hpp) as a reference. The implementation here uses a new construction with clipped planar stamps, analytic gradients and a single Metal sample. No source or assets were imported.

## Field and cost

At texture setup, `seedAggregate` runs once beside `seedNoise`. It writes a 1.25 m square private linear RGBA8 tile, 1024² texels with 11 mip levels including level zero, about 5.33 MiB before alignment. Each grade scatters tilted, rotated chips with four pairs of bevel planes. The highest surface at each texel wins over the binder. Nominal pitches are 12.5 and 5 mm. Long widths before clipping are 8 to 15.25 mm and 3.2 to 6.1 mm. Every stamp fits inside one pitch of its centre, so only the surrounding nine cells per grade enter the startup calculation.

RG store signed downhill slopes biased by 0.5, B stores height in units of 1.28 mm and A stores mineral exposure. Hardware mipmaps average those four quantities linearly. Exposed faces vary the existing sun response through roughness, bounded below by 0.641 to stay above the Marsa polished lip threshold. There is no extra light source or wet lobe.

The main material pass uses texture slot 7 and one trilinear sample with up to 4× anisotropy. Two shallow world-space waves break up repeats. Their derivatives transform both pixel axes for filtering and bring slopes back to world space. The camera origin is reduced by whole tiles before adding eye-relative position. The detail fades over 7 to 19 mm in square-root pixel area, 24 to 68 mm in combined axis length and 7 to 14 m in eye distance. Any completed fade skips the read. No extra draws, runtime neighbourhood search, parallax or per-frame upload.

## Scope and comparison

Only front-facing, upward static `Asphalt` in daylight with the cool `asphaltTint` ratios and four-metre road UVs qualifies. This deliberately excludes alternate UVs, differently tinted hardscape, Medina inlays, Alhambra fans, Marsa paving, and iron covers tagged as `Metal`. If the road tint or UV convention changes, revisit this gate. The field modulates the existing base, mapped normal and roughness after Poly Haven sampling. The grain, crack cavity, patches, repairs and wear remain in place. Cabin reflections and secondary passes are unchanged.

Compile Pearl.metal normally for the default, or with `-DPEARL_AGGREGATE=0` for the baseline using the same renderer. The latter omits the kernel, slot and call. The renderer falls back to its 1×1 placeholder on absent kernel, pipeline or texture. The shader skips null or placeholder textures. Night bypasses the effect before sampling.

## Checks

`bash tests/check-aggregate.sh` runs the shared C++20 arithmetic on Linux in both configurations. In the quantised base tile, 42.7% of texels showed coarse stone and 28.4% showed fines. Mean linear tone change was +0.011%. Box averages at 3×8, 6×20 and 32×32 texels gave 5.53%, 3.24% and 1.21% tone standard deviation before the distance fade. Correlation at one tile displacement over the Street 201 sample was +0.0032 east and +0.0013 south. These are CPU field measurements.

For integration, compare moving driver and foot views of the Qanat approach and Boulevard in both builds. Check the lower third for crawling highlights and the fade into the crossing. Compare identical night frames byte for byte, then time the main material pass. GPU images and timings remain with the lead.
