# Al Safliya entry posts

Two black cast posts on the driver's left of eastbound Al Safliya Street (way 618291767), on the raised walk before the
first blue kiosk: the WEIGHT LIMIT panel, and the no-motorcycles disc over its 9PM-7AM hours panel. Signs layer; code in
`src/EntryPosts.hpp`, checks in `tests/EntryPostsTest.cpp` (`tests/check-entryposts.sh`, Linux).

## Sources
Q_12724..Q_12734 (approach35, full resolution) and the 184-frame camera solve, fitted in
`builds/scripts/limitSolve36` (Q_12732, Q_12734 boxes, residuals under 2 px). Compared with rc25clean/ironGate35/Q_12732.

## Station frame
AbrajApron frame (`src/AbrajApron.hpp`): origin node 3 (-2144.57, -318.37), s along travel (177, 45.04), d right of travel.
Heights over the walk (deck + 0.11 kerb top).

| item | key | s | d | centre over walk | size |
|---|---|---|---|---|---|
| weight limit | `entrypost_weight` | -48.49 | -5.21 | 2.46 m | 0.87 x 1.44 m |
| no motorcycles disc | `entrypost_bike` | -50.52 | -5.60 (solved -6.20) | 3.32 m | 0.73 m diameter |
| 9PM-7AM hours | same post | | | 2.745 m (top 3 cm under the disc) | 0.74 x 0.37 m |

The bike post is moved 0.60 m towards the kerb from the solve: the Landscape kit hedge run on d -6.45 (segments every
1.9 m, leaves to d -5.71) covers the solved seat. At d -5.60 the flared foot keeps 0.1 m from every kit vertex below 1.5 m.
The disc stays over the walk, 2.0 m beyond the kerb.

## Model
- Post: one 8-sided black lathe; stepped plinth 0.23 m across, bell foot to 0.41 m, 76 mm shaft, collared cap and ball
  finial 0.12 m over the shaft top. Weight post cap 3.37 m, bike post 3.69 m. Post 6 cm behind the face, clamp bands to the sheet.
- Panels: printed face (Material Sign) on a dark 12 mm-larger sheet 18 mm deep with an edge strip and a back face (Metal).
  Weight and hours panels have rounded corners (50 and 30 mm); the bike sign is a 28-sided disc.
- Atlas: tiles `entry_weight` (126 x 76), `entry_bike` (76 x 76), `entry_hours` (38 x 76), stored rotated 90 deg
  clockwise (image top towards larger atlas x). The mesh maps face point (a from the left, b from the top) to tile pixel
  ((1 - b) w, a h), 1 px inset. Missing tiles leave a plain white face (Sign, u = v = 0.5).
- Budget: both meshes 34,656 bytes (limit 46 KiB). All Signs templates 1.991 MiB with them.

## Guards
`entryposts::registered` fails closed unless way 618291767 is unique, open, five nodes with nodes 2 and 3 on the AbrajApron
centimetres, 17 tags, pearl road, oneway, 2 lanes and width 6.6 (numeric, so SafliyaArch's own "6.60" control keeps the
posts and its "suppress just three" check holds). Each post also needs post and panel edges 0.15 m off every carriageway
and no earlier placement within 1 m. Appended after SafliyaArch, before ParkTow and EastSpeed.

## Contacts
One round contact per post at the foot, radius 0.12 m, foot to cap.

## Checks (Linux, hostman pearl-entryposts, scratch atlas stub)
Seats to 1 cm, faces incoming eastbound traffic, left of travel, 2.4 m beyond the kerb, 7 map perturbations refused,
numeric width kept, contacts, CCW outside and unit normals, Sign UV rule, rotated tile mapping, panel sizes and heights,
dark backs, mesh budget, Signs 2 MiB cap, Landscape solids (9.8 m) and kit vertices clear of feet and panels.
tests/check-signs.sh and tests/check-safliyaarch.sh pass with the hook applied.

## Integration
Apply `hook.patch` (job dir) to src/Signs.cpp and src/SignsModels.cpp: two includes with their macros, one append, one
contacts branch, one model branch. Nothing inside `gantryOnRoute` or `gantry()`. Needs the three atlas tiles for artwork.
