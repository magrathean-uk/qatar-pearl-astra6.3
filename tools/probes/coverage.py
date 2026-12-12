#!/usr/bin/env python3
"""Report horizontal distances from sampled mapped roads to the nearest baked probe."""
import math, struct, sys
from collections import defaultdict
if len(sys.argv)!=3: raise SystemExit('usage: coverage.py assets/pearl.map probes.prb')
with open(sys.argv[2],'rb') as f:
    h=struct.unpack('<8s8I4f2I',f.read(64)); assert h[0]==b'PEARLPRB' and h[1]==2
    points=[struct.unpack('<3f',f.read(12)) for _ in range(h[2])]
grid=defaultdict(list);cell=60
for x,y,z in points:grid[(math.floor(x/cell),math.floor(z/cell))].append((x,z))
valid={'motorway','motorway_link','trunk','trunk_link','primary','primary_link','secondary','secondary_link','tertiary','tertiary_link','unclassified','residential','living_street','service','road'}
values=defaultdict(list)
with open(sys.argv[1]) as f:
 for line in f:
  if not line.startswith('W '):continue
  _,ident,closed,n,nt=line.split();a=list(map(float,next(f).split()[1:]));tags=dict(next(f).rstrip('\n').split('\t',1) for _ in range(int(nt)))
  if tags.get('highway') not in valid or tags.get('area')=='yes' or any(tags.get(k)=='no' for k in ('access','motor_vehicle','vehicle')):continue
  pts=list(zip(a[::2],a[1::2]));end=len(pts)+(int(closed) if len(pts)>2 else 0)
  for i in range(1,end):
   x0,z0=pts[i-1];x1,z1=pts[i%len(pts)];length=math.hypot(x1-x0,z1-z0);steps=max(1,math.ceil(length/10))
   for k in range(steps):
    t=(k+.5)/steps;x=x0+(x1-x0)*t;z=z0+(z1-z0)*t;gx=math.floor(x/cell);gz=math.floor(z/cell);best=1e30
    for dz in range(-3,4):
     for dx in range(-3,4):
      for px,pz in grid.get((gx+dx,gz+dz),()):best=min(best,math.hypot(px-x,pz-z))
    name='Qanat' if -900<=x<=-250 and -1150<=z<=-500 else 'Gewan' if -1850<=x<=-900 and -1200<=z<=-300 else 'Medina' if -250<=x<=500 and -200<=z<=600 else 'other'
    values[name].append(best);values['all'].append(best)
for name in ['all','Qanat','Gewan','Medina','other']:
 a=sorted(values[name]); n=len(a)
 if n: print(f'{name}: samples={n} p50={a[n//2]:.1f}m p95={a[min(n-1,int(n*.95))]:.1f}m max={a[-1]:.1f}m within60={sum(d<=60 for d in a)/n:.2%}')
