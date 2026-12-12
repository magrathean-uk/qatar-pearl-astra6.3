# Shopfronts

The fitted signs use the ground floor already built by Districts. The 50 addresses cover 16 bays in Medina Centrale, 21 on the Qanat quays and 13 in Porto Arabia's low waterfront galleries. The towers, residential windows, service doors and street furniture keep their original geometry.

## Reference and lettering

The Medina walk at v05-0066 and v05-0095 shows dark projecting plates, light lettering over the doors and bands of unmarked stone between businesses. The canal walk at v04-0408 and v04-0453 shows lettering across an arch and above green awnings. Porto v01-1938 gives the wider rhythm of recessed waterfront bays. These observations guided the proportions, spacing, brass, dark enamel and warm cream. The films supply no texture pixels.

The following names, emblems and tenancies are fictional. They do not identify the actual businesses at those addresses. The short names on the enamel discs use the same marks as the full fascias.

| English | Arabic | Mark |
| --- | --- | --- |
| Sunbul Bakery | مخبز سنبل | Ear of wheat |
| Shiraa Restaurant | مطعم شراع | Sailing dhow |
| Layl Perfumes | عطور ليل | Scent bottle |
| Dallah Café | مقهى دلّة | Coffee pot |
| Nawwar Flowers | زهور نوّار | Eight petals |
| Layan Silks | حرائر ليان | Three folds |
| Sadaf Ceramics | خزف صدف | Scallop and pearl |
| Waraq Books | مكتبة ورق | Open book |
| Mawj Restaurant | مطعم موج | Fish and wave |
| Louz Sweets | حلويات لوز | Almonds |
| Samar Coffee | قهوة سمر | Coffee bean |
| Simsim Oven | فرن سمسم | Vaulted oven |

## Fitting and build order

`src/App.mm` builds Terrain, Roads, Districts, Landmarks, Landscape and StreetLife in that order. The probe builder follows the same order. StreetLife places the Quays terraces before its pedestrian sweep and calls the road-sign builder once at the end. Leave that call in place. No extra builder, frame callback, texture slot or shader translation is required.

Within `Districts.cpp`, `Library::bay` appends the whole group of distance variants before fitting a sign once. `src/Shopfronts.hpp` selects by map way and approximate bay centre. The geometry follows the actual bay position, yaw, width and storey height. A removed or substantially moved bay therefore leaves no sign behind. An arch selector chooses a single opening as seen from the pavement. Unsigned stretches are deliberate. For the corner restaurant a fascia and a projecting sign identify adjoining openings.

The case has a solid back, deep returns and a raised brass lip. It rests on the transom, capitals or string course. The projecting discs have separate, outward-wound faces, a brass rim, two suspension rods and a braced metal arm. The straight canopies take the arm on the cornice so the valance clears the lettering. The sign meshes contain only Metal and textured Sign. Both original lower Facade panes, their local X split, awnings, lanterns and placement transforms stay on the parent bay. All sixteen Merchants rooms remain available. The names were chosen with the current displays in mind. There is no runtime coupling to the renderer’s private room assignment.

The 38 fascias and 12 blades share 21 meshes totalling 203,040 bytes. They drop out at 106 m and 72 m respectively, before the parent switches to its distant model. No per-frame work is added beyond ordinary static visibility and drawing.

## Artwork and checks

On macOS run `hostload run --pool xcode --size small -- bash tools/signs/build-atlas.sh`. CoreText shapes the complete Arabic run independently of the English. CoreGraphics draws the marks. Commit `assets/textures/Sign.png` together with `src/SignsAtlas.hpp`. The original 29 panels occupy the same pixel rectangles in the upper left. Their decoded RGB matches the previous sheet. The 2016 × 304 fascias occupy the right half, and the 640 × 640 enamel faces sit below the road signs.

The Sign contract is still U = 2 + x / kAtlasSize and V = y / kAtlasSize, measured from the top left. The new faces use an eight-pixel inset. The source is 4096 square. The current renderer reduces the whole sheet to 1024 square, so roads have half their previous linear texel density at upload. The standalone legacy road preview in `tools/signs/preview.cpp` still reads a 2048-wide RGB buffer. Supply the upper-left 2048-square crop to that executable for road-only previews. The game uses the complete PNG.

`tests/run.sh` discovers `tests/check-shopfronts.sh` on the Linux test lane. It builds Districts and Map alone and checks each sign against the actual near and middle windows, trim and canopies. It verifies orientation, atlas bounds, both blade faces, attachment heights, reuse, budgets and six sightlines. The separate districts and signs checks cover the scene budgets and the road templates.

For integrated Metal inspection, compare the following views with the original filmstage9 frames. The portable sightline checks test projection and facing. Trees, pedestrians, glass reflections and lighting need the assembled scene.

| View | Eye X, Y, Z in metres | Yaw, pitch, vertical FOV in degrees | Detail |
| --- | --- | --- | --- |
| townB02 | 86.60, 2.055, 215.50 | 154.204, 0.373, 37 | Silk shop over one arch, restaurant fascia and blade beside the red hoods |
| retail04 | 85.34, 1.638, 239.833 | 173.524, -0.838, 50 | Cream pastry fascia, seafood blade and bookshop on the bronze rail |
| tableA02 | -486.50, 1.50, -875.00 | -133.727, 5.188, 36 | Projecting fish sign, café and florist above the green awnings |
| Porto | -915, 1.65, -202 | -14, 6, 42 | Café and restaurant on the low waterfront arcade |
