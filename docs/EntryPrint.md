# Entry verge sign faces (Al Safliya Street entrance)

Printed faces for the three black and white verge signs beside the blue gate booths at the Al Safliya Street entrance
(Q_12728, Q_12730, Q_12732, Q_12734; game comparison rc25clean/ironGate35/Q_12732). Placement and meshes belong to the
geometry worker; this file only covers the atlas tiles in `assets/textures/Sign.png` (rects in `src/SignsAtlas.hpp`).

| panel | kind | atlas rect (x, y, w, h) | physical face | upright px |
|---|---|---|---|---|
| entry_weight | weightlimit | 385, 710, 126, 76 | 0.87 m wide x 1.44 m high | 76 x 126 |
| entry_bike | nobike | 531, 710, 76, 76 | 0.73 m disc | 76 x 76 |
| entry_hours | nighthours | 627, 710, 38, 76 | 0.74 m wide x 0.37 m high | 76 x 38 |

## Orientation (read before mapping)

All three tiles are stored sideways: drawn upright, then turned 90 degrees clockwise on the sheet as viewed from the top left.
The sign's top faces +x (right) on the atlas; the sign's left edge is the tile's top edge.

For a point on the upright face with s in [0,1] from the sign's left edge and t in [0,1] from the sign's top edge:

    px = x + w * (1 - t)      py = y + h * s
    u  = 2 + px / 4096        v  = py / 4096

So sign top-left -> (x + w, y), top-right -> (x + w, y + h), bottom-left -> (x, y), bottom-right -> (x, y + h).
entry_bike is a 76 x 76 square with the disc inscribed (centre 569, 748, radius 38 px); map a DISC onto it with the same rule.
Outside the red ring there is a 1.6 px white rim, then white to the tile edge.

## Content (as photographed)

- entry_weight: white plate, thin black plate edge and a black rounded keyline inset 3 px (double border). WEIGHT / LIMIT in
  black DIN Alternate Bold, then three rows of tractor + box semi-trailer silhouettes (cab to the left, with windscreen, five
  axles) each paired with 40T, 40T, 32T to the right.
- entry_bike: red ring and red slash top left to bottom right over a black side-on motorbike facing right, white field, no text.
- entry_hours: white plate, heavy rounded black border, white gap and a thin inner keyline; 9PM-7AM in black DIN Alternate Bold.

## Regenerating

`hostload run --pool xcode --wait 660 --strict --label pearl-weighttiles -- bash tools/signs/build-atlas.sh` (macOS CoreText).
The tiles are "@x,y" late panels: they bleed before older panels, so every older texel is unchanged. Checked by decoding the old
and new sheets: 0 changed pixels outside x 375..674, y 700..795 (the three rects plus their own bleed).
