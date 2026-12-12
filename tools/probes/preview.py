#!/usr/bin/env python3
"""Render a contact sheet from probe data. Blue denotes transparent misses, not baked sky."""
import struct, sys
from pathlib import Path
from PIL import Image, ImageDraw
if len(sys.argv) != 3: raise SystemExit('usage: preview.py input.prb output.png')
p = Path(sys.argv[1])
with p.open('rb') as f:
    h = struct.unpack('<8s8I4f2I', f.read(64))
    magic, version, count, cols, rows, tw, th, width, height, sx, sy, sz, scale, layers, flags = h
    if magic != b'PEARLPRB' or version != 2 or tw != 130 or th != 66: raise ValueError('unsupported probe file')
    points = [struct.unpack('<3f', f.read(12)) for _ in range(count)]
    atlas = Image.frombytes('RGBA', (width, height), f.read())
targets = [('Qanat', -517, -851), ('Medina', 139, 203), ('Gewan', -1330, -620), ('Porto', -600, 300)]
canvas = Image.new('RGB', (1024, 280*len(targets)), 'white'); draw = ImageDraw.Draw(canvas)
for row, (name, x, z) in enumerate(targets):
    i = min(range(count), key=lambda k: (points[k][0]-x)**2+(points[k][2]-z)**2)
    px, py, pz = points[i]; left=(i%cols)*tw+1; top=(i//cols)*th+1
    source=atlas.crop((left,top,left+128,top+64)); pixels=[]; hit=0
    for r,g,b,a in source.getdata():
        if a: hit+=1
        # Encoded RGB is coverage-premultiplied scene radiance / 4. Composite over blue.
        coverage=a/255; sky=(.36,.55,.8); c=[]
        for n, bg in zip((r,g,b),sky):
            linear=n/255*scale+bg*(1-coverage); c.append(round(255*(linear/(1+linear))**(1/2.2)))
        pixels.append(tuple(c))
    image=Image.new('RGB',(128,64)); image.putdata(pixels); image=image.resize((1024,256),Image.Resampling.NEAREST); canvas.paste(image,(0,row*280+24))
    draw.text((4,row*280+3),f'{name}: probe {i}, x={px:.1f} y={py:.1f} z={pz:.1f}, {hit/8192:.0%} geometry; blue = transparent sky miss',fill='black')
    print(name, i, tuple(round(n,2) for n in points[i]), 'hit_fraction', round(hit/8192,4))
canvas.save(sys.argv[2]); print('probes',count,'layers',layers,'partial',flags&1,'sun',(sx,sy,sz),'output',sys.argv[2])
