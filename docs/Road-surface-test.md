# A dry road seen from a moving car

**Keep the two grades of stone.** The M3 Pro rendered the 4K Pearl Boulevard drive at 41.3 fps with a separate shader for nearby asphalt. The earlier version of the same effect ran at 27.0 fps. These are offscreen timings on the Venezia streets, with traffic and baked lighting. The next release has more buildings and planting.

On the road, the visible change is subtle. There is broken light off small stones beneath the windscreen. It dies away well before the next crossing. A 1024 × 1024 texture stores the slopes, height and exposed mineral on a 1.25 metre tile. The two pitches are 5 and 12.5 mm. With mipmaps the tile costs about 5.33 MiB before alignment. The sizes are estimates from video.

[Right of Way](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film10/pass/water/chips.hpp#L9-L12) suggested the two stone sizes and the [slope filtering](https://github.com/petergpt/cpp-3d-styles/blob/839fc738a85513fc7bd14fb36076029e3d6ac89f/films/night-shift/film10/pass/water/chips.hpp#L124-L144). The simulator builds its own dry surface at start-up. The road detail now runs only in selected daylight draws with nearby static asphalt. This keeps the ordinary material shader simpler on the rest of the scene, including at night.

## Same streets and traffic, two ways to draw the stones

| Drive | Resolution | Median GPU time, ms | 95th percentile, ms | Throughput, fps |
| --- | --- | ---: | ---: | ---: |
| Pearl Boulevard, day | 3840 × 2160 | 33.20 → 20.87 | 36.58 → 22.11 | 26.95 → 41.33 |
| Pearl Boulevard, day | 2560 × 1440 | 18.38 → 12.23 | 22.55 → 13.55 | 45.87 → 62.34 |
| Corso Venezia, day | 2560 × 1440 | 21.82 → 12.99 | 23.82 → 13.91 | 39.58 → 62.05 |
| Corso Venezia, night | 2560 × 1440 | 19.12 → 9.81 | 21.25 → 10.73 | 43.69 → 79.17 |

I used the same executable components and baked data for the Venezia scene. I relinked the renderer and replaced its Metal library at each step. The comparison uses 9102ac6 and 5d8e6af. Across twelve matching 1920 × 1080 views, the largest root mean square difference was 0.307 on an 8-bit RGB scale. At most 98 pixels in one image changed by over 25 levels in any channel.

## Separate check against the playable Venezia release

| Drive | Resolution | Median GPU time, ms | 95th percentile, ms | Throughput, fps |
| --- | --- | ---: | ---: | ---: |
| Pearl Boulevard, day | 3840 × 2160 | 30.98 → 20.88 | 34.12 → 22.09 | 24.98 → 40.35 |
| Pearl Boulevard, day | 2560 × 1440 | 17.14 → 12.19 | 20.60 → 13.49 | 48.33 → 63.72 |
| Corso Venezia, day | 2560 × 1440 | 20.21 → 13.00 | 22.04 → 13.93 | 41.14 → 61.27 |
| Corso Venezia, night | 2560 × 1440 | 17.73 → 9.80 | 19.89 → 10.67 | 37.26 → 77.40 |

The left column in each pair now uses the released Venezia renderer at 0c4eb45. This second comparison includes other changes such as marking wear and sunlight. One of its two original 4K runs had 29.25 ms at the 95th percentile for CPU submission. The original runs lasted 10.70 and 14.12 seconds. The updated runs lasted 7.56 and 7.81 seconds. GPU times were more consistent.

## What the numbers mean

Each row used four passes in A, B, B, A order on 13 December 2026. Each pass starts nine seconds into the drive and times 310 frames, advancing simulation at 60 Hz. The numbers average the two GPU percentiles separately. Throughput is 620 divided by total timed seconds for each pair, including the wait for each frame. Interactive performance also depends on display pacing, traffic and other work on the Mac. [All 32 measurements](Road-surface-runs.csv) include CPU times and the driven distances.

For the 4K run I used `--gateway --blue-sky --size 3840 2160 --time 9 --benchmark 310 --fps 60`. Both versions covered 100.157 metres with zero hits each time.

## How it moves

A separate test disabled and enabled just the new grain for an eight-second 1080p camera run at 30 fps. I tracked the road between frames with optical flow and compared the resulting brightness changes in the lower centre of the view. Across 239 consecutive pairs, the median of the per-frame 95th percentiles stayed at 6 levels out of 255 in both versions. This sample covered 5,521,220 pixel comparisons, filtering for affected areas without extreme motion or light changes. The flat result rules out a large change in that measure on this run. It cannot rule out every distant glint or artefact.
