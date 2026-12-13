# Hilton Doha The Pearl, boulevard elevation

The Hilton on way 1265637402 keeps its existing map centre, 38 levels and 150 m height. The public call remains `buildLandmarks(scene, map)`. The two Hilton headers are private to Landmarks. No new materials, external assets or frame updates are needed.

## Reading the plates

I compared Drive 23 frames Q_7956, Q_7977, Q_7995 and Q_8011 with the two earlier Metal views and the eight hilton25 rectifications. The long axis U runs along (0.97009, −0.24274) in world X,Z. V runs along (0.24274, 0.97009). The approaching car moves from roughly (−232, +259) to (−125, +221) in U,V. The projecting end on the left faces −U. The long pool elevation with the sign on the right faces +V. Turning the west construction through +90° maps its horizontal axis to V.

The south sheets use V = 13.7 m and the west sheets U = −25.4 m at nine pixels per metre. Apparent heights vary with the chosen plane. I counted slab intervals and grouped windows, keeping the 3.705 m pitch. In rect0-7995 the slab lines near rows 350, 619 and 885 are nine intervals apart in each run. Their model heights are 132.03, 98.69 and 65.34 m. Drive 08 around 00:08 and 00:25 shows the door spacing, separate outer balcony, three vents, raised lettering and seven bays of the roof screen.

| Feature | Geometry |
| --- | --- |
| West end | Bowed limestone spine with two recessed strips, an opaque band near 63 m and a 3.83 m setback at 100 m. Two open pockets below the plant opening. Two blades follow its curved lip. |
| South core | Four groups of three storeys, two short lights, three more groups and a short header. Above the shoulder the core spreads into three separated slots. |
| South terraces | Fourteen lower rows, nine middle rows and ten upper rows. The west balcony turns the corner at the shoulder. The upper main stack loses its left bay and the outer stack stops early. |
| Head | Separate parapet steps, recessed vents, projecting shade arms and an open flared screen around the set-back plant. Both raised signs share one letter mesh. |

The reveal depths, curve and concealed ground-level openings are visual estimates. The glass material renders opaque, so the clear balcony guards use just their thin top rails and uprights. Recessed doors and windows use dark glass. Stone linings and soffits carry the warmer shade.

## Portable review

Run `bash tests/check-hiltonfront.sh` and `bash tests/check-landmarks.sh` on Linux. The first uses the real footprint, renderer instance transforms and first-hit rays from the measured axes and both approach positions. It checks the interrupted bays, masonry, door depth, steps, screen, signs, rear windows and budget. The second covers the combined landmarks, including road clearance.

| Isolated Hilton | Before | Revised |
| --- | ---: | ---: |
| Mesh bytes including indices | 672,528 | 932,520 |
| Instances | 74 | 92 |
| Meshes | 4 | 9 |
| Close-range triangles | 94,948 | 60,530 |

Optional `HILTON_VIEW_DIR` writes six PPMs during the focused check. The Q7956 view uses the eye and field of view in [BoulevardCameras.txt](ref/BoulevardCameras.txt). The others centre the tower. These CPU views show geometry only. Confirm daylight colour, shadows, thin rails and sign contrast in the matched Metal views.
