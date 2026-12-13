# Medina Centrale bowl trees

The six open root bowls in the [court beds](MedinaPlanters.md) each hold one small broadleaf tree. Piazza frames Q_0516, Q_0545, Q_0570 and Q_0588 and medina20 Q_0172 and Q_0191 show pale, small-leaved, olive-like trees above the south hedges, and a slightly taller pair by the parasols to the north, the north-east one a yellow-green crown.

## Stock

Only the existing Landscape kit is used, scaled and turned per bowl. No mesh is added and no skyline chunk vertex is appended, so unique mesh data is unchanged (35.0 MB of the 35 MB budget, 0 bytes added).

| Bowl | Family | Spread / height scale | Top | Crown reach |
| --- | --- | ---: | ---: | ---: |
| South-west, gallery | 12 two-tier Sidra | 0.50 / 0.62 | 5.54 m | 2.01 m |
| South-west, walk | 12 | 0.56 / 0.66 | 5.88 m | 2.25 m |
| South-east, walk | 12 | 0.54 / 0.64 | 5.71 m | 2.17 m |
| South-east, gallery | 12 | 0.49 / 0.61 | 5.46 m | 1.97 m |
| North-west | 12 | 0.60 / 0.74 | 6.55 m | 2.41 m |
| North-east | 11 pruned Ficus, yellow-green tint | 0.55 / 0.86 | 6.63 m | 1.72 m |

Tops are world heights. The stems are 0.09 to 0.12 m in radius where they break the soil. Each tree places three instances (0 to 58 m, 52 to 195 m, 185 to 420 m), 18 in all. The layer stands at 64,510 instances against the 65,000 test limit. The LOD0 crowns are 3,926 triangles (family 12) and 3,354 (family 11).

## Seating

The centres come from the planter frame itself, `origin + rotate(bed.local(pocket), bearing)`, and match the table in MedinaPlanters.md to 0.1 mm. The bowl falls 28 mm from the 0.36 m soil. The LOD0 stock carries a mulch disc 45 mm above its foot, so each foot is set to keep that disc 5 mm under the bowl surface (feet at 0.277 to 0.290 m). Only the slim stem breaks the soil, and the buried disc stays at least 0.09 m inside the outer wall face.

## Guard

`medina_bowls::bowls` repeats the Terrain chain exactly: `medina_splash::locate`, both gallery roofs and `medina_planters::registeredReturns`. A missing, reshaped or obstructed site, or a synthetic map, has no bowls and so no trees. In `placeMedinaBowls` a bowl already holding a plant, pole, bench, solid or parked car keeps it and gets no tree. The call runs after `clockgarden::place` and appends instances, trunk solids and spacing reservations only. Every other instance is unchanged and in order.

## Clearance

The test builds Terrain, the gallery pairs and the Medina restaurant terraces with their parasols, plus the rest of Landscape, and measures every transformed LOD0 vertex.

- Above 1.8 m nothing comes within 0.6 m of roof, post, fountain, step, bench, pot, parasol or terrace triangles.
- Mapped building and roof volumes stay at least 2.59 m away.
- Below 2.4 m the foliage stays inside its own bed outline, at least 0.90 m from any mapped walk edge.
- The yaws were chosen from a 16-step scan to keep low branches over the bed.
- The north crowns reach 0.77 m (north-west) and 0.51 m (north-east) past the back of the north beds, all above 2.9 m. The terrace behind them should keep anything above that height clear of this zone.

## Checks

Run `bash tests/check-medinabowls.sh` on Linux. It covers registration and the six guard cases, determinism, the unchanged remainder against a build without the court, shared mesh use, budget, burial, the bowl collar, wall containment, low spill, walk clearance, obstacle and building clearance, and height ranges. Run `bash tests/check-landscape.sh` as well.
