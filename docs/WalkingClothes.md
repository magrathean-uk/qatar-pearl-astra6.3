# WalkingClothes

Tailored cloth, limbs, hands and shoes for the StreetLife walkers (outfits in `src/StreetLifeKit.hpp`). Code: `src/WalkingClothes.hpp`, wired in the person section of `src/StreetLifeModels.cpp`. Heads stay in `src/PersonHead.hpp` (docs/Faces.md); gait, joint origins and contact poses stay in `src/StreetLife.cpp`.

## What changed
- Every walker part is lofted from elliptical cross-section rings instead of cones, boxes and spheres: shaped thigh and calf taper, knee and elbow domes that close the joint at any bend (no more bolt-like joints), deltoid caps that carry the shoulder line into the sleeve.
- Fabric: fold ripples with shaded valleys at hems, knees and elbows; pressed front crease on the dark trousers; trouser break over the shoe with the hem lower at the heel; armhole seam shading; rolled cotton cuffs on the short sleeves; buttoned cuffs on the thobe; elastic gathered cuffs and reflective bands on the coverall; dark trimmed bell sleeves on the abaya; turned-back hems and cuffs with a dark lining lip.
- Thobe and abaya: fuller fluted hem, slimmer hips so the arms hang clear of the cloth, abaya fuller at the back. White thobe: stand collar with short points; cream thobe: mandarin band; both a front placket strip lying on the cloth.
- Tops: T-shirt untucked with a rib crew neck; polo tucked with a blousing gather, leather belt with brass buckle, knit collar and placket; coverall point collar, zip line, own-cloth belt.
- Bags: the navy-polo walker carries a black crossbody sling at the left hip; the abaya walker a tan crossbody bag with a gold clasp, strap coming out from under the shayla.
- Hands: palm to the thigh, fingers curling forward, separate thumb on the front edge. The same mesh serves both arms (instances are not mirrored), so every limb part is mirror symmetric in x; the thumb on the front edge is anatomically right for both hands in this pose. Fingertips now reach mid thigh (hand 0.15 m from the wrist, was a 0.1 m block).
- Shoes: lasted shape with heel, raised arch waist and toe spring, thin outsole with a hard colour line (white cupsole on the trainers, dark leather sole, black safety-shoe sole). Robed figures: bare ankles with ankle bones, thin leather sandals with a wide forefoot strap (dark for the abaya).
- Far figure (38-170 m) uses the same builders with fewer sides and rows, so colours, heights and proportions match the near figure and do not pop.

## Budgets
- Torso (with head) within the Faces budget (old torso + 420): 1093, 1013, 951, 752, 924, 878 tris for outfits 0-5.
- Far figure below the old one: 1248, 1248, 1290, 1165, 1193, 1195 (was 1636, 1636, 1484, 1560, 1560, 1508).
- Articulated body (torso, two of each limb) 3.5-4.0k tris. check-streetlife key views: key2 about 94.0k visible (limit 100k), Porto Arabia 91.0k.
- Material stays Cloth for every limb vertex; no new assets.

## Checks
`bash tests/check-walkingclothes.sh` (lane test, Linux): every part of every outfit validates, budgets above, limb parts mirror symmetric and within 9 cm of their axis, sole plane kept at -kAnkle*1.075 and foot length kept (contact and slip checks rely on them), fingertip height and thumb edge, and two minutes of every robed walker on the real routes at 4 Hz: no hand sunk into a thobe or abaya, and the lower leg outside the robe above the hem held to its current bound (under 1% of samples, under 120 mm; see below). `WALKINGCLOTHES_PPM=<dir>` writes CPU raster renders per outfit at 3 m walking, 3 m standing (hands at rest), 10 m and 25 m from car eye height (1.2 m), at the app's 1.02 rad field on a 1920 px frame.

## Remaining animation issues (StreetLife.cpp, not changed here)
- Robed swing leg: with the 0.76 stride the swing ankle passes up to 0.14 m above the hem and about 0.1 m in front of the robe, so the bare ankle crosses the cloth on about 0.8% of lower-leg samples; the ankle piece was cut to the last 0.1 m above the ankle (was 0.16 m) to keep the knee region inside.
- Robed swing foot: lift 0.11 m and toe-up rise the foot above the hem line in front of the robe on about 1.7% of samples (up to 0.2 m out). A robed swing lift near 0.05 m and less toe-up would keep the foot under the hem.
- Arms swing only in the sagittal plane with no carrying angle or forearm roll, so hands stay palm-in at all phases; elbows stay straight-ish (0.22-0.47 rad).
- The torso does not counter-rotate against the pelvis, and the head does not hold the sight line through the bob.
