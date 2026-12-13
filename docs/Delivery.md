# Street 201 delivery vans

The [survey](QanatParking.md) tracks points on the vehicles. These are the fitted centres on the pavers of lot 1034551142, in metres. Bay numbers start at zero at the south end. Both noses point towards the hedge, leaving the rear doors facing the road.

| Bay | Vehicle | Motion style | X | Y | Z | Yaw | Rear midpoint X, Z |
| --- | --- | --- | ---: | ---: | ---: | ---: | --- |
| 2 | White passenger shuttle | 2 | −393.629 | −0.035 | −777.191 | −71.670° | −391.113, −776.357 |
| 8 | Flowered high roof | 1 | −388.633 | −0.035 | −791.969 | −72.588° | −386.271, −791.228 |

The stock 5.30 × 1.95 m shuttle moves one bay north. In frames 860 to 869 of video 01 an ivory saloon and a smaller dark blue one park nose-in before the shuttle. Bays 0 and 1 now show both boots from the street. At bay 3, the shift required for road clearance exceeds the outline limit by about 11 mm. Bay 2 has a usable interval of roughly 302 to 330 mm along the row normal, which the standard 50 mm samples missed. Starting the search 15 mm further east gives a valid 315 mm sample. All outline, road, footing and neighbour tests still run. The dark saloon in bay 3 retains its seeded colour.

Bay 8 keeps its original centre and collision box, turned half a revolution. The large flower centre is near (−388.71, 1.75, −791.04) and the near rear roof shoulder is around (−386.75, 2.21, −790.56). Both are within 0.6 m of the corresponding reconstructed points. The silhouette and fixings are interpretations of the footage.

## Rendering

`Motion::Impl::buildParked` sets the existing `TrafficCar::id` to 20100, 20101, 20102 or 20108 only when the selected style fits. A shorter fallback keeps its ordinary ID. Pass the parked cars through to `buildParked` intact. The renderer also checks the style, location, heading, level and speed. The shuttle uses its stock body, glazed trim, wheels and distant model with a white paint tint. Ordinary vans, moving cars and the player use the existing fleet.

`VehiclesPanelVan.inl` builds a closed, high-roof shell on the style 1 footprint. Both meshes measure 4.950 × 1.980 × 2.275 m including the bumpers, with four tyre contacts at local Y = 0. Each mesh includes its own wheels, trim, glazing and panel artwork. The loops vary in angle, reach, pen pressure and petal count. The fictional plate combines the street and bay numbers. The near mesh adds a sliding door, seals, split doors, hinges, a rear wiper, dusty sills and a worn bumper insert.

| Distance | Vertices | Triangles | Detail |
| --- | ---: | ---: | --- |
| 0 to 70 m | 22,372 | 14,100 | Full body and eleven flowers per flank |
| 70 to 420 m | 2,404 | 1,248 | Coarse shell, wheels, glass, lights and two large flowers per flank |

The two meshes cost 1.31 MiB of vertex and index data. They are added once when the panel van is present. The scene's two distance bands identify an existing placement on replay. No new fleet slot, texture, external data or cache is needed.

## Checks and cameras

`tests/check-panelvan.sh` exercises the real map, a path forcing a shorter replacement, repeated placement, false matches, both meshes, tyre contact and the moving fleet. Set `PANELVAN_VIEW_DIR` to an existing output directory to save isolated CPU views as PPM files. The bay audit remains in `tests/check-bays.sh`.

For native comparison use the following free cameras at Y = 1.55 m and 16:9. All angles are degrees and the field of view is vertical. The approach frames both vehicles. The normal key 1 view favours the panel van, with the shuttle off the left edge.

| View | X | Z | Yaw | Pitch | FOV |
| --- | ---: | ---: | ---: | ---: | ---: |
| Drive 01, 04:50 (q290) | −389.34 | −743.64 | 10.49 | 4.48 | 25.98 |
| Approaching the flowers | −383.68 | −768.20 | −4 | −0.90 | 25.98 |
| Rear doors and left flank | −381.00 | −784.00 | −42 | −2.00 | 25.98 |
| Looking back from the north | −377.40 | −801.30 | −127 | −0.85 | 25.98 |
