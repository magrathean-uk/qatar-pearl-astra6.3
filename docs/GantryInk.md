# Gantry ink (Pearl Boulevard entry portal)

The two prints on the surveyed portal (Q_12720 to Q_12728, read from approach35 stills) keep their atlas rectangles
`gantry_pearl` (7,1073) and `gantry_porto` (1013,1073), 992 x 272 px each. `src/SignsAtlas.hpp` regenerates byte-identical.

- Left, 5.5 x 3.4 m (`opt tab`): cropped upper-left tab "قناة كارتيه / Qanat Quartier"; main board "فيفا بحرية / Viva Bahriya"
  and "مدينا سنترال / Medina Centrale", white rule, two white down arrows. The area right of the tab has no alpha in this
  RGB atlas, so it is a muted warm dark brown (sRGB 0.23, 0.16, 0.11); the mesh can cut it if it ever wants sky there.
- Right, 3.8 x 3.5 m (`opt exit`): "بورتو ارابيا / جزيرة جيوان" right-aligned, "Porto Arabia / Gewan Island" left-aligned,
  white band with black "مخرج / EXIT" and a black up-right arrow.

Each board is drawn in local units 992 wide at its physical aspect (613 and 914 high) and squeezed into the tile with
`CGContextScaleCTM`, so stretching the tile back to the physical size shows undistorted CoreText.
Text lives in `tools/signs/panels.tsv` (lines split on '|'). `gantry_marsa` and `gantry_lusail` keep the old drawing.

Checks: every texel outside the two rectangles plus their 10 px bleed is unchanged against 436de0d; two runs of
`tools/signs/build-atlas.sh` give the same PNG hash.
