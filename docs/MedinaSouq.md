# Souq Al Medina

The shops around the [fountain court](MedinaFountains.md) belong to a single mapped building, **10704109**. The map gives the whole footprint a height of 30 m. In film 05, Q0330 to Q0338, the sky is visible between two canted towers immediately above the glass dome. The aerial shows the same break continuing to the rear court.

## Building

Districts fits the building once, before generating ordinary street walls, roofs or shop signs. The private fitter requires a single closed retail building with the matching ID, name, base, height and all 58 mapped corners within 35 mm. It accepts either winding and a rotated start. An edited outline or a multipart relation continues through the ordinary builder. The map, road geometry, collision data and other building selectors are unchanged.

The front runs along corners 2 to 11, numbered from zero in the supplied map. The gate at 6 to 7 faces the island from **(151.44, 35.29)** in world x,z. Its doors and fanlight sit 1.52 m behind the plaster. The arch cuts through both the white surround and the cobalt field. The limestone frame, diagonal fillets, curved panel and raised **SOUQ AL MEDINA** and **سوق المدينة** inscriptions are geometry. The Arabic lettering is a hand-drawn approximation. There are no new textures, fonts or shader tags.

| Feature | Modelled elevation |
| --- | ---: |
| Continuous podium roof | 11.55 m |
| Upper edge of entrance railing | 12.49 m |
| Glass dome centred at (151, 30), including cap | 15.14 m |
| Twin three-arch belvederes, including hips | 20.16 m |
| Wing eaves | 27.39 m |
| Octagonal tower ridges | 33.21 m |

The two upper footprints turn back around the towers. Each shares four edges with its tower up to the attic. Neither extends across the low service roof, which has a transverse roof light. The narrow west roof divides at corner 54. The model retains closed walls below the entire gap. Two rear bays on edge 46 sit 1.53 m inside the footprint to clear the rounded end of service road 667734065. Heights, roof details, shop divisions and the partly hidden returns are estimates from the film and aerial.

## Geometry and distance

The wings share five types of window stack. The shops, arched galleries, stone railings, balusters and lattice patterns repeat across placements. One leaded glass sector forms all 24 parts of the dome. They have a common bounding centre so the curved edges change detail together at 235 m. The gate simplifies at 340 m. The distant model retains the arch opening, recessed glass, dome, low roof, belvederes, towers and separate upper wings.

On the supplied map the isolated model uses **833,460 mesh bytes** in 38 meshes and 1,139 placements. The three test viewpoints select 118,946, 13,024 and 3,128 triangles before frustum culling. The original generic route used several otherwise unneeded meshes. In the full Districts build, replacing it reduced mesh storage from 108,406,548 to **107,368,248 bytes** and increased placements from 134,951 to 135,455. This leaves 1,516,752 bytes below 110 MB after reserving 1,115,000 bytes for Marsa.

## Portable checks

Run `bash tests/check-medinasouq.sh` and `bash tests/check-districts.sh` on Linux. The first checks selector fallbacks, placed triangles, normals, doors, all 24 glass sectors, the open upper passage and closed ground at three viewing distances. It measures clearance from the projected edges of low triangles to surveyed carriageways, including their end radii. The smallest measured gap is 1.00 m at the service road and 19.83 m at Alhambra Street. The real-map control changes only the building name to disable this fitter.

The focused check also looks for sky, dome glass and lettering on the u1 camera axis. Set `MEDINASOUQ_VIEW_DIR` to an existing directory to save PPM proofs with the repository's VehiclesView CPU rasteriser. The u1 and u2 views include the actual fountain island over a neutral plane. The isolated u1 colour, depth and silhouette images exclude both. In the depth view, nearer surfaces are brighter and black means no hit. The other views show the two approaches, roof plan, rear court and lettering. The CPU preview uses plain panes for the shop atlas and omits Metal lighting, other districts, vegetation, roads and traffic.
