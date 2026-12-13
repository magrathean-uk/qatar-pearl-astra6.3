# The Street 110 palm crew

Press **J** in the driver's seat. At about 15.75 s look past the walker on the right towards the ladder under the fan palm on the left. The closest useful forward view of the work is around 19.55 s. At 20.25 s look slightly left for the hands and cable. The Land Cruiser draws alongside at 21.45 s. Traffic can change those times.

## Metal inspection

From the folder containing the integrated app, use the normal arrival camera first. The second pair isolates the composition at the calibrated [Q_5010 camera](MarsaPortal.md) and an estimated close eye for Q_5022. The last shot uses the existing night illumination.

```sh
pearl="./The Pearl Qatar.app/Contents/MacOS/Pearl"
out="$CLEAN_DEV_BUILDS/marsa-crew-shots"
mkdir -p "$out"
"$pearl" --arrival --time 15.75 --haze --sun -.68 .268 .69 --shot "$out/approach.png"
"$pearl" --arrival --time 19.55 --haze --sun -.68 .268 .69 --shot "$out/crossing.png"
"$pearl" --arrival --time 15.75 --eye -1033.552 1.32 -59.953 107.839 5.290 --vfov 25.471 --size 1280 720 --haze --sun -.68 .268 .69 --shot "$out/5010.png"
"$pearl" --arrival --time 19.30 --eye -1014.534 1.38 -53.318 108.36 3.86 --vfov 25.471 --size 1280 720 --haze --sun -.68 .268 .69 --shot "$out/close.png"
"$pearl" --arrival --time 19.55 --night --shot "$out/night.png"
```

## Placement

Q_4998 to Q_5022 show the workers in green with yellow vests and a third man in yellow, blue and khaki. The last few frames resolve the gloves, ladder channels, dark extension cord, cuttings, barrow and orange jug. Clothing, facial hair and gestures are interpretations of the stills. Coordinates below are metres in the [palm avenue](MarsaPalms.md) frame.

| Object | s | d | Support |
| --- | ---: | ---: | --- |
| Palm | −78.30 | +0.28 | Existing bent trunk |
| Ladder | −78.00 | +2.03 | Two rubber feet, top pad at y 5.57 |
| Gardener holding the rails | −77.94 | +2.29 | Staggered boots behind the feet |
| Gardener lifting the coil | −74.67 | +1.49 | Shifted 0.41 m towards the lane for the hedge and cable |
| Cone | −81.33 | +2.42 | Survey point on the flush hard shoulder |
| Cone on the original raised island | −83.22 | +2.42 | Paved end of the island |
| Barrow and cuttings | −76.54 | +10.42 | Outer lawn alongside the jug |
| Walker | −107.10 to −96.94 | +8.08 | Outer footway before the kerb turns |

StreetLife samples upward road faces once while building the scene. On the original road mesh the surveyed cone centre is on grass at y 0.245. It moves back 1.89 m to y 0.208 so the entire rubber base rests on pavers. On a flush paved shoulder it uses the survey point. The ladder and both workers take their ground heights from the same surface pass. A StreetLife-only preview without roads assumes the flush shoulder. The portable check covers both the supplied island and a synthetic 1.62 m shoulder. Rerun it against the integrated roads to verify the final surface.

The ladder's head follows the bend of the actual palm to s −78.43, d +0.294. The left glove braces a rail and the right slides along the other while the man looks up. The second man lifts four loops and feeds the free end through his glove. The walker alternates planted steps and turns in three pairs of steps. No geometry emits light. With no shift schedule the crew stays in place under the existing night lighting.

## Integration and checks

The private site requires the measured ring, both through roads and the original tree row. StreetLife builds it after the ordinary crowd and furniture and appends the animated parts through the existing frame call. There is no change to public interfaces, pedestrian queries, traffic, fixtures, cameras or paths. Clothing and heads reuse WalkingClothes and PersonHead. Only the small work site is instanced here.

`bash tests/check-marsacrew.sh` builds the portable check on Linux with four compilation jobs. It validates generated triangles, uses renderer transforms to measure the meshes, checks the Q_5010 view and samples 25 seconds of motion at 24 Hz at both detail levels. Removing the tree row removes the entire site without changing crowd counts. The three near actors submit 16,452 triangles in 41 parts. At 45 m the simpler meshes use 4,235 triangles in 40 parts. Actors drop out at 140 m. The ladder detail stops at 63 m, barrow at 82 m, cone at 155 m and ladder at 190 m. The site adds 37 meshes, four fixed instances and 837,828 bytes to StreetLife, bringing it to 27,543,336 bytes.

The test encloses all transformed vertices across the poses, then measures separation from mapped travel lanes and vehicle footprints on four horizontal axes. The prop bounds include both cone positions. The Linux replay uses the real arrival controller, road barriers, landscape fixtures and normal traffic. Signs are stubbed as in the StreetLife test. The drive reached brake hold after 597.70 m in 117.83 s at 120 Hz, with no contacts. It checked 26,005 nearby moving vehicle poses and all parked vehicles. These are conservative lower bounds in metres.

| Group | Active lane | J driver body | Moving traffic |
| --- | ---: | ---: | ---: |
| Ladder | 1.018 | 2.519 | 1.578 |
| Cone | 0.288 | 2.071 | 1.018 |
| Barrow, stems and jug | 1.949 | 3.194 | 2.826 |
| Gardener at ladder | 1.666 | 2.246 | 2.291 |
| Gardener and cable | 2.013 | 2.941 | 2.573 |
| Walker | 0.772 | 1.332 | 6.016 |
