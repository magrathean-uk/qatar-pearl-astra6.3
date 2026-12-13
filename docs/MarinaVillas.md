# Marina Drive waterfront houses

`buildLandmarks` appends three compounds beside the northern residential loop. The [survey](MarinaDriveSurvey.md) explains the registration of the [outlines](ref/MarinaDrive.csv). The builder uses metre coordinates in its private header. Only the test reads the CSV.

## Evidence and interpretation

The Qatar GIS aerial and its crop show three roof outlines, the open southern court, lot limits and two vehicle access cuts. The daylight and evening drives (Q_4166 and Q_0962) show the stepped white upper silhouette, a framed roof room, square openings and a stair return beyond the gates. The 0.79 m registration RMS describes the road fit. Roof edges and ground walls can differ by metres.

| Site | Plan used | Modelled completion and maximum height |
| --- | --- | --- |
| West | `westRoof`, `westOuter`, `westCut` | The aerial shows work in progress. I inferred the entire finish, including the warmer limestone, bronze screens, deep south gallery, angled service wing and garage reached by turning north inside the west drive. 12.61 m. |
| North-east | `eastNorthMass`, `eastNorthLot` | The projecting garage, stepped bedrooms, square stair lights and framed roof terrace form the left end of the eastern silhouette from the gate. 15.28 m. |
| South-east | `eastSouthMass`, `eastSouthCourt`, `eastSouthLot`, `eastCut` | Two upper volumes straddle a narrow slot. The low return turns back towards a stone court with shaded seating and a side door. The south loggias sit below an open slatted canopy. 15.08 m. |

All heights, individual openings, door positions, privacy walls, garage layouts, rooflights, ventilation equipment, materials and concealed elevations are interpretations. I inferred a gap in the northern house wall opposite its garage. Both traced access polygons remain clear. The first occupied level starts at street height. No new surfaces extend into the road or the central parking and planting area.

## Geometry and contact

The builder requires the private residential way 1035752408, its ordered 24-point shape within 0.85 m, both junctions on the one-way ring 1320148234 and the land polygon 13. It clips shore, road and building segments against the three convex lots before allocating meshes. A changed road through a plot, intersecting shore, replacement building or damaged site signature suppresses the whole addition. A new survey or re-extraction that changes these identifiers or the node sampling needs a new fit.

Each plan runs anticlockwise from above. Each side describes the bays along the edge towards the next corner. The two strings give street and upper elevations. The symbols are `w` for a broad window, `t` for a tall light, `s` for a square opening, `f` for fins, `l` for a loggia, `d` for a door, `g` for a garage and `.` for a solid bay. A dash omits the shared wall where a lower wing opens into the house.

Each house has two shells with the same bounds centre. The detailed shell ends at 425 m, beyond the gate sightline. The distant shell runs from 425 to 2,100 m and retains the deep loggias. The renderer includes the start distance and excludes the end. Eight shared meshes supply finer details within 170 to 255 m. Ground and upper rooms use the two residential `Facade` quadrants and tinted `Glass` for the existing night shader. No additional lighting API or runtime assets are needed.

The near pass alone exports `Scene::barriers`. It follows both wall faces, the cut ends, entrance piers, courtyard supports and the building envelope. A sill below the car's step height moves the contact inside the recess to the jambs and closed leaf or glazing. App.mm passes these faces to `Motion::setRoadBarriers` after initialisation. They affect player contact only.

## Portable checks

Run `bash tests/check-marinavillas.sh` and `bash tests/check-landmarks.sh` on Linux. The focused check loads the real map, damages copies of the site, checks the public call, validates both meshes per site and measures against the survey and the road layer. It checks triangle and barrier projections against the entire driveway cuts, preserves open sky above the court, and drives into all three garages and two walls under power. A separate drive enters through the west cut.

Set `MARINA_VILLAS_VIEW_DIR` for eight optional CPU framing views. These use plain colours and a reference ground plane. Day and night appearance with the actual scene lighting requires Metal captures.
