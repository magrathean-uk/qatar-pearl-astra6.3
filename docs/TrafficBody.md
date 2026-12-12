# Traffic bodywork (src/VehiclesTraffic.inl)

Near-LOD dressing for the background traffic, Wave 11e, 12 December 2026. Styles 0 sedan, 3 compact, 4 full-size SUV, 5 hatch, 6 pickup and 7 luxury. The LC300 (style 1), the shuttle van (style 2), the cockpit, shaders, far LOD, dimensions, collision, pose, wheel articulation and draw paths are unchanged.

## Style identified
The oncoming white full-size SUV in the filmstage9 captures (q300, k1) read as a toy: a flat chrome-bar grille on a black slab, painted lamp rectangles, black claw fins in the bumper and a plate whose thin square strokes alias into a barcode. Real Pearl traffic (Qanat frames Q_0870, Q_0882) is late-model Gulf stock: white SUVs and saloons with deep, inset LED headlamps, recessed grilles, body-colour bumpers with dark intakes and fog pods, and clean Qatar plates. The new parts are original, brand-neutral designs in that idiom.

## What changed
- Inset units (`tbInset`): a dark bezel standing proud of the nose, inner walls into the recess and a housing back plate, so lamps and grilles have real depth from every angle. Nothing is buried in a solid box: the lower bumper skirt (`tbSkirt`, paint) is built round the intake opening.
- Headlamps (`tbHeadlamp`): swept units with two projector cells (chrome reflector cone, dark lens dome, lit ring), a light-guide DRL along the top and down the outer end (the SUV adds a lower guide) and amber indicator cells. All optics sit inside the bezel.
- Full-size SUV front (`tbSuvFront`): chrome-framed grille 4.5 cm proud with a slatted dark mesh 4 cm deep, three heavy chrome bars with shadow lips, a neutral oval badge on a gloss boss; body-colour skirt with a recessed meshed intake, fog pods with a chrome ring, lamp and LED bar, a ribbed silver skid plate and a bonnet shut line.
- Sedan, hatch, compact, luxury and pickup front (`tbCarFront`): trapezoid grille (gloss black, chrome on luxury and pickup, pickup adds two chrome bars), slatted mesh, neutral badge, inset lamps, skirt with a recessed intake and fog pods.
- Tail lamps (`tbTailLamp`, non-SUV): inset ruby units with an LED light-guide C and a reversing lens. The brake overlay is a flat fill 2.5 mm inside the rim face and 4 mm or more in front of the guide.
- Qatar plates (`tbPlate`, all traffic styles front and rear, including the style 4 tailgate): dark holder, maroon band with the nine-point serrated edge and QATAR lines, two screws, bold 36 x 70 mm numerals with 10.5 mm strokes on a 4 x 6 grid with real diagonals (2, 4, 7, 1 flag). The LC300 and van keep `plate()`.
- Wipers (`tbWiper`): arm, blade and pivot cap, both parked towards the passenger side.
- Wheels (`tbWheelFace`): five twin spokes (cars) or six split spokes (SUV, pickup), lug nuts, dished hub, graphite centre cap and a disc face behind the spokes. The tyre and rim lip are unchanged. The van keeps its old wheel.
- Removed from `VehiclesBody.inl`: the old `suvFront` (only style 4 used it).

## Triangles (body / trim / brake / wheel), near car change including four wheels
| style | before | after | near car |
|---|---|---|---|
| 0 sedan | 7048 / 5484 / 324 / 1316 | 6988 / 4820 / 120 / 1756 | +832 |
| 3 compact | 6856 / 5440 / 324 / 1316 | 6796 / 4732 / 120 / 1756 | +788 |
| 4 fullsuv | 9676 / 12464 / 252 / 1376 | 9616 / 11188 / 252 / 1804 | +376 |
| 5 hatch | 6684 / 5456 / 324 / 1316 | 6624 / 4708 / 120 / 1756 | +748 |
| 6 pickup | 7540 / 6028 / 324 / 1376 | 7480 / 5764 / 120 / 1804 | +1184 |
| 7 luxury | 7140 / 5532 / 324 / 1316 | 7080 / 4928 / 120 / 1756 | +892 |

The old fronts spent most of their triangles on rounded boxes (300 each); the new detail is mostly flat quads and thin boxes, so the gain stays under 1.2k per near car. Fleet: 292 100 to about 295 300 triangles, 326 381 to about 354 400 vertices (cap 400 000). Far LOD meshes are byte-for-byte the same size.

## Checks
`bash tests/check-trafficbody.sh` (lane test, Linux; `tests/TrafficBodyTest.cpp`):
- fleet under 400 000 vertices and triangles; body under 12 000; far LOD unchanged; LC300 and van untouched;
- per near car at most 8 000 extra triangles;
- inset headlamps with a lit light guide, optics at least 4 mm inside the bezel;
- plates front and rear with bold numerals 65-75 mm tall;
- no trim below half the ground clearance, lower trim inside the body width, nothing beyond the length;
- the brake overlay sits in front of the tail-lamp light guide and behind the rim;
- lug nuts on the wheel face, the tyre on the road at 16 spin angles.

`TRAFFIC_VIEW_DIR=dir` writes CPU close-ups (PPM): suv-oncoming (10 m, 2.6 m lateral, as q300), suv-front, sedan-front, compact-close, luxury-front, pickup-front, hatch-rear, suv-wheel. `bash tests/check-vehicles.sh` still passes.

## Caveats
- Glass is opaque, so there is no clear outer lens; the lamp reads through its bezel, optics and light guides.
- The CPU preview shades Glass and Metal lighter than Metal will; the final look needs the native renderer.
- Badges are a neutral oval, not a maker's mark, by design.
- The paint skirt is four boxes round the intake opening; its inner corners are square and hidden by the intake rim.
