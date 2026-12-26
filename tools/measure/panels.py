#!/usr/bin/env python3
"""Project the physical sign edges through the locked Al Safliya lens.

Coordinates are pixels at 1280 x 720 with (0,0) at the upper left.
The second lane is a generated control, never included as a film match.
"""
from collections import defaultdict
import csv
import math
from pathlib import Path
import sys

source = Path("docs/continuation")
directory = Path(sys.argv[1]) if len(sys.argv)>1 else Path("build/panels")
poses = {}
for line in (source/"cameras/dawnGate36.txt").read_text().splitlines():
    if not line.startswith("Q_"):
        continue
    row = line.split()
    off = row.index("--eye")+1
    poses[int(row[0][2:-4])] = (*map(float,row[off:off+5]),float(row[row.index("--vfov")+1]))

def read(path):
    with path.open(encoding="utf-8-sig") as f:
        yield from csv.DictReader(f)

mesh = defaultdict(list)
for row in read(directory/"mesh.csv"):
    mesh[row["face"]].append(tuple(float(row[k]) for k in "xyz"))
for name in ("board","districts","exit"):
    if len(mesh[name])!=4:
        raise ValueError(f"Missing corners for {name}")

film = {}
for r in read(source/"evidence/Entrance-alignment.csv"):
    film[int(r["frame"]),"board"] = tuple(float(r["film_"+k+"_px"]) for k in "xywh")
for r in read(source/"evidence/Gantry-alignment.csv"):
    film[int(r["frame"]),r["face"]] = (float(r["film_x"]),float(r["film_y"]))

def adjacent(pose):
    # Segment 2-3 of the surveyed way 618291767. The film car is in
    # the left lane. Translate normally to the opposite 3.30 m lane.
    x,y,z,*angles=pose
    length=math.hypot(177,45.04)
    rx,rz=-45.04/length,177/length
    d=(x+2144.57)*rx+(z+318.37)*rz
    assert -3.30<d<0
    return (x+(1.65-d)*rx,y,z+(1.65-d)*rz,*angles)

def project(points,pose,lens=0,roll=0):
    x,y,z,a,b,fov = pose
    focal = 360/math.tan(math.radians(fov+lens)*.5)
    sa,ca = math.sin(math.radians(a)),math.cos(math.radians(a))
    sb,cb = math.sin(math.radians(b)),math.cos(math.radians(b))
    sr,cr = math.sin(math.radians(roll)),math.cos(math.radians(roll))
    result = []
    for u,v,w in points:
        forward = (u-x)*sa-(w-z)*ca
        right = (u-x)*ca+(w-z)*sa
        up = (v-y)*cb-forward*sb
        depth = forward*cb+(v-y)*sb
        if depth<=0:
            raise ValueError("A corner has moved behind the eye")
        result.append((640+focal*(cr*right+sr*up)/depth,360-focal*(cr*up-sr*right)/depth))
    return result

def extent(corners):
    x,y = zip(*corners)
    return ((max(x)+min(x))*.5,(max(y)+min(y))*.5,max(x)-min(x),max(y)-min(y))

def save(file,columns,rows):
    with (directory/file).open("w",newline="") as f:
        w=csv.writer(f)
        w.writerow(columns.split())
        for row in rows:
            w.writerow([round(z,3) if isinstance(z,float) else z for z in row])

def mean(a):
    return sum(a)/len(a)

alignment,corners,variants,shots = [],[],[],[]
for (frame,face),measured in sorted(film.items()):
    for label,pose in [("film",poses[frame]),("right",adjacent(poses[frame]))]:
        projected = project(mesh[face],pose)
        x,y,w,h = extent(projected)
        error = math.dist((x,y),measured[:2]) if label=="film" else None
        alignment.append((frame,label,face,x,y,w,h,error))
        points = [(face,projected)]
        if face=="districts":
            points.append(("foot",project(mesh["foot"],pose)))
        for name,pts in points:
            corners.extend((frame,label,name,i+1,u,v, int(0<=u<1280 and 0<=v<720)) for i,(u,v) in enumerate(pts))
        if face!="exit":
            a,b,c,yaw,pitch,fov=pose
            shots.append(f"Q_{frame}-{label}.png --eye {a:.5f} {b} {c:.5f} {yaw} {pitch} --vfov {fov} --time 3")
for lens in [-1.,-.5,0,.5,1.]:
    for roll in [-.5,0,.5]:
        centre,width,height,gantry = [],[],[],[]
        for (frame,face),measured in film.items():
            pts=project(mesh[face],poses[frame],lens=lens,roll=roll)
            x,y,w,h = extent(pts)
            err=math.dist((x,y),measured[:2])
            if face=="board":
                centre.append(err)
                width.append(w/measured[2]-1)
                height.append(h/measured[3]-1)
            else:
                gantry.append(err)
        variants.append((lens,roll,mean(centre),100*mean(width),100*mean(height),mean(gantry)))
        if lens==0 and roll==0:
            print("Board centre %.2f px, width %+.2f%%, height %+.2f%%, gantry centres %.2f px" % variants[-1][2:])
print("Board height error range %.2f%% to %.2f%%" % (min(v[4] for v in variants),max(v[4] for v in variants)))
save("faces.csv","frame viewpoint face centre_x centre_y width height centre_error_px",alignment)
save("corners.csv","frame viewpoint face corner x y in_frame",corners)
save("lens.csv","delta_vfov_deg roll_deg board_error_px width_pct height_pct gantry_error_px",variants)
(directory/"views.txt").write_text("\n".join(shots)+"\n")
