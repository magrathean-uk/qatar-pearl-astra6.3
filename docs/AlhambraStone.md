# Alhambra Street and Andalucia Way

The footage at the fountain (Q_1644 and Q_1690) and the planted turnaround (walk 12A, Q_0048 and Q_0071) shows staggered stone fans with a pale wedge at each cusp. The dimensions below are visual estimates.

## Scope

`Roads.cpp` checks the paving tag and the road ID together. The IDs are 251387765, 251387767, 251387768, 489627505, 1027464934, 1027464935, 251387773, 251387774 and 1027464936. The paving crosses T junctions with at least two selected arms and ends at the side street trim. The two outer rings and their mixed junctions keep their previous finish.

On those carriageways, including far meshes and flush repairs, the sRGB red and green values are 0.50 and 0.495. Blue varies slightly around 0.485. This gives an overhead fallback colour and identifies the static surface in Metal. The shader also checks height, normal, site bounds and the original four-metre UV projection. The contact material stays `Asphalt`. Separate paint, covers, kerbs, footways and courtyards keep their materials. On the supplied map ten shared vertices split at the change in tint, adding 480 bytes without changing any submitted triangle.

## Laying pattern

The axis follows the frontage from (130.50, 77.11) to (140.65, 78.73). The same world field runs across chunk boundaries, both street directions and the turnarounds. Centres on alternate rows shift by half a fan. Each 800 mm radius arc clips its neighbours, forming a single 164 mm deep key and six 106 mm courses with staggered end joints. Typical gaps are about 5 mm.

The shader projects the unwrapped screen derivatives onto each joint normal to filter mortar and the two bevels separately. Worn edges and setts fade to the mean stone colour with increasing pixel footprint and distance. The opaque path reuses existing mip-filtered noise. The compact rear path uses the same lattice with neutral noise. Both feed the existing day, haze and night lighting.

## Focused checks

- Linux runs `bash tests/check-alhambrastone.sh` and `bash tests/check-roads.sh`. The first compares the full road layer with those nine surface tags changed to asphalt.
- Mac runs `bash tools/native-alhambrastone.sh`. It takes a small xcode slot or reuses an existing one and enables Metal API and shader validation. It renders isolated panels with the production renderer, checks a control library without the hooks and writes PNGs under `CLEAN_DEV_BUILDS`. The release runner discovers only `tests/native-*.sh`, so invoke this tool separately.
