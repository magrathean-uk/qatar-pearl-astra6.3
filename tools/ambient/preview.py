#!/usr/bin/env python3
"""Visualise a small field window; pink denotes no represented receiver."""
import math,mmap,struct,sys
from PIL import Image
if len(sys.argv)!=6: raise SystemExit('usage: preview.py field.pgl output.png center_x center_z metres')
path,out=sys.argv[1:3];cx,cz,metres=map(float,sys.argv[3:]);
with open(path,'rb') as f:
 h=struct.unpack('<8s5I5f4I',f.read(64));magic,ver,w,hh,layers,flags,x0,z0,cell,base,step,*_=h
 if magic!=b'PGRLIT01' or ver!=1: raise SystemExit('unsupported file')
 side=int(round(metres/cell)); sx=int(math.floor((cx-metres/2-x0)/cell));sz=int(math.floor((cz-metres/2-z0)/cell))
 if side<1 or side>2048 or sx<0 or sz<0 or sx+side>w or sz+side>hh:raise SystemExit('window outside bounds or larger than 2048 texels')
 m=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ);rgb=bytearray(side*side*3);valid=0;total=0;lo=255
 for y in range(side):
  row=m[64+2*((sz+y)*w+sx):64+2*((sz+y)*w+sx+side)]
  for x in range(side):
   r,g=row[2*x:2*x+2];q=3*(y*side+x)
   if g: rgb[q:q+3]=bytes((r,r,r));valid+=1;total+=r;lo=min(lo,r)
   else: rgb[q:q+3]=b'\xff\xd2\xdc'
 m.close()
im=Image.frombytes('RGB',(side,side),bytes(rgb));im.resize((min(1024,side*4),)*2,Image.Resampling.NEAREST).save(out)
print(f'valid={valid}/{side*side}, visibility_min={lo if valid else None}, visibility_mean={total/valid if valid else None}, layers={layers}, flags={flags}')
