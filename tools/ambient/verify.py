#!/usr/bin/env python3
"""Check full-field size and metadata before installing a fetched ground-light asset."""
import os, struct, sys
if len(sys.argv)!=2: raise SystemExit('usage: verify.py field.pgl')
p=sys.argv[1]
with open(p,'rb') as f:
    data=f.read(64)
if len(data)!=64: raise SystemExit('truncated header')
magic,version,w,h,layers,flags,x,z,cell,base,step,*_=struct.unpack('<8s5I5f4I',data)
if (magic!=b'PGRLIT01' or version!=1 or (w,h)!=(12500,6680) or
    (x,z,cell,base,step)!=(-2700.,-1640.,.5,-12.,.125) or
    layers & ~127 or flags & ~3 or bool(flags&1)!=(layers!=127) or
    os.path.getsize(p)!=64+w*h*2):
    raise SystemExit('invalid full-field header or size')
print(f'valid full field: {w}x{h}, layers={layers}, partial={bool(flags&1)}, trial={bool(flags&2)}, bytes={os.path.getsize(p)}')
