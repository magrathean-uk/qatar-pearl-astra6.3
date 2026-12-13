# The Pearl, Qatar · Venezia 2

Apple silicon Mac · 13 December 2026

Open **The-Pearl-Venezia-2.app**. It starts on Street 201 in Qanat Quartier. Older copies still have their original controls.

| What you want to do | What to press |
| --- | --- |
| Reverse from rest | Hold **S** or **↓** alone |
| Reverse while travelling forwards | Keep **S** or **↓** held. The Cruiser brakes to a stop, waits about a second and then backs up |
| Brake without changing direction | Release **S** or **↓** when stopped. Hold **Space** to stay put |
| Drive forwards again | Hold **W** or **↑**. The Cruiser brakes before pulling away |
| Park after reversing | Release the pedals |
| Creep backwards | Hold **R** from rest. Press **W** as well to accelerate |
| Use assisted driving | **P**. A moving reverse is braked before the car pulls forwards |
| Look behind | Drag to look around, right-click to centre. **C** cycles three cameras |
| Select a drive | **T** Qanat, **I** Isola Dana, **J** St Regis, **V** Corso Venezia, **G** Porto gateway |
| Open the map | **⌘ /** |

## What changed

Previously, S and the down arrow only held the brake. In a fresh launch each travelled zero metres in 1.5 seconds. The same keys now back the Cruiser up 5.60 metres in that time. The old R and accelerator combination is still available. The short driving film uses the new keyboard path and an earlier build of the assisted driving handover.

## Driving checks

The Mac test delivered key-down and key-up events to the simulator in an AppKit window. The 17 drives included braking from speed and all ten district starts. At 120 simulation steps per second the two moving tests stopped on step 227 and moved backwards on step 348, 1.01 seconds later. All ten starts selected reverse, travelled 5.60 to 5.97 metres backwards in the first 1.5 seconds, then drove forwards. The 8,280 samples recorded no impacts or time off the road. The accompanying CSV reports distances along the initial heading. A negative distance means reverse travel.

When P took over at about 3 m/s backwards, the brake command was immediate. The Cruiser came to rest in 0.68 to 0.69 seconds and travelled 1.06 to 1.07 metres backwards before stopping. It then drove about 16 metres forwards in three seconds without further input.

Five focused Linux checks passed on Hostman. Native camera and input fixtures ran on the Mac. The signed app’s night capture at St Regis matched the previous Venezia frame byte for byte. The ZIP unpacks to an identical app. This patch keeps the scenery and traffic of Venezia. The larger scenery release has its own tests.

## Remaining limits in this version

Use one input device at a time. Pressing S while holding a controller brake can override that trigger. Select R or controller B from a stop, as a tap while moving can engage the parking hold on release. On the steep section of the St Regis ramp, the old brake model can let the car roll slowly enough to delay or prevent the change of direction. These cases are being addressed in the next build. The keyboard trials ran through AppKit. No physical gamepad was used.
