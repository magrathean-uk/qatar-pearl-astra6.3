# Porto Arabia welcome fountain

The north garden stands between the lagoon and Hayr Al Khirregana, east of the Pearl Boulevard clock island. The two low pavilions flank the fountain. A separate pavilion with a double-arched gallery stands nearer the carriageway. There is one installation.

## Reference and placement

Film 21 deck frames Q_0539 to Q_0542 and the three Porto crops show the steps, spray, arch returns, lace, finials and lamps. Q_1292 resolves the capital and lower-case lettering and the end of the stair. The five tower views, portPiers22 and portoGate22 establish the relative positions. I used the supplied camera solutions and the Q_4853, Q_4857, f0 and f1 approach views. No photographs, fonts or additional runtime assets are required.

The model uses the agreed site axes. The origin is (−1243.70, −157.20) in world x,z. Positive local x follows (0.403, 0.915) from left to right. Positive v follows (−0.915, 0.403) towards the viewer. Heights in this table start on the garden turf at world y −0.055 m, checked against `TerrainField`.

| Feature | Model dimensions in metres |
| --- | --- |
| Low pavilion centres | x ±8.31, v 0. Roof cap 3.642, bowl shoulder 3.83, upper rim 4.096 |
| Gallery pavilion | World (−1242.55, −143.60). Height 6.06. Widest cornice 2.73 by 2.01 |
| Front stair | Five 0.14 treads and 0.088 rises on concentric arcs about (0, −5.20). Outer coping radius 9.93 |
| Water | Catch channel 0.145, lower pool 0.551, upper pool 0.839 |
| PORTO ARABIA | Gilt serif castings 0.47 high with a pearl and fluted shell on a 7.80 radius lip |
| The Pearl, heart and اللؤلؤة | About 12.36 across. First T at (−6.08, −2.15). Stone sill 1.978, face radius 15.80, returns 0.157 deep |

The high pavilion is set back towards the lagoon from the camera fit and turned parallel to the local road segment. The outer cornice clears the built pavement by 0.503 m. The test clips the road mesh to the whole width of the cornice. The minimum distance to the road centreline is 5.843 m, including the overhang.

The camera fit fixes the spacing more reliably than the absolute ground height or the sign depths. The lettering, curves, step profile, reverse faces, small lamps, glaze and spray scatter are interpretations of the film. The title follows individual tangents to the concave wall. Its open counters, two hamzas, paired dots and heart are solid-edged cut-outs. The silver faces use Chrome, with Metal backs and a thin Lamp reveal. The paired uplights, small lawn standard and recessed downlights use existing materials.

## Integration

`buildLandmarks` calls the private header once. Registration checks the full traces of lagoon 151543355, garden 1036003536, both Hayr ways 120453640 and 120453641, roundabout ways 120453639, 1028125465 and 1047426598, clock pond 446414603 and Boulevard 151542337. It also checks the containing island 11. Missing, duplicated, cropped or displaced survey traces suppress construction. A map that resamples the traces needs a fresh fit. Landscape owns planting clearance.

The close and distant basins switch at 96 m, retaining the five treads. The rosette panels switch to pale stone insets at 56 m. Their bounding centres match across each switch. Four sides share each arch, and the pavilions share their piers, screens and turned bowls. The pavilion silhouettes extend to 520 m. The bilingual title extends to 350 m.

The three pavilions, the foot of the lowest tread, the back of the name wall and the garden light are solid to the car. The arches are 1 m wide, so each pavilion is one box. The outer channel is 20 cm high and is driven over.

### Moving spray

Each outlet has a ballistic rising core, folded drops, impact foam and spreading rings. The exposed wet folds and pools use Water for time-varying reflections. The aerated vertices carry the existing Medina Boulevard flight clock. The [Metal flight clock](../src/MedinaSpray.metal.h) registers these four nozzles in the pavilion frame. The pair midpoints are 154 mm to the left of the centre line. The accepted radius is 400 mm and the height window is 0.74 to 1.96 m. The 16 outlets at the clock use the original, separate guard.

All four outlet centres have world y 0.784 m. The Paint vertices fit within 0.37 m horizontally of the following centres and world y 0.76 to 1.92 m. These are the bounds needed by `medinaSpray::boulevard`.

| World x | World z | Modelled rise |
| ---: | ---: | ---: |
| −1243.5168 | −160.2080 | 1.047 |
| −1243.0334 | −158.5895 | 0.977 |
| −1242.3490 | −157.0356 | 0.977 |
| −1241.4813 | −155.5864 | 1.047 |

## Portable checks

Run `bash tests/check-portowelcome.sh` and `bash tests/check-landmarks.sh` on Linux. The focused check compares the complete Landmarks build with a control missing the north lagoon. It also mutates the registration ways, checks the turf and paving, measures the title and tower, validates the clocks and distance bands and depth-tests the captions, water and spray from the driver and survey cameras. Set `PORTO_VIEW_DIR` to save the four test views and additional deck, reverse and tower views as PPMs. These CPU views isolate the geometry. They omit planting, surrounding buildings, textures, shadows and Metal effects.

The kit adds 1,400,088 bytes across 15 meshes and 90 placements. The full layer measured 35,926,116 bytes. At the 22 m driver camera the selected bands total 83,518 triangles, falling to 21,446 at 153 m.

## Native comparisons on 13 December

The Apple M3 Pro ran 36 probes with all four jets responding and 20 off-target controls unchanged. The clock, splash court and Medina fountains retained their controls. The integrated view includes the [six fan palms](PortoGarden.md), the [showroom](BayShowroom.md) and the four [Abraj Bay towers](AbrajBay.md). Compare film 21 frame Q_4857 with the first view in [the camera file](ref/PortoCameras.txt). The streetlight in front of the showroom is too far left. Additional diffuse spray in the lagoon is separate from this installation.

I held the last camera at 1920 × 1080 over 18 instants from 2.100 to 7.230 seconds. In four 80-pixel-wide boxes over the jets, 4,628, 4,367, 4,620 and 4,671 pixels respectively had a luminance standard deviation above five 8-bit levels. Four adjacent samples of concrete and one of the inscription had zero pixels over that threshold. This measures local motion in the rendered view. The true discharge rate is unknown.
