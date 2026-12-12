# The Pearl | Decisions
D1 | 2026-12-12 14:19 GMT | Build the actual driveable world of The Pearl, targeting the supplied Sutro Baths film and Forza Horizon 4.
D2 | 2026-12-12 14:21 GMT | User specified C++ and a light workload on the Mac. Direct Metal on macOS, portable geometry and physics. No game editor or Blender.
D3 | 2026-12-12 14:22 GMT | docs/ref/Qanat-driver-mock.png | G: "Yes, build from this mock" | No HUD, top of dashboard. Lead may proceed without further supervision.
D4 | 2026-12-12 14:23 GMT | Original 3D geometry, OpenStreetMap geography via Geofabrik GCC 2026-12-11, nine full driving and walking references on external storage. Prioritise the measured streets, water, skyline and local character. No video backgrounds.
D5 | 2026-12-12 14:42 GMT | Adopt Street 201 for Qanat using the crossing and canal sequence. Use all nine sites in assets/spawns.txt. Keep survey widths named separately from simulation widths.
D6 | 2026-12-12 14:42 GMT | Do offline light baking under Linux. Slurm on Isambard when slots are available, Hostman otherwise. Keep the real-time Metal engine on the driving Mac.
D7 | 2026-12-12 15:01 GMT | Split collision edges along the road and reserve usable parking aisles. Key 1 now reaches 331.9 m in 60 s and crosses the canal without impact. Thirteen cars in the matching bays. Prevent selecting dead ends for the optional hands-free drive.
D8 | 15:11 GMT | Right-side displacement at a 30 degree roll should be -0.5 m. Hostman test check-metal.sh was red at +0.5 m before changes. Check in order the shared basis sign, pose-to-car conversion, and camera local transformation. A rig with identity yaw, pitch and scale isolates the first. Motion and Geo use positive clockwise roll as seen by the driver.
