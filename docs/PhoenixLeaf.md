# Phoenix date frond

On Pearl Boulevard the old texture reads as broad, evenly curved bands. In Q_8016, Q_8022 and Q_8025 the eye catches slender straight folds, gaps between small groups and bronze tips on pale olive blades. The selected drawing has 231 leaflets including the terminal pair, plus 18 basal spines. The [FAO botanical description, sections 3.1.3–4](https://www.fao.org/4/Y4360E/y4360e05.htm) gives 120–240 leaflets, singly or in groups up to five, folded lengthwise with oblique attachments.

The long outer rank and shorter, foreshortened blades share a tapering rib. A narrow crease shifts across each blade as the fold twists. Some tips turn to straw or end in a ragged break. The right side opens out more towards the tip. Existing mirrors and rolls vary this around the crown.

## Texture load

`Renderer.mm` calls `phoenix::paint(pixels,side)` once on successful Leaves albedo decode. It accepts exactly 1024 × 1024 tightly packed premultiplied sRGB RGBA8, paints the top-left 512 × 512 in place and leaves mismatched input alone. The pass allocates no heap memory and adds no per-frame work. It leaves the disk asset and shared interfaces intact. Missing art, normals and the other cells keep their existing paths.

The stock samples U 2.006–2.494 and V 0.494 at the root to 0.006 at the tip. Five blank rows below the root leave the bilinear footprint at V 0.494 on solid stalk. The sides and tip have at least seven blank texels. The centre stays continuous under the raised Malaz Court rib. Edge alpha falls with the narrowing blade so its last visible pixels stay connected.

The renderer converts the encoded bytes to linear premultiplication before mip generation. Scene and shadow paths share the 0.36 alpha cut and the linear atlas sampler with up to 4× anisotropy. Main shading unpremultiplies and scales by coverage. The ficus and sidra correction skips palms. The lighter palette allows for the mature stock tint (0.62, 0.60, 0.53 sRGB), extra shade at the base, warm old fronds, day desaturation and transmission. Geometry and lighting remain unchanged.

## Linux inspection

Run `bash tests/check-phoenixleaf.sh` in a minimal Hostman stage. The normal check uses C++26 only. For a contact sheet, include the existing `assets/textures/Leaves.png`, run `bash tests/check-phoenixleaf.sh --sheet PhoenixLeaf.png` and fetch with `--get PhoenixLeaf.png`. Only this optional test mode links Hostman's libpng.

The source is on the left and Phoenix on the right. Each panel shows the 0.55 stock width ratio at 512, 256, 128, 64, 32 and 16 pixels tall, a magnified 64-pixel mip and a matching central detail below. This is an unlit cutout preview with coverage shading. It approximates ImageIO resizing and filtered sampling. The table measures texels at or above the cut after successive 2 × 2 box filters with eight-bit alpha rounding.

| Cell side | Source visible | Phoenix visible |
| ---: | ---: | ---: |
| 512 | 35.97% | 33.95% |
| 128 | 38.38% | 37.14% |
| 64 | 39.48% | 39.53% |
| 32 | 39.84% | 41.11% |
| 8 | 34.38% | 39.06% |
| 2 | 25.00% | 25.00% |

The single-texel averages of both cells fall below the cut. Actual distant coverage depends on the atlas footprint and the existing solid crown. Check the native camera pairs for final colour, self-shadowing and motion.

## A/B trials

Change only `bladeWidth` in a staged header and regenerate the sheet with the seed fixed. At 64 pixels, 5.90 gave 39.21% coverage, the selected 6.05 gave 39.53% and 6.30 gave 40.09%. For less contrast, reduce the `glint` multiplier from 0.32 to 0.24 without changing coverage. The app ships one drawing.
