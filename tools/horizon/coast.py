#!/usr/bin/env python3
"""Bake the Pearl's surrounding shore and low skyline. See docs/FarCoast.md.

Asset pipeline only. Use the survey venv and the same wide PBF as survey.py.
Data © OpenStreetMap contributors, ODbL 1.0, Geofabrik GCC 2026-12-11.
"""
import argparse
from collections import Counter, defaultdict
import hashlib
import math
from pathlib import Path
import sys

import shapely as shp
from shapely.geometry import LineString, Point, Polygon, box

ROOT = Path(__file__).resolve().parents[2]
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / 'tools'))
import survey

SOURCE = '6a78c4a05bb895694b3e7d6401da6a500c100453848c243b72b61b5ac0283fa2'
MAIN = box(*survey.MAIN)
WIDE = box(-8000, -8200, 7500, 9400)
RADIUS, TILE, TRANSITION = 16000, 1600, 32
SEA = box(-RADIUS, -RADIUS, RADIUS, RADIUS)
# Short transition from the dropped far mesh on the chart to full land height.
JOIN = MAIN.buffer(TRANSITION, join_style='mitre')


class Survey(survey.Collect):
    """Keep the complete coast ways referenced by relations, even beyond WIDE."""
    def node(self, n):
        pass

    def way(self, w):
        if w.tags.get('natural') == 'coastline':
            super().way(w)

    def area(self, a):
        t = a.tags
        if ('building' in t or t.get('natural') == 'water' or
                t.get('waterway') in ('riverbank', 'canal', 'dock') or
                t.get('landuse') in ('basin', 'reservoir')):
            super().area(a)


def chart():
    # Use the actual registered rings, cropped roads and way/relation identities.
    with (ROOT / 'assets/pearl.map').open(encoding='utf8') as f:
        for line in f:
            if not line.startswith('W '):
                continue
            _, oid, _, _, n = line.split()
            coords = iter(map(float, next(f).split()[1:]))
            pts = list(zip(coords, coords))
            tags = dict(next(f).rstrip('\n').split('\t', 1) for _ in range(int(n)))
            yield int(oid), pts, tags


def occupied(ways):
    used, keep, mainland = set(), [], []
    for oid, pts, t in ways:
        k = t['pearl']
        if k == 'land' and t['pearl:mainland'] == 'yes':
            mainland.append(Polygon(pts))
        elif k in ('building', 'buildingpart', 'skyline'):
            used.add((t['osm'], oid))
            keep.append(Polygon(pts).buffer(1.5))
        elif k in ('road', 'path', 'barrier', 'tree_row', 'line', 'rail') and len(pts) > 1:
            margin = 12 if k == 'road' else 3
            keep.append(LineString(pts).buffer(float(t.get('pearl:width', 0)) / 2 + margin))
        elif k in ('tree', 'signal', 'lamp', 'point'):
            keep.append(Point(pts[0]).buffer(6))
        elif k in ('beach', 'water', 'plaza'):
            keep.append(Polygon(pts).buffer(3))
        elif k == 'area':
            planted = (t.get('leisure') in ('park', 'garden', 'pitch') or
                       t.get('landuse') in ('grass', 'flowerbed', 'village_green', 'recreation_ground') or
                       t.get('natural') in ('wood', 'scrub'))
            p = Polygon(pts)
            # Landscape.cpp places vegetation only on plots up to 90,000 m².
            if (planted and p.area <= 90000) or t.get('amenity') == 'parking':
                keep.append(p.buffer(5))
    for x, z, radius in survey.KEEP_CIRCLES:
        keep.append(Point(x, z).buffer(radius + 25))
    return used, shp.STRtree(keep), shp.union_all(mainland)


def geography(data, ways):
    land, _ = survey.land_polygons(data.coast, SEA)
    lakes, buildings = [], []
    for oid, kind, geom, t in data.areas:
        p = survey.proj_geom(geom)
        if not p.is_valid:
            p = p.buffer(0)
        if 'building' in t:
            buildings.append((oid, kind, p, t))
        elif (t.get('water') not in ('wastewater', 'pool', 'reflecting_pool') and
              t.get('leisure') != 'swimming_pool' and t.get('amenity') != 'fountain' and
              (p.area >= 100 or t.get('water') == 'canal')):
            lakes.append(p)
    # Subtract the chart BEFORE simplification to retain the exact frame crossings.
    outer = shp.union_all(land).difference(MAIN).difference(shp.union_all(lakes))
    cm = shp.set_precision(outer, .01)
    coast = cm.simplify(1.5, preserve_topology=True)
    inside = shp.union_all([Polygon(p) for _, p, t in ways if t['pearl'] == 'land'])
    if not coast.is_valid or coast.intersection(MAIN).area != 0 or not (
            coast.intersection(MAIN.boundary).equals(inside.intersection(MAIN.boundary))):
        raise ValueError('coast no longer meets the registered map')
    full = shp.union_all([coast, inside])
    towers = [Polygon(p) for _, p, t in ways if t['pearl'] == 'skyline']
    if len(towers) != 115 or not all(full.covers(t) for t in towers):
        raise ValueError('survey no longer supports every skyline footprint')
    print(f'{len(towers)} skyline rings grounded, {len(shp.get_parts(coast))} land faces, '
          f'{coast.area / 1e6:.5f} km² outside chart')
    return coast, buildings


def visible(x, z, area, height):
    # Retain small buildings on the approach and around the two tower groups.
    if area < 120:
        return False
    if -4600 < x < -1400 and -4400 < z < 2800:
        return True
    if -4500 < x < 0 and 2800 <= z < 6300:
        return area >= 180 or height >= 12
    if -5800 < x < -1100 and z <= -4400:
        return area >= 210 or height >= 12
    return area >= 1200 or height >= 20


def blocks(buildings, ways, coast):
    used, obstacles, mainland = occupied(ways)
    dry = shp.union_all([coast, mainland]).buffer(-1.5)
    shp.prepare(dry)
    skip = {'no', 'roof', 'hut', 'shed', 'carport', 'garage', 'garages', 'kiosk',
            'ruins', 'greenhouse', 'bridge', 'service', 'toilets'}
    candidates = []
    for oid, kind, geom, t in buildings:
        if ((kind, oid) in used or t['building'] in skip or t.get('location') == 'underground'
                or t.get('layer', '0').startswith('-')):
            continue
        height, base, _ = survey.building_heights(t)
        if base > 0 or not 3 <= height < survey.SKY_MIN_H:
            continue
        source = ('height' if survey.num(t.get('height')) or survey.num(t.get('building:height'))
                  else 'levels' if survey.num(t.get('building:levels')) else 'inferred')
        if source == 'inferred':
            # Cap the type defaults, especially small unmeasured hotels and offices.
            height = min(height, 12 if geom.area < 500 else 18)
            if height == 10:
                height = (7.5, 8.5, 10, 11)[oid % 4]
        for p in shp.get_parts(geom):
            if p.is_empty or not WIDE.covers(p):
                continue
            x, z = p.centroid.coords[0]
            if not visible(x, z, p.area, height):
                continue
            tol = min(5, max(1.25, math.hypot(x, z) * .00075))
            simple = p.simplify(tol)
            if not .8 * p.area <= simple.area <= 1.12 * p.area:
                simple = p.simplify(tol * .4)
            simple = shp.set_precision(simple, .1)
            if (simple.geom_type != 'Polygon' or simple.area < 100 or not dry.covers(simple)
                    or len(obstacles.query(simple, predicate='intersects'))):
                continue
            candidates.append((oid, simple, height, source))

    # Duplicated multipolygons, outline/part overlaps and simplification artefacts.
    # Prefer the higher measured outline. Omit coincident party walls.
    candidates.sort(key=lambda b: (b[3] == 'inferred', -b[2], -b[1].area, b[0]))
    index = shp.STRtree([b[1] for b in candidates])
    kept = set()
    for i, b in enumerate(candidates):
        if any(j in kept for j in index.query(b[1], predicate='dwithin', distance=.15)):
            continue
        kept.add(i)
        yield b


def centimetres(x, z):
    return round(x * 100), round(z * 100)


def frame_edge(a, b, frame):
    x0, z0, x1, z1 = (int(f * 100) for f in frame.bounds)
    return ((a[0] == b[0] and a[0] in (x0, x1) and z0 <= min(a[1], b[1]) <= max(a[1], b[1]) <= z1)
            or (a[1] == b[1] and a[1] in (z0, z1) and x0 <= min(a[0], b[0]) <= max(a[0], b[0]) <= x1))


def mesh(p, ground):
    # Constrained triangles keep canals, courtyards and bays empty. The bit on
    # each directed edge selects only the exterior wall, never a tile seam.
    points, boundary = {}, set()
    for ring in [p.exterior, *p.interiors]:
        path = [centimetres(*pt) for pt in ring.coords]
        for a, b in zip(path, path[1:]):
            points.setdefault(a, len(points))
            if ground and (any(frame_edge(a, b, frame) for frame in (MAIN, JOIN, SEA)) or
                           any(a[k] == b[k] and a[k] % (100 * TILE) == 0 for k in (0, 1))):
                continue
            boundary.add(tuple(sorted((a, b))))
    triangles = []
    for tri in shp.constrained_delaunay_triangles(p).geoms:
        a, b, c, _ = (centimetres(*pt) for pt in tri.exterior.coords)
        if tri.exterior.is_ccw:  # +z south, clockwise in x,z faces up
            b, c = c, b
        mask = sum(1 << j for j, edge in enumerate(((a, b), (b, c), (c, a)))
                   if tuple(sorted(edge)) in boundary)
        triangles.append((points[a], points[b], points[c], mask))
    if len(triangles) != len(points) + 2 * len(p.interiors) - 2:
        raise ValueError(f'failed triangulation at {p.bounds}')
    return points, triangles


def bake(coast, infill):
    tiles = defaultdict(list)
    ground = (coast.intersection(JOIN), coast.difference(JOIN))
    for x in range(-RADIUS, RADIUS, TILE):
        for z in range(-RADIUS, RADIUS, TILE):
            tile = box(x, z, x + TILE, z + TILE)
            for layer in ground:
                for p in shp.get_parts(shp.intersection(layer, tile, grid_size=.01)):
                    if p.geom_type == 'Polygon' and p.area:
                        tiles[x, z].append((p, 0, 0))
    for oid, p, height, _ in infill:
        x, z = p.centroid.coords[0]
        cell = (math.floor(x / TILE) * TILE, math.floor(z / TILE) * TILE)
        tiles[cell].append((p, round(height * 10), (oid ^ (oid >> 12)) & 255))
    cells, patches, coords, faces = [], [], [], []
    for (x, z), parts in sorted(tiles.items()):
        cx, cz = x + TILE // 2, z + TILE // 2
        cells.append((cx, cz, len(parts)))
        for poly, height, seed in parts:
            points, triangles = mesh(poly, height == 0)
            patches.append((len(points), len(triangles), height, seed))
            coords.extend((a - cx * 100, b - cz * 100) for a, b in points)
            faces.extend(triangles)
    return cells, patches, coords, faces


def array(name, kind, rows):
    yield f'inline constexpr {kind} {name}[] = {{'
    line = ''
    for row in rows:
        token = '{' + ','.join(map(str, row)) + '},'
        if len(line) + len(token) > 116:
            yield line
            line = ''
        line += token
    yield line
    yield '};'


def generate(pbf):
    if hashlib.sha256(pbf.read_bytes()).hexdigest() != SOURCE:
        raise ValueError('expected the 11 December 2026 pearl-wide.osm.pbf')
    data = Survey()
    data.apply_file(str(pbf), locations=True, idx='flex_mem')
    ways = list(chart())
    coast, buildings = geography(data, ways)
    infill = list(blocks(buildings, ways, coast))
    print(len(infill), 'infill buildings', dict(Counter(b[3] for b in infill)))
    cells, patches, coords, faces = bake(coast, infill)
    print(len(cells), 'tiles,', len(coords), 'cap vertices,', len(faces), 'cap triangles')
    west, north, east, south = map(int, survey.MAIN)
    lines = ['// Generated by tools/horizon/coast.py. Do not edit.',
             '// © OpenStreetMap contributors, ODbL 1.0, Geofabrik GCC 2026-12-11.',
             '// https://www.openstreetmap.org/copyright',
             '#pragma once', '#include <cstdint>', 'namespace pearl::farcoast::data {',
             f'inline constexpr int west = {west}, north = {north}, east = {east}, south = {south};',
             f'inline constexpr int transition = {TRANSITION};',
             'struct Tile { int16_t x, z; uint16_t patches; };',
             'struct Patch { uint16_t points, faces, heightDm; uint8_t seed; };',
             'struct PointCm { int32_t x, z; };',
             'struct Face { uint16_t a, b, c; uint8_t walls; };',
             *array('tiles', 'Tile', cells), *array('patches', 'Patch', patches),
             *array('points', 'PointCm', coords), *array('faces', 'Face', faces),
             '}  // namespace pearl::farcoast::data', '']
    return '\n'.join(lines)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('survey', type=Path)
    parser.add_argument('--check', action='store_true', help='compare without writing')
    args = parser.parse_args()
    out = ROOT / 'src/CoastData.hpp'
    result = generate(args.survey).encode('utf8')
    if args.check:
        if out.read_bytes() != result:
            raise SystemExit('CoastData.hpp differs from the survey')
        print('CoastData.hpp matches')
    else:
        out.write_bytes(result)
