# Seated café clothing

`QuayGuests.hpp` includes `GuestTailoring.hpp` privately inside `guests::gd`. The existing builders still return meshes in the guest, hip, shoulder and elbow frames. The forearm builder appends its original hand and phone after the sleeve. The animation, pose anchors, face, hair, props, furniture, instance cache and distance bands are unchanged.

## Construction

* One closed shell runs from the back of the seat over both thighs and knees to the hem of each thawb, abaya or dress. The sections turn through the knee. Their centres, widths and hem heights follow planted feet, crossed ankles or a raised knee. There are no legs inside the robe.
* Trousers use two individually shaped sections at the seat, a compressed inside knee, calf taper and a wider break at the instep. Each shoe follows its ankle, including the pitch of the lifted foot. The near shoe has a curved toe, a narrower waist, an instep and a separate 14 mm sole band. The far shoe keeps the toe lift and heel contact.
* The upper body has a seated waist, a back cut to clear the inclined chair, sloping shoulders and a collar. Lapels and plackets follow the chest rings. Sleeves overlap at the pivot through flexion and flatten underneath towards the table. The cuffs reach into the existing palms.
* Each ring shares positions and accumulated unit face normals around its circumference. Turned edges duplicate the same positions to allow a crisp change of tint or material. Local grain coordinates stay attached to the moving cloth. The far meshes use fewer sections and samples of the same profiles.

## Checking a change

Run `bash tests/check-guesttailoring.sh` on Linux for both detail levels across the twelve outfits. It checks the mesh winding and normals, welded shell edges, seat and table envelopes, soles, hem and shoe overlap, and shared interior points at the moving shoulders, elbows and wrists. The clearance probes sample the geometry and do not constitute a continuous collision solver.

Run `bash tests/check-diners.sh` on the real map for placement, motion, exact rest-pose handover and the existing budgets. The original 139-guest mix averaged 292 lower and 1,201 upper triangles near, and 399 triangles far.

For the native check use the teaHands20 camera at 0, 2, 7 and 8 seconds. At 7 seconds the white thawb on the right falls over crossed ankles. The grey thawb opposite has planted feet. Check the elbow against the chest and the hem against the shoe throughout the gesture.

## Geometry budget

The baseline diners check reported 292 lower and 1,201 upper triangles per guest near, and 399 triangles far. The first Linux map run with tailored clothing reported 336 lower, 1,124 upper and 383 far. The final cut includes a fuller elbow, integrated scarf shoulders and the turned gold hem.

For a count independent of animation, the two near shoes cost 120 triangles. Both trouser legs together and a single plain robe each cost 216, with 24 more for the gold hem. The lower average is therefore 338 across the map's 139 guests. Each near sleeve pair uses 144 upper-arm and 120 forearm triangles, excluding the existing watch and hands. The far shoes cost 48 together, with 80 triangles for the trousers or 84 for the robe.
