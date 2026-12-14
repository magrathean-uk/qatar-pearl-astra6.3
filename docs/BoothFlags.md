# Abraj arrival flags and pennant (BoothFlags)

Al Safliya Street at the Abraj towers (porchPoints35). The booths stand 0.33 m before node 3 of way 618291767, whose last node is 7.99 m further on and is the exact first node of 615999327. The old code asked `pointAt` on 618291767 for stations 13 m and 30 m beyond the booths. It clamped both at the way end, so the right flag and the pennant stood 10 cm apart at (-2138.394, -311.156) and (-2138.423, -311.060) and their 0.3 m discs merged.

## Placement (hook in `src/Signs.cpp` `abrajBooths`, `$BOLYKI_JOB_OUTDIR/hook.patch`)
- A station past the end of 618291767 carries on along 615999327 from the shared node. Both ways must be present and the node must match bit for bit. Otherwise no flag or pennant is placed. There is no clamp and no extrapolation.
- Same lateral offsets as before: flags at verge + 0.9 m on each side (5.14 m from the centre line), pennant at verge + 1.0 m on the right (5.24 m). Height is `wayHeight` of 615999327 at the station, plus 0.1 m, as for the booths.
- A post slides along the continuation (0, +1, -1 ... +3, -3 m) while its 0.3 m disc touches a carriageway or trench, or comes within 0.4 m of another placement's footprint (booth 1.5 m). On the shipped map no slide is needed.

| Post | Position (x, y, z) | Station beyond booths | Offset |
| --- | --- | --- | --- |
| flagpole right | -2133.763, 0.100, -309.880 | +13.00 m | +5.14 m |
| flagpole left | -2131.035, 0.100, -319.791 | +13.00 m | -5.14 m |
| pennant | -2117.399, 0.100, -305.272 | +30.00 m | +5.24 m |

The right flag and the pennant now stand 17 m apart. On this stretch the seaward kerb is 4.0 m out. The Roads rail line (hw + 2 m) is not built here because the Gewan throat replaces it. The nearest Landscape lamps, at (-2126.95, -308.20) and (-2106.90, -312.95), are more than 6 m away.

## Check
`tests/check-boothflags.sh` (Linux lane, about 55 s at 3 jobs) builds Roads, Landscape and the sign plan on the shipped map and checks the following:
- Each post is within 1 m of its true station on the chained reference. Each sits on 615999327 at its deck height, on paving, inside the rail line, with its disc off every carriageway and trench.
- Each post keeps 0.4 m beyond the footprint of every sign obstacle and Landscape solid, and 0.35 m from every road barrier.
- Breaking the continuation (moving the shared node 1 cm on either way, or removing 615999327) leaves no post and the booths unmoved. A control tag changes nothing.

With `BOOTHFLAGS_BASE=<dir holding the pre-hook src/Signs.cpp>`, it also compares a digest of every other placement. The result was 223 placements, identical.
