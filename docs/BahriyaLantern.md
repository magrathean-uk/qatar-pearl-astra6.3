# Viva Bahriya lantern domes (VB18 and VB19)

Viva Bahriya Towers 18 and 19 are the two dome silhouettes on the right of the approved Floresta driver view (docs/ref/Qanat-driver-mock.png). Before this change each carried the generic Stepped cap on a 100.88 m flat roof and no dome.

`src/BahriyaLantern.hpp` replaces that cap on map ways 1430849839 (VB18) and 1430849840 (VB19). Every other tower, site and building is unchanged; the check proves it against a build without the lantern.

## Evidence used

- Stills Q_9225, Q_9232, Q_9236, Q_9240 and Q_9243 (isolaBend32 frames) and the domeTop33 crops: pale pink-beige upper storeys with arched openings, a curved pediment with one small round window on the east face, a broad smooth blue-grey ribbed dome on a white rim, and a white lantern with dark arched panels under a small cupola and metal tip.
- Dome solves in builds/scripts/vbRoofFit33.txt: VB18 near (1097.4, 114.9, 221.9), VB19 (1115.8, 113.9, 285.3). The end rosette on the VB18 east face at (1116.0, 98.2, 215.7).
- Mapped footprints: VB18 east face 48.56 m, VB19 east face 47.48 m, both the longest edge, facing x+.

## Geometry

The shaft stops at 96.0 m (the map's 110 m less a 14 m crown), so the 25 storeys keep their count. The crown frame has x along the east face and +z out through it.

| Part | Height (m) | Plan |
| --- | --- | --- |
| Pink-beige shoulder storey, two tiers of round arches (tall lower tier with chalk surrounds, short upper tier), pilasters | 95.8 to 100.7 | 28 x 25.3 m, east wall 0.7 m inside the face |
| Chalk cornice | 100.55 to 101.0 | 0.35 m proud |
| Curved (segmental) pediment on the east face, chalk raking moulding and spring course, petite rose window (dark glass, chalk ring, eight mullions) centred at 98.2 m | 95.8 to 101.55 | 11.2 m wide, 0.25 m proud of the facade, spring course 0.65 m proud |
| White rim with moulded lip | 100.95 to 103.08 | radius 11.2 to 11.45 |
| Smooth blue-grey half-dome with 16 lighter meridian ribs | 103.0 to 112.0 | radius 10.8, rise 9.0 |
| White octagonal lantern, eight dark round-arched panels, cornice | 111.5 to 113.95 | radius 1.9 |
| Lantern cupola and metal tip | to 114.7 and 115.6 | |

The dome axis lies 13.0 m in from the east face, at 0.43 of the face length from its higher-z (southern) end, with the pediment on the same axis. That puts VB18 2.36 m and VB19 0.70 m from the solved centres and the VB18 rose 4.4 m from the measured rosette, at the measured 98.2 m. Earth-to-roof heights are approximate; the rim sits at about 101 to 103 m, the crown 9 m above it and the lantern about 3 m.

## Fit and fallback

`bahriyalantern::fit(ring)` takes the longest edge, which must be 44 to 53 m long and face east (outward normal x above 0.9). The shoulders plus a 1 m margin (east side: the 0.7 m inset) must lie wholly inside the ring with no ring vertex inside them. Otherwise it returns nullopt and Districts keeps the stock Stepped cap and the full-height shaft. The Site hook lowers the shaft only when the id matches, the mapped height is 107 to 114 m and the fit succeeds, so a changed id, height tag or wrong-way shape keeps the stock tower. Define PEARL_BAHRIYALANTERN_OFF to build without the lantern.

## Cost

One pair of meshes is shared by both towers, as VivaCrown does, with the near mesh used to 318 m and the far mesh from there to the horizon. The near mesh has 2,680 triangles and the far mesh 810. It keeps the shoulders, lower arches, pediment and rose, rim, dome, ribs and lantern. After DistrictPack welding, Districts grows by 308,568 bytes (109,322,532 to 109,631,100). Instances stay at 136,085 (four lantern instances replace four stock cap instances). Materials: Stone, Stucco (dome), Glass and Metal. In tests/check-districts.sh the 80-view peak goes from 685,816 to 687,292 triangles (+0.22%) and peak batches from 931 to 932. Street 201 is unchanged, and the Gate and Corso peak goes from 657,266 to 658,742.

## Checks

`bash tests/check-bahriyalantern.sh` (Linux) builds the test with and without the lantern. The reference run dumps a digest of every instance away from the two towers, and every world triangle near them that lies more than 3 m outside both footprints. The lantern run must match it exactly. The test also checks:

- unit normals that agree with the winding, finite UVs, plan and height bounds, an outward dome shell and the triangle budgets on both meshes;
- the fit on both rings, its distance to the solved centres, an east-facing pediment and the rose on the facade at the measured clock;
- that a turned, mirrored or shrunk ring falls back, while 2 cm vertex noise keeps the fit within 10 cm;
- two LODs per tower, seated on the 96 m shaft, apex at 115.6 m, clearance at least 0.35 m (east cornice; 1 m elsewhere by fit), pediment at most 0.7 m past the face and nothing else above 97 m over the footprint, so no stock cap is left;
- sight lines from three matched Floresta eyes (Q_9225, Q_9232, Q_9240): VB18 dome 64 to 70% visible, VB19 96 to 98%, both lanterns seen;
- an altered map (VB18 id changed, VB19 height 104 m), where the stock caps return and no lantern is built.
