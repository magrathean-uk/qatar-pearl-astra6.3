# Gewan approach walls

The two retaining walls on way 1034237764 run from the [surveyed reflectors](RampSurvey.md) to the first rendered deck section. The wall on the driver’s right when continuing along Al Safliya is the landward one. Its exposed face measures 108.32 m around the bend. The seaward face measures 104.44 m.

## What the camera shows

I compared video 03 frames Q_12784, 12787, 12790, 12792, 12796 and 12800 with the rc16bmac gate17 views at 3196, 3199, 3200, 3202 and key 0 at 14 s. In the first view the yellow end plate is ahead of the first casting. Sky and the farther rail show between the bronze supports. At 12787 the first three broad panels run to the ground. The following panels sit over a lighter band with a shadow at each edge. At 12796 the short dark grooves below it change height on alternate stacks. By 12800 the pierced deck guard takes over.

The measured wall seats and the existing 320 mm coping govern the fit. Post spacing, course heights, profiles and tints are visual estimates. The [fork geometry](GewanFork.md), [terminal plates](ForkSigns.md) and deck fittings remain separate.

## Construction

`Roads.cpp` uses the existing entry-only `ramp` branch. It passes the original strip through the same quad checks into a temporary mesh for [wall contacts](RoadFaces.md). Only the kerb, walk and coping of that strip are uploaded. `GewanWalls.hpp` builds the sides in their place. The stone shades are local Stucco tints. Kerb and paving contact use the existing Stone and Pavers vertices. The tube and castings use Metal. No new scene API, material, texture or draw pass is required.

* Interpolate the two actual coping edges at each station, including the crossfall and the change of direction at the deck. The last rendered section comes before the mapped way end. Using the map endpoint would carry the guards into the bridge.
* Start the capped 110 mm tube 2.67 m beyond the reflector plane, clear of the 1.62 m steel returns. Each post has a flared shoe fitted to the grade. The near end has 161 mm of clear air under the tube between shoes. The last six metres rise into the centre of the existing deck rail.
* Cut the panel joints 17 mm into the faces. The main field falls 1.31 m from the coping at the first stepped bay and 0.95 m at the abutment. The lower reveal finishes below the existing 0.92 m deck cap. Return both recesses into the flush fascia at that seam.
* Step the block face back 52 mm beneath the string course. Keep bed joints level at 760 mm intervals, offset by 380 mm on alternate stacks. Each V has closed ends and sits between vertical mortar joints. The first three bays stay solid beside the crash cushions.

## Reproduction

On the Linux test lane run `bash tests/check-gewanwalls.sh`. It follows the two exported edges and casts rays through the indexed near meshes at 40 mm intervals. It checks for duplicate skins, bright panels, missed bronze sections, unseated posts and blocked openings. Cross-sections check the grooves and recesses. At the abutment it compares the two rail sections on the deck cap plane.

The adjacent checks are `check-splitter.sh`, `check-abraj.sh`, `check-forksigns.sh`, `check-roadfaces.sh`, `check-drivenwalls.sh` and `check-roads.sh`. The last one also checks the 98 MiB road budget. For native lighting review use the fixed [Abraj eye poses](AbrajRoad.md) at 3196 and 3199, then the cabin at 14 s.
