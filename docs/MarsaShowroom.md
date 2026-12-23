# Street 110 motor showroom

The Rolls-Royce showroom projects from the two-storey retail arcade on way 489870255. It comes into view on the right of the guided J approach, between service road 489870257 and the Via Marsa Arabia junction. The dark saloon faces the driver and the silver one shows its rear quarter. The existing verge lamp passes across the sign near station −149. The whole name and monogram come into view again by −141.

## Survey fit

I used the Q_4969, 4974, 4976, 4980, 4984 and 4987 frames, the supplied façade and roof measurements, the western street aerial and the earlier native views. Coordinates are in metres in the [bridge frame](MarsaSpan.md). Station increases towards the bridge and positive offset is on the approaching driver's right.

| Feature | Station | Offset | Height |
| --- | ---: | ---: | ---: |
| East corner | −118.10 | 13.56 | 8.46 |
| First glass jamb | −119.85 | 13.53 | 4.13 |
| Charcoal fascia | −122.72 to −125.22 | 14.14 to 14.55 | 8.25 |
| Central display head | −125.56 to −133.79 | 14.58 to 15.68 | 4.17 |
| Roof step | −128.65 | 15.15 at the lip | 7.24 |
| West display head | −134.77 to −142.06 | 16.07 to 17.43 | 4.16 |
| West return | −144.10 | 17.75 | 7.24 |

The long wall follows the line from the east corner to the last glass jamb. The shallow projecting heads accommodate the measured differences in offset. The rear wall runs parallel to the front, 5.81 m behind it. This embeds the join in the arcade by about 35 cm and leaves the free end fully enclosed. Both roofs have returned coping. A 124 mm limestone nosing meets the ground. The sign stands in front of it and continues below paving level.

[The private builder](../src/MarsaShowroom.hpp) checks the unique retail footprint, its height and three consecutive mapped corners, the local Street 110 geometry and the three-point service road. It adds the wing without cutting or substituting the original building. The road, pedestrian space, arcade, portal and parking are unchanged. The mapped arcade wall is 5.5 m behind the glass and ends 13.6 m short of the west return, so the wing carries contact faces on its nosing, both ends and the rear.

## Construction and distance

The overlapping ivory Rs, ROLLS-ROYCE, MOTOR CARS, DOHA and الدوحة are drawn as geometry with plain Sign faces. The smaller monogram turns towards the service drive. The entrance, display bays and return have bronze separators. The two deep bays use opaque reflective side and rear glass, high transoms, warm soffits and light strips. This leaves the cars visible without blending or transparency sorting. Both cars instance one original plate-free mesh. The positions and colours of the displays, room depths and hidden elevations are interpretations of the photographs.

The five placements use four meshes totalling 354,048 bytes. The shell persists to the district horizon. The two cars end at 110 m. At 112 m the detail switches to the mullions and two flat monograms with matched bounds. These end at 305 m. The wing contributes 4,834 triangles near the building, 554 at 160 m and 306 at 500 m. No extra texture, renderer change or public interface is needed.

## Portable verification

Run `bash tests/check-marsashowroom.sh` from an isolated Linux stage with the source, test and real map. Setting `MARSASHOWROOM_VIEW_DIR` also writes the four driver views, an elevation, a sign close-up and a roof view as PPM files.

The check compares the original block's triangles and placements with and without the wing, including the east shop. It rejects a shifted or retagged plot and accepts the same outline in reverse order. It checks eight survey points within 85 mm, closure at three distances, glass recesses, grounding, letter groups and orientation. All placed vertices clear both service road centreline segments by at least 6.33 m and the incoming Street 110 kerb by at least 5.70 m. The wing's bounds miss every other mapped building and building part.

The test drives J at 120 Hz and depth-tests terrain, roads, districts and landscape from the driver's eye at 1920 × 1080. Counts below are visible pixels. The name column covers the main Latin line only.

| Station | Front monogram | Name | Architectural glass | Silver car | Dark car |
| ---: | ---: | ---: | ---: | ---: | ---: |
| −181 | 78 | 24 | 19,755 | 937 | 1,461 |
| −162 | 233 | 51 | 45,238 | 4,184 | 10,208 |
| −149 | 138 | 151 | 66,142 | 17,215 | 0 |
| −141 | 2,199 | 502 | 58,509 | 782 | 0 |

The Linux projections check shape and occlusion. They omit the cabin, traffic and native Metal shading. The original district check measured 106,965,312 mesh bytes, 134,412 placements and peaks of 692,742 triangles and 782 batches across 80 views. The portal retained its 11.84 m opening and 5.36 m headroom. MarsaShopfront, PortoDriveways, Shopfronts, PortalLights, Street110 and Portico also passed.
