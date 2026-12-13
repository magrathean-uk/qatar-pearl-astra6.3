# The Pearl, Qatar · Marsa

The independently reviewed Mac build uses source revision `eeef259`. The app runs locally on Apple Silicon with Metal. The map, artwork, sounds and baked lighting ship together. The ZIP contains the same app, verified after unpacking. No server, sign-in, headset or streaming connection is needed for driving.

## Take the wheel

Press **W** to pull away. **A** and **D** steer, **S** brakes. The first view is Street 201 in Qanat Quartier. **T** starts the canal drive. **J** starts the 598 m approach from Street 110 to the St Regis porte-cochère on Marsa Arabia. **I** takes the eastern route. **N** switches to night. **C** changes view. Any driving input takes over. **⌘ /** opens the district map with the rest of the controls.

The accompanying **Street 110 to St Regis** film is a continuous 120-second run in the simulator from the driver's seat. It follows the vehicle through traffic over the bridge and round the falcon court. The underlying motion runs at 120 Hz. The saved movie has 3,600 H.264 frames at 3840 × 2160 and 30 fps, with 48 kHz stereo AAC. Automated checks found no black interval of 67 ms or longer and no freeze over 450 ms. Its integrated loudness was −21.2 LUFS with a true peak of −10.0 dBFS.

## Measured on the M3 Pro

Each measurement covers the same 504 offscreen Qanat frames. Average throughput uses total wall time. The CPU column gives median submission time for each frame. GPU timings are medians and 95th percentiles. The app normally requests 60 Hz and the window's scale depends on the display.

| Image | Light | Frames/s | CPU ms | GPU ms | GPU p95 ms |
| --- | --- | ---: | ---: | ---: | ---: |
| 2560 × 1440 | Daylight | 81.4 | 1.29 | 10.21 | 11.60 |
| 2560 × 1440 | Night | 98.9 | 1.42 | 7.96 | 9.12 |
| 3840 × 2160 | Daylight | 50.3 | 1.39 | 17.75 | 18.98 |
| 3840 × 2160 | Night | 59.8 | 1.40 | 14.75 | 15.92 |

The runtime reported 6,487 meshes, 256,397 instances and 6,753,815 stored vertices. Geometry varies with distance and visibility. The largest of these four benchmark resident sets was 1.88 GB. Hostman generated an 83.5 million texel ground field, 20,348,928 reflection samples and 2,137,934 recess probes at 160 rays each. The drive on the Mac uses those lighting files offline.

## Checks and limits

* The distributed app launched through macOS with the night arrival set to 108 seconds. The resulting 1600 × 900 image matched the assembly capture exactly. The test wrote to the internal workspace. A first attempt to save directly to the removable drive stalled on opening that file and was stopped.
* All 24 native fixture scripts passed. These include simulated window input, lighting, temporal resolve and capture. The two native build lanes also passed. All 296 images from the day, night, district and hotel capture lists rendered with zero reported player impacts.
* A separate Hostman run of the frozen source drove the ten district starts 40 times in total, with different traffic and routing settings. It covered 207.45 km in ten simulated hours with zero player impacts. The longest stop was 16.8 seconds. The hotel traffic suite is described separately in [ArrivalDrive](ArrivalDrive.md).
* The city is an interpretation at the scale of the map. Some shops and residential facades, street furniture, parked cars, distant roads and private spaces are estimated. Handling and traffic are modelled for a relaxed drive. Image comparisons do not establish visual parity with a commercial game.
* A segmentation comparison used seven matched Qanat cameras and nine on the Abraj approach. Median agreement on static pixels was 77.6%. Median road intersection over union was 86.1%, buildings 63.2%, vegetation 32.9% and pavements 21.8%. These are semantic layout measures. They do not score driving feel or photographic realism.

The release review found no blocking issue. The separate controls page now lists **J** and **N**. Automated Cocoa input coverage for those two keys, a combined native fixture command and graceful fallback if a night pipeline cannot be created remain on the follow-up list. A basic source build without the optional baker uses neutral recess lighting.
