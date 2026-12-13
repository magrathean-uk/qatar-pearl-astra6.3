# Teatro Palazzo 4 on Corso Venezia

From the [Nobili link](NobiliLink.md), the west building steps towards the kerb. Heading south, the driver passes a low yellow wall below the ramp openings, the residential and public entrances, the orange lunette over the service door and the yellow pilaster bays. The blue grilles, returning balconies and stone rails belong to the same wing.

## Survey and fit

Film 22 frames Q_8476, Q_8486, Q_8488, Q_8494 and Q_8507 establish the order, colours and open corner. Film 02 frames Q_7024, Q_7026, Q_7038 and Q_7046 confirm the approach. The two moving-camera reconstructions agree on the step. Their absolute X positions drift onto the walking strip. The 30 public and 18 residential board observations give the ordering and relative spacing. The 3.66 separation in the local reconstruction is unscaled.

The fitted wall keeps the bearing of edge 2 of way 912649427. Its new northern corner is (−644.550, −634.450) in X,Z metres. Both ends return square to the original edge. The perpendicular step is 3.914 m, the street wall is 34.486 m long and X at Z −624.2 is −644.199. These are model dimensions fitted to the mapped walk and warning. Interior depth, heights and the hidden terrace outline are estimates.

| Point | X (m) | Z (m) | Clear Z interval (m) |
| --- | ---: | ---: | --- |
| Connection to original edge at north | −648.462 | −634.316 | |
| Residential threshold | −644.428 | −630.900 | −633.44 to −628.36 |
| Public threshold | −644.236 | −625.300 | −627.84 to −622.76 |
| Service portal axis | −644.039 | −619.550 | |
| South corner | −643.368 | −599.984 | |
| Original south return | −647.280 | −599.850 | |

For the driveway, use `x = -644.55 + (z + 634.45) * (1.43 / 41.71)` between Z −634.00 and −621.20. The threshold is at Y 0.170 and the soffit at Y 3.320. A 0.52 m pier separates the openings. The distance from the edge of the carriageway to each threshold is 3.299 m and 3.230 m respectively, including the 0.24 m kerb. The [posts](TeatroPosts.md) at Z −634.85 and −620.46 stay outside that driveway interval.

## Construction

`TeatroSite.hpp` requires a unique Teatro footprint, the original level two-way road 256498987 and the west footway 1035349233. It checks all three ordered traces and their physical tags. Districts and Motion use the same three inserted corners. Motion adds them to its local polygon before generating solid edges. Both garage mouths stop the vehicle at the threshold. MapData stays unchanged. A lone building or a site without the original road and path retains the [mapped elevation](VeneziaFront.md) where applicable.

The new shell replaces the old street face. The service leaf uses the existing recessed access kit. The screen, fanlight and balcony models are shared with the link. The upper storeys turn over the northern garage and step back around the lower terrace. The bearing remains on the original wall at the western end of the crossing.

The two cuts share one interior model per distance band. A sloping floor, painted reveals, projecting piers, soffit and shaded rear wall enclose each 4.86 m recess. At 65 m the conduits and downlights disappear. At 98 m the paint behind the first pier simplifies. The openings, returns, rear walls and roofs remain. The small trim has its own 135 m limit.

The front of each suspended metal case is a single textured quad with white tint, increasing U towards the viewer's right and V downwards. The 3 px inset preserves the yellow warning band and the plaque's white keyline. The 2.47 m boards hang 0.231 m behind the wall at Y 2.714. `teatro_resident` faces east from the north bay and `teatro_parking` from the south. The public fascia carries `teatro_arrow` at (−644.087, 3.594, −625.786). The cases and hangers draw together to 112 m. No new texture, public interface, map feature or pavement prop is required.

## Verification and integration

Run `bash tests/check-teatrofront.sh` on Linux. It probes the assembled surfaces at 10, 65, 110, 245 and 1,200 m. The checks include the sign artwork and sight lines from both directions, the two returns, the closed garage backs, the orange arch, the terrace and the link. They also cover damaged and duplicate inputs, both lanes, the mapped walking strip, moving pedestrians and 14 forward and reverse contacts. Set `TEATRO_VIEW_DIR` for optional CPU previews of the geometry. These omit the Sign texture, road, trees and Metal lighting.

Roads owns the asphalt and kerb transition. Landscape owns the original round tree at (−644.70, −633.20), which falls inside the new residential opening and needs to move north of the return. The separate shopfront check classifies every district atlas mesh as a tenant. The three Teatro cases need their own placement checks alongside the merchant address checks. The new frontage test measures those cases directly.
