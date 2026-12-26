#!/usr/bin/env python3
"""Choose new drives from the uncovered public road sample.

From the repository root, run check-lanes.sh --all first. Supply the folder
with the 30 WASM endurance logs as --base. No movement, lane choices or
collisions are scripted after selecting a pin and entering plain P mode.
An explicit --pins file replays a previous series independently of planning.
"""
import argparse
import csv
import json
import math
from pathlib import Path
import subprocess

import numpy as np
from scipy.spatial import cKDTree

from web_coverage import ROOT, read, roads, samples, neighbours


def new_places(lane_dir, points, ids):
    rows = {int(r["path"]): r for r in read(lane_dir / "public.csv")}
    # Use the spacing and heading on successfully driven lines for the
    # *start hint*. The actual pose is fitted afresh by Motion::spawnNear.
    lanes = {i for i,r in rows.items() if r["kind"]=="lane" and r["result"]=="passed" and int(r["way"]) in ids}
    raw = np.loadtxt(lane_dir/"public-paths.csv", delimiter=",", skiprows=1, usecols=(0,1,3))
    parts = np.split(raw,np.nonzero(np.diff(raw[:,0]))[0]+1)
    lines = {int(p[0,0]): p[:,1:] for p in parts if int(p[0,0]) in lanes and len(p)>=3}
    paths = {(r["edge"],r["lane"]): i for i,r in rows.items() if i in lines}
    nexts = {}
    for row in rows.values():
        if row["kind"]!="turn" or row["result"]!="passed" or row["tight"]=="1":
            continue
        a=paths.get((row["edge"],row["lane"]))
        b=paths.get((row["targetEdge"],row["targetLane"]))
        if a and b:
            nexts.setdefault(a,[]).append(b)
    tree = cKDTree(points)
    near = {}
    for i,p in lines.items():
        near[i] = {k for group in tree.query_ball_point(p[::3],9.4) for k in group}
    places = {}
    for idx,p in lines.items():
        if len(p)<8: continue
        start = min(7,len(p)//4)
        x,z = p[start]
        dx,dz = p[min(len(p)-1,start+5)]-p[max(0,start-2)]
        if dx*dx+dz*dz<.001: continue
        # Estimate where staying on the most aligned outgoing lane would
        # take us. Only observations of real drives can earn coverage.
        ids_seen,area=set(),set()
        metres=0
        i=idx
        while i not in ids_seen and metres<610:
            ids_seen.add(i)
            area.update(near[i])
            metres+=float(rows[i]["metres"])
            if not nexts.get(i): break
            delta=lines[i][-1]-lines[i][-min(6,len(lines[i]))]
            def bend(k):
                a=lines[k][min(5,len(lines[k])-1)]-lines[k][0]
                return float(a@delta)/max(.00001,np.linalg.norm(a)) + .05*(rows[k]["way"]==rows[i]["way"])
            i=max(nexts[i],key=bend)
        places[idx] = (dict(x=round(float(x),4),z=round(float(z),4),yaw=round(math.atan2(dx,-dz),6)),
                       np.array(sorted(near[idx]),int),np.array(sorted(area),int))
    return places


def track(path, duration):
    p = np.loadtxt(path,delimiter=",",skiprows=1,usecols=(1,3))
    if len(p)!=duration:
        raise ValueError("Trace length does not match "+str(path))
    return samples(p)[0]


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("dir",type=Path)
    ap.add_argument("--base",type=Path,required=True)
    ap.add_argument("--lanes",type=Path,default=Path("build/review"))
    ap.add_argument("--seed",type=int,default=12345)
    ap.add_argument("--seconds",type=int,default=120)
    ap.add_argument("--goal",type=float,default=99.)
    ap.add_argument("--limit",type=int,default=250)
    ap.add_argument("--pins",type=Path)
    args=ap.parse_args()
    args.dir.mkdir(exist_ok=True,parents=True)
    selected=[(i,p[f],w[f]) for i,p,w,_,f in roads() if f.any()]
    points=np.concatenate([p for _,p,_ in selected])
    weight=np.concatenate([w for _,_,w in selected])
    base=[track(path,1660) for path in sorted(args.base.glob("*-1-*.csv"))]
    if len(base)!=30: raise ValueError("Expected 30 complete baseline drives")
    seen=neighbours(np.concatenate(base),points)
    coverage=lambda: 100*weight[seen].sum()/weight.sum()
    print("Starting coverage",round(coverage(),3),"percent",flush=True)
    if args.pins:
        pins=list(read(args.pins))
        places={}
    else:
        places=new_places(args.lanes,points,{i for i,_,_ in selected})
    report=args.dir/"drives.csv"
    previous=list(read(report)) if report.is_file() else []
    for row in previous:
        if int(row["seed"])!=args.seed: raise ValueError("Seed mismatch")
        if row["status"]=="clean":
            seen|=neighbours(track(args.dir/(row["id"]+".csv"),int(row["seconds"])),points)
        places.pop(int(row["hint"]),None)
    with subprocess.Popen(["node","web/tests/explore.mjs",str(args.dir.resolve()),str(args.seed)],
                          stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,cwd=ROOT) as child:
        try:
            for idx in range(len(previous),len(pins) if args.pins else args.limit):
                if args.pins:
                    hint = int(pins[idx]["hint"])
                    pin={k:float(pins[idx][k]) for k in ("x","z","yaw")}
                    pin["seconds"]=int(pins[idx]["seconds"])
                else:
                    if coverage()>=args.goal: break
                    left=weight*~seen
                    def score(key):
                        _,a,b=places[key]
                        start=left[a].sum()
                        return float(start+.64*left[b].sum()) if start>1 else 0.
                    if not places: break
                    hint=max(places,key=score)
                    if score(hint)<=0: break
                    pin=places.pop(hint)[0]
                    pin["seconds"]=args.seconds
                pin["id"]=idx+1
                child.stdin.write(json.dumps(pin)+"\n")
                child.stdin.flush()
                note=json.loads(child.stdout.readline())
                note.update(seed=args.seed,hint=hint)
                before=coverage()
                # Keep cul-de-sacs separate from traffic holds. Only uninterrupted,
                # incident-free samples contribute to this coverage estimate.
                status="incident" if note["hits"] or note["offTicks"] or note["contacts"] else (
                    "terminal" if note["terminal"] else "held" if note["stop"]>=60 else "clean")
                if status=="clean":
                    seen|=neighbours(track(args.dir/(str(idx+1)+".csv"),pin["seconds"]),points)
                note.update(status=status,gain=round((coverage()-before)*weight.sum()/100,3),
                            nearby=round(coverage(),4))
                print("Drive",idx+1,"from",hint,status,round(note["metres"],1),"m, added",
                      note["gain"],"m,",note["nearby"],"percent",flush=True)
                with report.open("a",newline="") as out:
                    writer=csv.DictWriter(out,list(note),lineterminator="\n")
                    if idx==0: writer.writeheader()
                    writer.writerow(note)
        finally:
            child.stdin.close()
    if child.returncode: raise RuntimeError("Replay failed")


if __name__=="__main__":
    main()
