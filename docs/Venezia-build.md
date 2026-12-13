# The Pearl, Qatar · Venezia

Apple Silicon Mac · 13 December 2026

Start **The-Pearl-Venezia.app**. The view opens inside the Land Cruiser at Street 201. Press **V** for the canal bridge on Corso Venezia or **G** for Pearl Boulevard from the Porto Arabia entrance. Both follow real streets. The car chooses its way through live simulated traffic, so timings can vary.

| Action | Keys |
| --- | --- |
| Drive manually | **W** accelerates, **A** and **D** steer, **S** brakes |
| Take over during a guided drive | Steer, accelerate or brake |
| Reverse from a stop | Hold **R** and **W** |
| Look around | Drag, then right-click to centre |
| Cockpit, chase and bonnet views | **C** |
| Night, haze and blue sky | **N**, **H** and **B** |
| Change daylight | **L** |
| Qanat canal, Isola Dana and St Regis arrival | **T**, **I** and **J** |
| Districts and approach | **1** through **9** and **0** |
| Map and controls | **Command + /** |

The 98 MiB ZIP unpacks to the same 375 MiB application. The map, meshes, lighting, sounds and guide are local. The driving view has no HUD. The 60-second film Corso Venezia shows an earlier capture of this route and surrounding districts.

## What changed

Corso Venezia now has its own bridge and approach, lion gate, façades, canal railings and shopfronts. The two extra starts put the car into traffic at a measured position and heading. The queue changes address blocked turns, nose-to-nose encounters at splits and vehicles giving way across an exit. A stuck car can now back away with the line behind it if each has room.

The map combines 11 December OpenStreetMap data with fitted geometry and street-level observations. Façades, landscape, people and traffic are partly reconstructed. Some private drives, heights and distant blocks are approximate. In this cut the eastern Giardino skyline still includes a spurious tower. The eastern garden and Giardino revisions are being prepared separately. The guided car can still brake early for a car following another through a bend. The quality target remains open.

## Performance on the M3 Pro

An offscreen run followed the first 420 frames on Corso Venezia at each setting, advancing the simulation by two 120 Hz steps per frame after the first. Rendering waits for Metal at each frame. Throughput is frame count divided by measured elapsed time inside the loop. Interactive speed varies with the scene, display and thermal state.

| Resolution | Light | Throughput | CPU submission median | GPU median | GPU 95th percentile |
| --- | --- | ---: | ---: | ---: | ---: |
| 2560 × 1440 | Day | 44.4 fps | 2.03 ms | 19.04 ms | 21.27 ms |
| 2560 × 1440 | Night | 53.0 fps | 1.83 ms | 16.06 ms | 18.01 ms |
| 3840 × 2160 | Day | 28.1 fps | 1.95 ms | 32.71 ms | 35.53 ms |
| 3840 × 2160 | Night | 31.4 fps | 1.88 ms | 28.86 ms | 31.16 ms |

The GPU takes most of the frame time. Peak resident memory across the four runs was 1.66 GiB. A good starting point for this Mac is 1440p.

## Verification

Build `0c4eb45` passed 217 portable Linux checks with no compiler warnings and 37 native Mac checks. A separate review found no high-severity issues. Two sets of 24 automated 31-minute drives covered 336.083 km on Linux and 335.239 km on Apple Silicon. The telemetry recorded no collisions, no fixture contacts and no time off the road in those runs. The longest slow interval was 45.2 seconds. Two Mac runs paused this long before moving on. The logs show the stop but do not establish its cause. These measurements cover specific routes and traffic seeds.

The final bundle produced 132 test images across daylight, night and the hotel arrival. Launch Services opened the ad hoc signed local app and captured the 108-second hotel approach. The image matched the staging build pixel for pixel. The ZIP was unpacked, compared file by file and its signature checked again. The standalone driving guide is identical to the PDF in the app.
