# Teatro Palazzo 4 garage apron, Corso Venezia

Southbound on Corso Venezia (way 256498987) past the [Nobili link](NobiliLink.md), the west footway turns in on two curved kerb returns and the asphalt runs up to the paired garage mouths of the refitted Teatro front. Survey drive 21 Q_8476, Q_8486, Q_8488, Q_8494, Q_8507 and burst 22 Q_7026, Q_7038, Q_7046 show the returns, the edge line following both kerbs into the drive, dashes across the mouth, a white outlined nib at the central pier, the hatched centre wedge and the through-and-right arrow in the southbound lane.

## Interface fitted

| Item | Value |
| --- | --- |
| Wall face | x = -644.55 + (z + 634.45) * 1.43 / 41.71, facing east |
| Apron sides at the wall | z -634.00 and -621.20 |
| Resident mouth | centre (-644.428, -630.90), clear z -633.44 to -628.36 |
| Public mouth | centre (-644.236, -625.30), clear z -627.84 to -622.76 |
| Central pier | 0.52 m, centre z -628.10 |
| Threshold | y 0.17 m at the wall face |

The apron side lines run square to the road, so each lands on its wall z; at the road edge they sit 7 cm further north.

## Construction (`src/TeatroApron.hpp`, private to `src/Roads.cpp`)

* Registration: the 2-node approach way (exact nodes, 6.2 m, two lanes, residential asphalt, two-way), Teatro Palazzo 4 (912649427, both east-wall corners) and the mapped walk 1035349233. The chain must be straight and level through the site, the wall 2.9 to 3.8 m from the road edge, and nothing else may already pave the apron. Any mismatch leaves the generic road. The kerb tangents are found later, when the west kerb is already cut and the apron is in the public footprint. If one is missing, the opening stays unbuilt and the build notes say so (`teatro apron 256498987 not built`).
* Kerb and footway: the generic west kerb, utility strip and paving stop at two exact tangent rows (inserted after the throat pass, so no dropped-kerb ends). Each return is a 1.60 m radius kerb arc with the generic profile (0.12 m face with 15 mm batter, 0.24 m stone), then a side kerb along the apron to the footway back, the 0.3 m concrete utility strip round both, a paving fan at the generic 1.5 % crossfall and UVs, a back face to the ground and a stone end section. Bollard (z -634.85) and hump warning (z -620.46) seats stay on paving at the generic level.
* Apron: one asphalt sheet from the road edge (sharing its edge line, no lip) rising evenly to 0.17 m at the wall across both fillets and the straight run; stone edging face from the footway back to the wall on each side. Nothing is built past the wall face. The outline enters the public footprint (`onCarriageway`), so Landscape and StreetLife keep it clear.
* Paint (draped like all marks): the VeneziaRail double line (ends z -636.6) opens on the same 0.10 m lines into a hatched wedge, 0.90 m wide from z -633.1 to -627.0, closing by -623.3; 45 degree bars every metre, ends cut on the line edges. Generic centre dashes and studs are suppressed inside it and resume south with their original phase. A through-and-right arrow sits 1.55 m west of the centre at z -638.2 to -633.7, inside the edge line. The west edge line continues from the VeneziaRail edge, follows each return 0.30 m off the kerb and runs along the apron side to 0.30 m short of the wall; 1 m dashes cross the mouth; a 4 m tail continues south. A 1.2 m U-shaped outline sits on the central pier, its outer edges flush with the pier faces.
* Drainage grates and service covers that would fall in the opening are skipped.

No map, Motion, traffic, route, signage or public interface changes.

## Checks

`bash tests/check-teatroapron.sh` (Linux, hostman 13 December 2026) builds the real map and a generic baseline with the building renamed:

* Roads +60,552 bytes (101,943,204 to 102,003,756; cap 98 MiB). Site near-band triangles 230 to 1,008, paint 44 to 392. Barrier faces unchanged (10,593).
* Outside the site box every triangle is within 1 mm of the generic one (76 move by float rounding when their chunk is rebased).
* Apron: 986 jittered samples, no holes, all asphalt, on grade, single layer, no dips; 0.17 m at six threshold stations; 48/48 edge seam samples level.
* Footways at both ends match the generic build (material, height, layer count); return paving 42/42, utility strip 22/22, kerb tops 24/24; post seats unchanged.
* Swept tyre tracks (front and rear axles, both lanes, both mouths): 260 samples over the opening, none on kerb or paving.
* Paint: wedge outline 22/22, 68 hatch triangles, no centre dash or stud inside, tie-in with the VeneziaRail pair, dashes resume south, arrow present, edge line round both returns 22/22, mouth dashes 60/120, nib present, all 384 site paint triangles draped on asphalt.
* Footprint: apron on carriageway; footways and the bollard seat off it.
* Fallbacks: renamed walk, a building corner removed and the building moved 0.6 m give the generic mesh exactly; a widened or shifted road builds no apron.

## Integration notes

* Incoming Teatro front: the apron assumes the lead's wall line and 0.17 m threshold. Between the generic footway back and the moved wall (roughly 0.7 to 1 m) north and south of the apron Roads paves nothing; the front or landscape must close that strip. The apron edge there has a stone face down to the ground, so no air shows meanwhile.
* The tree being moved clear and the Landscape lamps are not touched; the public footprint now reports the apron as carriageway.
* `check-veneziarail` follows the two painted flanks at quarter-metre intervals from the bridge into the wedge, then checks for a dashed centre from z −623 to −600. Its former straight-line probes at ±0.09 m ran through the new diagonal hatching.
* `check-roads`, `check-roadpaint`, `check-teatroposts`, `check-nobililink`, `check-veneziafront` and `check-roadfaces` pass on the same stage.
* Native captures, lighting and the final driving view remain for the lead.
