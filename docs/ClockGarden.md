# Planting at the Pearl Boulevard clock pond

The four beds occupy the dry notches in [pond 446414603](ClockBasin.md). The GIS aerial gives the footprint and shows the four-crown pattern most clearly on the flanks. In the drive, Q_4773 through Q_4800 separate the northern groups. Q_4818 and Q_4827 show the eastern flank in profile, with the low clipped face just above the coping and the front pair of trunks framing the shrubs. The grass between the water and the near kerb stays open.

I fitted four dates per bed from the visible trunks and crowns. Overlap hides some stems in individual views, particularly in the north-east. The stem locations, heights and shrub shapes are estimates. Coordinates below are metres in the [basin frame](ref/ClockBasin.csv). The border height is above the turf at +0.20 m. Crown tips use the road datum.

| Bed | Centre (local x, z) | Border height | Crown tips |
| --- | --- | --- | --- |
| West flank | −28.71, 1.15 | 0.94 | 9.17 to 10.03 |
| East flank | 28.35, −1.01 | 0.98 | 9.36 to 10.08 |
| North-west | −13.77, −20.08 | 0.89 | 10.18 to 10.95 |
| North-east | 15.07, −21.07 | 0.86 | 9.93 to 10.67 |

The private pass checks all 27 water points, the garden boundary, the two approach arcs and the adjacent underpass alignment. All four beds must fit before any planting changes. After global thinning it removes the front arc and three tufts, leaving the separate western returns. The existing clipped box, shrub and date meshes supply every distance band. Each trunk registers one contact. No geometry is added to the skyline chunks.

Run `bash tests/check-clockgarden.sh` on Linux. The control keeps the water outline and changes its ID. The check compares every mesh, the remaining placements and the collision inventory, then tests the four beds against raised grass, paving, coping and views to the clock and near jets. Damaged surveys and new obstacles exercise the fallback.
