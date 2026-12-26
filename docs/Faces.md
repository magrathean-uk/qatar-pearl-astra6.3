# Faces

Sculpted adult heads for the two people builders: the walkers (`src/StreetLifeModels.cpp`, pedestrian torso and far figure) and
the seated quay guests (`src/QuayGuests.hpp`, `gd::head`). Both call `src/PersonHead.hpp`, private to them. Portable C++26,
Geo.hpp only; same materials as before (Cloth for skin, hair and cloth, Glass lenses, Metal frames), no textures, no new assets.

## What replaced what
The old heads were an ellipsoid with a box nose, box eyes and brows, a box mouth, and a ghutra built as an upper hemisphere over
the head plus a lathe. The hemisphere's rim ran at eye level all round, so on the seated men a solid white shell sat in front of the
eyes and the nose and moustache poked through it. Walkers had a single sphere, a box nose and no eyes.

Now each head is:
- **Skin**: one continuous surface, star shaped about the head centre, denser over the face. An egg shaped skull with a narrower jaw,
  sculpted in metres: brow ridge, eye sockets, cheekbones, muzzle, chin, temples. Tonal planes in the vertex colour (lit forehead,
  soft socket shade, warm cheeks, darker under the jaw), all within a few per cent so nothing reads as make-up. Neck to chin is the
  caller's neck cone running into the jaw.
- **Features mounted on that surface** (every vertex 0.2 to 4.5 mm above the skin, checked): almond eyes with iris, pupil and a dark
  upper lash line, a relaxed upper lid and crease, tapered brows, a bridged nose from between the eyes to a rounded tip and alae,
  soft upper and fuller lower lip with a quiet mouth line, ears set back and left free of the hair.
- **Hair**: a tapered shell from the crown to a real hairline (high brow, temples, over and behind the ears, nape), thin at the edge
  and blended to skin there. Styles: short crop with a slight ripple, side parting (asymmetric volume and a parting line), long hair
  drawn back to a low bun, close crop under a cap.
- **Beards**: short full and grey full beards as a thin shell below a cheek line that goes round the mouth (lips stay free), a
  moustache above the upper lip, stubble as a tint of the skin only.
- **Ghutra and agal**: one draped sheet with a real face opening: the cloth lies over the crown on a cap, its front edge across the
  forehead above the brows, its sides hanging beside the cheeks clear of the face and falling in soft folds to the shoulders. The
  double black agal is two cords lying on the cloth round the crown, slightly lower at the back. Red shemagh for the red persona.
- **Shayla**: close over the head, covering the hairline, a face opening framed at the cheeks and closed under the chin, falling to
  the neck over the torso's drape (guests) or to the shoulders (walkers).
- **Cap** for the coverall worker: crown shell and a short curved peak. **Sunglasses** for two people: slightly tilted wrapped lenses,
  bridge, temples ending before the ears.

Coarse heads (quay far figure 44-170 m, walker far figure) keep the skin and cloth silhouettes and paint eyes, brows, mouth, hair
and the agal into the vertex colour.

## Cast
Guests (`QuayGuests.hpp` personas): 0 and 3 short beard, 1 grey beard, 2 red shemagh and moustache with stubble, 4 and 5 black and
plum shayla, 6 and 7 blazer (side parting or crop, 7 bearded), 8 visitor with long hair, bun and sunglasses, 9 polo with stubble,
10 mauve hijab, 11 oxford shirt. Walkers (`walkerHead`): 0 white thobe, ghutra, short beard; 1 cream thobe, ghutra, moustache and
stubble; 2 abaya and shayla; 3 T-shirt, crop, stubble; 4 polo, side parting, sunglasses; 5 coverall, cap over a close crop, stubble.

## Anchors and budgets
Head centres, radii and neck positions are the ones the poses were tuned on: guests centre 0.15 s above the neck base (s = root of
stature), base radii 0.077 x 0.108 x 0.096; walkers centre 0.115 above the head base with radii 0.088 x 0.115 x 0.1. No pose,
animation, instance or LOD band changes. Head cloth drop and hem widths are those of the old drapes.

Triangles (tests/check-faces.sh prints them): guest heads 6865 for the twelve personas against 5207 before (+32%, gate 135%),
coarse 1193 against 968 (+23%, gate 130%); per seated guest the near parts stay inside check-diners' 1500 and the far figure
inside its 400. Walker torsos (body and detailed head) 722-897 against 504-740; walker far figures drop to 1250-1363 from
1484-1636, since the far figure now uses the coarse head. All 36 heads build in about 12 ms together.

## Checks
`tests/check-faces.sh` (lane test, Linux), `tests/FacesTest.cpp`:
- Geo::validate on every head, every part.
- Mounting: each part's gap to the analytic skin within its band (features on the surface, nose and ears seated, hair, beard,
  cloth, agal and glasses outside).
- Crossed geometry: triangle against triangle between 25 part pairs that must never meet (cloth and skin or any feature, hair and
  skin or ears, beard and lips or nose, glasses and everything on the face, agal and skin, ...).
- Face opening: no cloth vertex in front of the brow-to-chin oval.
- Hot spot rays: from cameras 3 m away at -40..40 degrees and -8..32 degrees elevation to both eyes, the nose tip and the mouth on
  the whole head mesh (guests) and the whole walker torso; nothing may sit in front of them (eyes behind sunglasses excepted).
- Anchors (crown, chin, eye height and symmetry), budgets against the previous counts, build time, and the parted hair not
  being a mirror image.
