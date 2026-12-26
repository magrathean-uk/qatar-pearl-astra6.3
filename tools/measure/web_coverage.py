#!/usr/bin/env python3
"""Road review using the same denominator and 0.75 m sampling as Coverage.md.

Run after check-lanes.sh and check-lanes.sh --all. The optional --wasm
argument reads the independent web/tests/endurance.mjs trace directory.
Requires NumPy and SciPy. Always keep independent drives and lanes separate.
"""
import argparse
import csv
import math
from collections import Counter, defaultdict
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs" / "continuation"
EXTERNAL = {1034237764, 1034237765, 1050980426, 901746793, 901759315, 1050980418, 1122246704}
EXCLUDE_ACCESS = {"private", "no", "customers"}


def read(path):
    with path.open(encoding="utf-8-sig") as f:
        yield from csv.DictReader(f)


def save(path, header, rows):
    with path.open("w", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        writer.writerow(header.split())
        writer.writerows(rows)


def samples(xz, group=None):
    """Return midpoint positions and represented lengths without joining traces."""
    start = xz[:-1]
    d = xz[1:] - start
    length = np.linalg.norm(d, axis=1)
    keep = length > 0
    if group is not None:
        keep &= group[:-1] == group[1:]
    parts = np.ceil(length[keep] / 0.75).astype(np.int64)
    count = int(parts.sum())
    ids = np.repeat(np.arange(len(parts)), parts)
    piece = np.arange(count) - (np.cumsum(parts) - parts)[ids]
    centres = start[keep][ids] + d[keep][ids] * ((piece + 0.5) / parts[ids])[:, None]
    return centres, (length[keep] / parts)[ids]


def roads():
    for raw in (ROOT / "assets/pearl.map").read_text().split("\nW ")[1:]:
        way, points, *lines = raw.strip().splitlines()
        tags = dict(line.split("\t", 1) for line in lines if "\t" in line)
        if tags.get("pearl") != "road":
            continue
        key, closed, *_ = map(int, way.split())
        xz = np.array(list(map(float, points.split()[1:]))).reshape(-1, 2)
        if closed:
            xz = np.concatenate((xz, xz[:1]))
        where, length = samples(xz)
        x, z = where.T
        island = (x > -1775) & (z >= -1200) & ((x >= -925) | (z >= -680)) & (key not in EXTERNAL)
        public = island & (tags.get("highway") != "service") & (tags.get("access") not in EXCLUDE_ACCESS)
        yield key, where, length, island, public


def baseline():
    traces = defaultdict(list)
    for row in read(DOCS / "evidence/Tracks.csv"):
        traces[row["platform"], row["start"], row["seed"]].append(
            (float(row["x_east_m"]), float(row["z_south_m"])))
    return np.concatenate([samples(np.array(trace))[0] for trace in traces.values()])


def neighbours(traces, road):
    return cKDTree(traces).query(road, distance_upper_bound=10.0000001)[0] <= 10


def review(directory, name):
    final = {int(r["path"]): r for r in read(directory / (name + ".csv"))}
    trace = np.loadtxt(directory / (name + "-paths.csv"), delimiter=",", skiprows=1)
    ids = set(trace[:, 0].astype(int))
    passed = {key for key, row in final.items() if row["result"] == "passed"}
    if ids != passed:
        raise ValueError("Incomplete or mixed lane trace")
    for kind in ("lane", "turn"):
        print(name, kind, dict(Counter(row["result"] for row in final.values() if row["kind"] == kind)))
    lane_ids = [i for i in passed if final[i]["kind"] == "lane"]
    selected = trace[np.isin(trace[:, 0], lane_ids)]
    return list(final.values()), samples(selected[:, [1, 3]], selected[:, 0])[0]


def priority_checks(directory, records):
    keys = [r for r in read(DOCS / "Pearl-road-audit.csv") if r["First review group"] in {"A", "B", "C", "D"}]
    if len(keys) != 65:
        raise ValueError("Expected 65 priority ways")
    result = []
    for row in keys:
        way = row["OSM ID"]
        paths = [r for r in records if r["kind"] == "lane" and r["way"] == way]
        turns = [r for r in records if r["kind"] == "turn" and way in {r["way"], r["targetWay"]}]
        def failures(items):
            return "|".join(r["path"] + " " + r["result"] for r in items if r["result"] != "passed")
        result.append([row["First review group"], way, row["Street name"], row["Access tag"],
                       row["One way tag"], row["Bridge tag"], row["Tunnel tag"],
                       "|".join(sorted(set(r["layer"] or "untagged" for r in paths))),
                       sum(r["direction"] == "forward" for r in paths),
                       sum(r["direction"] == "reverse" for r in paths),
                       sum(r["result"] == "passed" for r in paths), failures(paths),
                       len(turns), sum(r["result"] == "passed" for r in turns), failures(turns)])
    save(directory / "priority-ways.csv",
         "group osm_way street access one_way bridge tunnel layer forward reverse lanes_passed lane_failures turns turns_passed turn_failures",result)
    print("Priority ways with paths", sum(r[8]+r[9]>0 for r in result), "of", len(keys))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dir", type=Path, nargs="?", default=ROOT / "build/review")
    parser.add_argument("--wasm", type=Path)
    parser.add_argument("--explore", type=Path, action="append", default=[],
                        help="Map-pin drive logs. Require 120 Hz zero hits, contacts and off-road time.")
    args = parser.parse_args()
    priority, _ = review(args.dir, "priority")
    priority_checks(args.dir, priority)
    public, lane_points = review(args.dir, "public")
    roads_by_way = list(roads())
    ids = np.concatenate([np.full(len(p),key) for key,p,*_ in roads_by_way])
    path, weight, island, filtered = [np.concatenate(group) for group in zip(*(row[1:] for row in roads_by_way))]
    scopes = [np.ones(len(weight), bool), island, filtered]
    sets = {"archived": neighbours(baseline(),path), "lanes": neighbours(lane_points,path)}
    if args.wasm:
        traces = []
        for file in sorted(args.wasm.glob("*-1-*.csv")):
            point = np.loadtxt(file,delimiter=",",skiprows=1,usecols=(1,3))
            if len(point) != 1660:
                raise ValueError("Expected 1,660 seconds in " + str(file))
            traces.append(samples(point)[0])
        print("WASM journeys",len(traces))
        sets["wasm"]=neighbours(np.concatenate(traces),path)
    extra=[]
    for directory in args.explore:
        drives=list(read(directory/"drives.csv"))
        print("Exploration",directory,dict(Counter(r["status"] for r in drives)))
        for row in drives:
            if row["status"]!="clean": continue
            if any(int(row[key]) for key in ("offTicks","hits","contacts")) or float(row["stop"])>=60:
                raise ValueError("Mislabelled drive "+row["id"])
            point=np.loadtxt(directory/(row["id"]+".csv"),delimiter=",",skiprows=1,usecols=(1,3))
            if len(point)!=int(row["seconds"]) or len(point)<60:
                raise ValueError("Incomplete drive "+row["id"])
            extra.append(samples(point)[0])
    if extra:
        sets["extra"]=neighbours(np.concatenate(extra),path)
        if args.wasm:
            sets["live"]=sets["extra"]|sets["wasm"]
    sets["union"]=np.logical_or.reduce(list(sets.values()))
    rows = []
    for name,mask in zip(["whole", "island", "filtered"],scopes):
        total=math.fsum(weight[mask])
        for trial,near in sets.items():
            length=math.fsum(weight[mask & near])
            print(f"{name:9} {trial:9} {length/1000:8.3f} / {total/1000:8.3f} km {100*length/total:6.2f}%")
            rows.append([name,trial,f"{total:.6f}", f"{length:.6f}",f"{100*length/total:.4f}"])
    save(args.dir / "coverage-summary.csv","scope measure centreline_m nearby_m percent",rows)
    per_way=[]
    for key in np.unique(ids):
        mask = (ids == key) & filtered
        if mask.any():
            per_way.append([key,round(weight[mask].sum(),4)]+[round(weight[mask & near].sum(),4) for near in sets.values()])
    save(args.dir / "filtered-ways.csv","osm_way metres "+" ".join(sets.keys()),per_way)


if __name__ == "__main__":
    main()
