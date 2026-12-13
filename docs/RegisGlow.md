# St Regis after dark

Drive J with `--night` or switch with **N**. The arrival lights use absolute world metres, with the upper road at Y 12.45. The approach, turn past the falcon and view back through the north gallery share the same sources.

## Integration

Rebuild `Pearl.metallib` from `src/Pearl.metal`. The two hooks are private to `Night.metal.h`.

* `night::paneKey` leaves the six fitted lobby leaves out of the random room selection. The test uses the glass corner, orientation and setback. The upper guest rooms retain their existing occupancy.
* `night::shade` adds local radiance before night air in the main, rear and reflected views. The existing ambient occlusion and shelter terms shape the contacts. The vehicle projector still runs separately. The street light grid, daylight, exposure, tone curve and optics are unchanged.

No app option, map change, new resource, pass, texture or renderer binding is needed. The shader rejects receivers outside the site before computing any local light. The bridge, lower garden and upper court have separate bounds and material checks. For repeated sources, the shader uses the nearest station, adjacent planting lights or local bay coordinates. There is no light list traversal or time input in this addition.

## Source placement

| Feature | Geometry used by the light |
| --- | --- |
| Falcon | Both casts in `RegisMonuments.hpp`, origin (−604.2, 0, 68.1), bill axis (−0.6, 0.8) in X,Z. Gallery key, planted rim uplight and reflected light from the arch. The cheek projects beyond 2.5 m in the casting frame. |
| Plinth and beds | The 14.94 m lip, paired grazers in front of the taper, split olive, bougainvillea and a ring just inside the 7.14 m planting limit. The outer stone and carriageway catch the same lights. |
| Hall | `LandmarksArrival.hpp` places the front at (−585, 12.45, 82.25). Local X follows (−1, 4). The existing Metal fillets are 109 and 118 mm forward, with the glass 3.161 m behind. Only outward faces of the relief emit. Soft reflected light falls on the surrounding courses. |
| Canopy and galleries | The four piers span 11.39 m about (−614.44, 12.45, 90.41). The light follows the actual coffer, pierced screens and raised ribs on the copper lanterns. Arcade lights follow the reduced bay widths on the north and rooms runs. |
| Hotel | The court walls and the two approach returns of way 876258916 receive a wash on outward masonry. The approach bays start at the 7.55 m ledge. The guest wing has a 4.17 m pitch and a 1.57 m offset. |
| Landing and crossing | The offset pearl fountain, the marker transformed from `LandmarksRegis.hpp` and the seven pairs of bridge kiosks. Their deck heights are sampled from `MarsaGrade.hpp` at the stations in `LandmarksMarsaSpan.hpp`. |

The photographic references guide colour, beam shape and contrast. Light strength, fitting positions within the architecture and the extent of reflected pools are estimates. The shader has no separate visibility map for these lights. Finite throw, surface normals, recess bounds and existing contact shading approximate occlusion. Paint picks up a low glint in the court with a near fade for the bonnet and cabin trim. The lower fountain's Paint water sheets are excluded. Material and position identify receivers, so refit these constants if the landmark meshes move.

## Focused Mac check

Run `bash tests/native-regisglow.sh` with the normal routed build environment. It takes a small Xcode slot, compiles the production Metal library and runs the Objective-C++ renderer with Metal validation. The script prints the output directory under `$CLEAN_DEV_BUILDS`.

The 960 × 540 readbacks include the actual relief, sculpture, planted beds, arcade, dome, bridge kiosks and selected hotel bays. The fixture uses simplified road finishes, a subset of material tiles and isolated control panels. It omits the complete city, baked recess field, coastal guide and vehicle meshes. It checks the six doors, light and shade on the bronze and plinth, readable gaps in the lettering, moving views with retained history, the headlight contribution and translated controls. Check the full driver sequence and frame cost in the integrated app.
