#!/usr/bin/env python3
"""Stage 2 of the map survey: turn the small OSM extract into assets/pearl.map.

usage: survey.py <pearl-wide.osm.pbf> <out pearl.map> [report.json]
Asset pipeline only (pyosmium + shapely); the game reads the output with
src/Map.cpp. Coordinates follow docs/CONTRACT.md: origin 51.55 E 25.37 N,
+x east, +z south, metres, local WGS84 metres-per-degree at the origin.
Format and tag schema: docs/map.md. Data (c) OpenStreetMap contributors, ODbL."""
import sys, math, json, re
import osmium
import shapely
import shapely.prepared
from shapely.geometry import LineString, Polygon, MultiPolygon, Point, box
from shapely.ops import linemerge, unary_union, polygonize, split
from shapely import wkb as swkb

LON0, LAT0 = 51.55, 25.37
P = math.radians(LAT0)
MLAT = 111132.92 - 559.82 * math.cos(2 * P) + 1.175 * math.cos(4 * P)
MLON = 111412.84 * math.cos(P) - 93.5 * math.cos(3 * P)
def xz(lon, lat): return ((lon - LON0) * MLON, -(lat - LAT0) * MLAT)
def r2(v): return round(v, 2)

# MAIN world box in metres (x west..east, z north..south). Everything detailed
# lives here; mainland detail is further limited to MAINLAND_R of the entrance.
# The east edge reaches 3600 so the eastern tip (Isola Dana, Ras Saihan and its
# beaches) is whole. LEGACY_MAIN is the earlier 2600 crop: every way it would
# emit keeps its per-kind position, and ways only the wider box adds are
# appended after them, by id, at the end of their kind (docs/Isola.md).
MAIN = (-4200.0, -3300.0, 3600.0, 2300.0)
LEGACY_MAIN = (-4200.0, -3300.0, 2600.0, 2300.0)
MAINLAND_R = 1100.0
# Mainland detail is kept only inside these circles (x, z, radius): the Pearl
# interchange on Lusail Expressway plus ~1 km. Gewan Island (causeway-linked to
# The Pearl) is a free-standing land face, so it is kept whole anyway.
KEEP_CIRCLES = [(-2780.0, -330.0, MAINLAND_R)]
# District labels missing as OSM place nodes: (name, x, z, inferred).
SYNTH_PLACES = [('Gewan Island', -1330.0, -620.0, 'yes')]
DISTRICT_AREAS = ('Medina Centrale', 'Marsa Malaz', 'Marsa Arabia')
SKY_MIN_H = 90.0          # distant buildings at least this tall become skyline

DRIVE = {'motorway','trunk','primary','secondary','tertiary','unclassified','residential',
  'service','living_street','road','motorway_link','trunk_link','primary_link',
  'secondary_link','tertiary_link','busway'}
PATHS = {'footway','path','pedestrian','cycleway','steps','track','bridleway','corridor','platform'}
POINT_HW = {'traffic_signals','crossing','street_lamp','stop','give_way','bus_stop',
  'turning_circle','mini_roundabout','speed_camera','motorway_junction','traffic_calming'}
POI_KEYS = ('amenity','shop','tourism','leisure','historic','man_made','office','craft',
  'emergency','public_transport','railway','barrier','entrance','healthcare','sport','club')
DROP = re.compile(r'^(source|note|fixme|FIXME|created_by|check_date|survey|wikidata|wikipedia|'
  r'website|phone|email|contact:|opening_hours|addr:postcode|addr:country|brand:wikidata|'
  r'name:(?!en$|ar$)|old_name|alt_name:(?!en|ar)|official_name:(?!en|ar)|operator:wikidata|payment:|fuel:|diet:)')

def clean_tags(tags):
    return {k: v for k, v in tags if not DROP.match(k)}

def num(v):
    if not v: return None
    m = re.match(r'^\s*([0-9]+(?:[.,][0-9]+)?)\s*(m|ft|\')?\s*$', v)
    if not m: return None
    x = float(m.group(1).replace(',', '.'))
    return x * 0.3048 if m.group(2) in ('ft', "'") else x

def building_heights(t):
    h = num(t.get('height')) or num(t.get('building:height'))
    lv = num(t.get('building:levels'))
    roof = num(t.get('roof:height')) or 0
    if not h:
        if lv: h = lv * 3.4 + 1.0 + (num(t.get('roof:levels')) or 0) * 2.8
        else:
            b = t.get('building', t.get('building:part', 'yes'))
            h = {'house':7.5,'detached':7.5,'villa':8,'garage':3,'garages':3,'shed':3,'roof':5,
                 'kiosk':3.5,'hut':3,'carport':3,'service':4,'mosque':12,'apartments':24,
                 'hotel':30,'commercial':14,'retail':8,'office':30,'industrial':9,
                 'warehouse':10,'school':10,'construction':12,'parking':12}.get(b, 10.0)
            if t.get('pearl:distant'): h = max(h, 30)
    mh = num(t.get('min_height'))
    if mh is None:
        ml = num(t.get('building:min_level'))
        mh = ml * 3.4 + 1.0 if ml else 0.0
    if t.get('building') == 'roof' or t.get('building:part') == 'roof':
        mh = max(mh, h - 1.0) if h > 4 else mh
    if h <= mh: h = mh + 3.0
    return round(h, 1), round(mh, 1), round(roof, 1)

def road_profile(t):
    hw = t['highway']
    lanes = None
    try: lanes = int(float(t.get('lanes', '').split(';')[0]))
    except ValueError: pass
    oneway = t.get('oneway') == 'yes'
    if not lanes or lanes < 1:
        lanes = {'motorway':2,'trunk':2,'primary':2,'secondary':2,'tertiary':1}.get(hw.replace('_link',''), 1)
        if hw.endswith('_link'): lanes = 1
        if not oneway: lanes *= 2
        if hw in ('service',) and t.get('service') in ('parking_aisle','driveway','alley'):
            lanes = 1 if oneway else 2
    lw = {'motorway':3.65,'trunk':3.6,'primary':3.5,'secondary':3.4,'tertiary':3.3,
          'residential':3.1,'service':2.9,'living_street':2.8}.get(hw.replace('_link',''), 3.2)
    w = num(t.get('width')) or lanes * lw
    if t.get('service') in ('parking_aisle', 'driveway'): w = max(w, 5.0 if not oneway else 3.5)
    return lanes, round(w, 2), round(lw, 2)

class Collect(osmium.SimpleHandler):
    def __init__(s):
        super().__init__()
        s.wkb = osmium.geom.WKBFactory()
        s.coast, s.lines, s.areas, s.points = [], [], [], []
    def node(s, n):
        t = n.tags
        if not len(t): return
        keep = ('highway' in t and t['highway'] in POINT_HW) or t.get('natural') in ('tree','peak','beach') \
            or 'place' in t or any(k in t for k in POI_KEYS) or ('name' in t and len(t) > 1)
        if keep:
            s.points.append((n.id, n.location.lon, n.location.lat, clean_tags(t)))
    def way(s, w):
        t = w.tags
        coords = [(nd.lon, nd.lat) for nd in w.nodes if nd.location.valid()]
        if len(coords) < 2: return
        if t.get('natural') == 'coastline':
            s.coast.append((w.id, coords)); return
        hw = t.get('highway')
        linear = (hw in DRIVE or hw in PATHS) and t.get('area') != 'yes'
        if linear or 'barrier' in t or t.get('natural') in ('tree_row','cliff') or \
           t.get('man_made') in ('pier','breakwater','groyne','embankment') or 'railway' in t or 'waterway' in t:
            closed = w.is_closed() and len(coords) > 3
            s.lines.append((w.id, coords, closed, clean_tags(t)))
    def area(s, a):
        t = a.tags
        if not len(t): return
        try:
            g = swkb.loads(s.wkb.create_multipolygon(a), hex=True)
        except Exception:
            return
        s.areas.append((a.orig_id(), 'way' if a.from_way() else 'relation', g, clean_tags(t)))

def proj_geom(g):
    return shapely.transform(g, lambda c: [[(lon - LON0) * MLON, -(lat - LAT0) * MLAT] for lon, lat in c])

def no_holes(poly, depth=0):
    """Split a polygon with holes into hole-free pieces (cut through each hole)."""
    if poly.is_empty: return []
    if isinstance(poly, (MultiPolygon, shapely.GeometryCollection)):
        return [q for g in poly.geoms for q in no_holes(g, depth)]
    if not isinstance(poly, Polygon): return []
    if not poly.interiors or depth > 40: return [poly]
    hole = Polygon(poly.interiors[0])
    cx = hole.representative_point().x
    minx, miny, maxx, maxy = poly.bounds
    cut = LineString([(cx, miny - 1), (cx, maxy + 1)])
    parts = split(poly, cut)
    out = []
    for g in parts.geoms:
        out += no_holes(g, depth + 1)
    return out

def land_polygons(coast, clip):
    """Coastline (land on the left) -> closed land faces clipped to the box."""
    lines = [LineString([xz(*c) for c in cs]) for _, cs in coast]
    merged = linemerge(unary_union(lines))
    edges = unary_union([merged.intersection(clip), clip.boundary])
    faces = list(polygonize(edges))
    coastline = merged.intersection(clip)
    segs = []
    for g in getattr(coastline, 'geoms', [coastline]):
        if isinstance(g, LineString): segs.append(g)
    land = []
    for f in faces:
        votes = 0
        pts = [f.representative_point()]
        # extra probes inside the face near its boundary
        for d in (2.0, 6.0):
            inner = f.buffer(-d)
            if not inner.is_empty: pts.append(inner.representative_point())
        for p in pts:
            best = None
            for sg in segs:
                dd = sg.distance(p)
                if best is None or dd < best[0]: best = (dd, sg)
            if best is None: continue
            sg = best[1]
            pos = sg.project(p)
            a = sg.interpolate(max(0, pos - 0.5)); b = sg.interpolate(min(sg.length, pos + 0.5))
            q = sg.interpolate(pos)
            cr = (b.x - a.x) * (p.y - q.y) - (b.y - a.y) * (p.x - q.x)
            # projected y is +z (south); a left turn in lon/lat is a right turn in x,z
            votes += 1 if cr < 0 else -1
        if votes > 0: land.append(f)
    return land, faces

def ring_pts(ring, tol):
    r = shapely.simplify(LineString(ring.coords), tol) if tol else LineString(ring.coords)
    c = [(r2(x), r2(y)) for x, y in r.coords]
    if len(c) > 1 and c[0] == c[-1]: c = c[:-1]
    out = []
    for p in c:
        if not out or out[-1] != p: out.append(p)
    if len(out) > 2 and out[0] == out[-1]: out.pop()
    return out

def extract(h, MAIN):
    """All ways for one world box, unsorted. Tags are copied, so the same
    collected data can be extracted again for another box."""
    MAIN_BOX = box(MAIN[0], MAIN[1], MAIN[2], MAIN[3])
    out = []   # (id, closed, pts, tags)
    synth = [0]
    def emit(i, closed, pts, tags):
        if closed and len(pts) < 3: return
        if not closed and len(pts) < 1: return
        out.append((i, closed, pts, tags))

    land, faces = land_polygons(h.coast, MAIN_BOX)
    land_u = unary_union(land)
    # mainland = land face touching the west edge of MAIN with the largest area
    # mainland = every land face touching the MAIN frame (Lusail, Legtaifiya,
    # Katara side); The Pearl and its islands are free-standing faces
    frame = MAIN_BOX.exterior.buffer(0.5)
    edge = [f for f in land if f.intersects(frame)]
    mainland = unary_union(edge) if edge else Polygon()

    entr = Point(KEEP_CIRCLES[0][0], KEEP_CIRCLES[0][1])
    circles = [Point(x, z).buffer(r, 64) for x, z, r in KEEP_CIRCLES]
    keep_zone = unary_union([land_u.difference(mainland).buffer(60), *circles,
                             MAIN_BOX.difference(mainland.buffer(5))]).intersection(MAIN_BOX)
    keep_prep = shapely.prepared.prep(keep_zone)

    for k, f in enumerate(land):
        for piece in no_holes(f):
            pts = ring_pts(piece.exterior, 0.25)
            synth[0] += 1
            emit(synth[0], True, pts, {'pearl': 'land', 'osm': 'synthetic',
                 'pearl:mainland': 'yes' if f.intersects(frame) else 'no'})

    def zone_ok(geom):
        return MAIN_BOX.intersects(geom) and keep_prep.intersects(geom)

    # ---- linear features
    for i, cs, closed, t in h.lines:
        t = dict(t)
        pts = [xz(*c) for c in cs]
        hw = t.get('highway')
        if hw in DRIVE or hw in PATHS:
            if t.get('oneway') == '-1':
                pts.reverse(); t['oneway'] = 'yes'
            elif t.get('oneway') in ('true', '1'): t['oneway'] = 'yes'
            if (t.get('junction') in ('roundabout', 'circular') or hw in ('motorway',)) and 'oneway' not in t:
                t['oneway'] = 'yes'
            if hw in DRIVE:
                t['pearl'] = 'road'
                lanes, w, lw = road_profile(t)
                t['pearl:lanes'] = str(lanes); t['pearl:width'] = str(w); t['pearl:lane_width'] = str(lw)
            else:
                t['pearl'] = 'path'
                t['pearl:width'] = str(round(num(t.get('width')) or {'pedestrian':6,'steps':2.5,'track':3,'cycleway':2.5,'footway':2.0}.get(hw, 1.8), 2))
        elif 'barrier' in t: t['pearl'] = 'barrier'
        elif t.get('natural') == 'tree_row': t['pearl'] = 'tree_row'
        elif 'waterway' in t: t['pearl'] = 'waterway'
        elif 'railway' in t: t['pearl'] = 'rail'
        else: t['pearl'] = 'line'
        # clip to runs of vertices inside MAIN and the keep zone (vertex-exact, so
        # junction nodes stay shared)
        if closed:
            ls = Polygon(pts) if len(pts) >= 3 else None
            if ls is not None and ls.is_valid and keep_prep.contains(ls.centroid) and MAIN_BOX.contains(ls.centroid):
                pp = [(r2(x), r2(z)) for x, z in pts]
                if pp[0] == pp[-1]: pp = pp[:-1]
                t['osm'] = 'way'
                emit(i, True, pp, t)
            continue
        inside = [MAIN[0] <= x <= MAIN[2] and MAIN[1] <= z <= MAIN[3] and keep_prep.contains(Point(x, z)) for x, z in pts]
        run = []
        runs = []
        for p, ok in zip(pts, inside):
            if ok: run.append(p)
            elif run: runs.append(run); run = []
        if run: runs.append(run)
        for n, rr in enumerate(runs):
            pp = []
            for x, z in rr:
                q = (r2(x), r2(z))
                if not pp or pp[-1] != q: pp.append(q)
            if len(pp) < 2: continue
            tt = dict(t); tt['osm'] = 'way'
            if len(runs) > 1: tt['pearl:part'] = str(n)
            emit(i, False, pp, tt)

    # ---- areas
    for oid, kind, g, t in h.areas:
        t = dict(t)
        pg = proj_geom(g)
        if pg.is_empty: continue
        if not pg.is_valid: pg = pg.buffer(0)
        cen = pg.representative_point()
        b = t.get('building'); bp = t.get('building:part')
        cat = None
        if b and b != 'no': cat = 'building'
        elif bp and bp != 'no': cat = 'buildingpart'
        elif t.get('natural') in ('water',) or t.get('waterway') in ('riverbank','dock','canal') or \
             t.get('landuse') in ('basin','reservoir') or t.get('leisure') == 'swimming_pool' or t.get('amenity') == 'fountain':
            cat = 'water'
        elif t.get('natural') in ('beach','sand'): cat = 'beach'
        elif ((t.get('highway') in PATHS or t.get('highway') in DRIVE) and t.get('area') == 'yes') or t.get('area:highway'): cat = 'plaza'
        elif any(k in t for k in ('landuse','leisure','natural','amenity','man_made','place','tourism','parking','aeroway','golf','surface')):
            if t.get('natural') == 'coastline' or t.get('place') in ('city','town','state','country','region'): continue
            cat = 'area'
        if not cat: continue
        if cat in ('building', 'buildingpart'):
            hh, mh, roof = building_heights(t)
            inmain = MAIN_BOX.contains(cen) and keep_prep.contains(cen)
            if not inmain:
                if cat == 'buildingpart' or hh < SKY_MIN_H: continue
                cat = 'skyline'
            t['pearl:height'] = str(hh); t['pearl:min_height'] = str(mh)
            if roof: t['pearl:roof_height'] = str(roof)
            tol = 0.15 if cat != 'skyline' else 1.0
        else:
            if not zone_ok(cen):
                if not MAIN_BOX.intersects(pg): continue
                if cat in ('area','plaza','beach') and not keep_prep.intersects(pg): continue
            pg = pg.intersection(MAIN_BOX)
            tol = 0.3
        t['pearl'] = cat; t['osm'] = kind
        for piece in no_holes(pg):
            pts = ring_pts(piece.exterior, tol)
            if len(pts) < 3: continue
            emit(oid, True, pts, dict(t))
            if cat in ('building','buildingpart'): pass

    # ---- points
    for i, lon, lat, t in h.points:
        t = dict(t)
        x, z = xz(lon, lat)
        p = Point(x, z)
        if not MAIN_BOX.contains(p): continue
        if not keep_prep.contains(p) and 'place' not in t: continue
        hw = t.get('highway')
        if t.get('natural') == 'tree': t['pearl'] = 'tree'
        elif 'place' in t: t['pearl'] = 'place'
        elif hw in POINT_HW: t['pearl'] = 'signal' if hw == 'traffic_signals' else ('lamp' if hw == 'street_lamp' else 'point')
        else: t['pearl'] = 'point'
        t['osm'] = 'node'
        emit(i, False, [(r2(x), r2(z))], t)

    have = {o[3].get('name:en', o[3].get('name')) for o in out if o[3]['pearl'] == 'place'}
    for n, (nm, x, z, inf) in enumerate(SYNTH_PLACES):
        if nm not in have:
            emit(900000 + n, False, [(x, z)], {'pearl': 'place', 'place': 'quarter', 'name': nm, 'name:en': nm,
                 'osm': 'synthetic', 'pearl:inferred': inf}); have.add(nm)
    for oid, kind, g, t in h.areas:
        nm = t.get('name:en') or t.get('name')
        if nm in DISTRICT_AREAS and nm not in have:
            c = proj_geom(g).representative_point()
            emit(oid, False, [(r2(c.x), r2(c.y))], {'pearl': 'place', 'place': 'quarter', 'name': nm, 'name:en': nm,
                 'osm': kind, 'pearl:inferred': 'no'}); have.add(nm)
    return out, land, faces, mainland, land_u, entr

def main(src, dst, report=None):
    h = Collect()
    h.apply_file(src, locations=True, idx='flex_mem')
    print('coast', len(h.coast), 'lines', len(h.lines), 'areas', len(h.areas), 'points', len(h.points), flush=True)
    legacy = {(o[3]['pearl'], o[0]) for o in extract(h, LEGACY_MAIN)[0]}
    out, land, faces, mainland, land_u, entr = extract(h, MAIN)

    # deterministic order: land, water, area, plaza, beach, road, path, other lines, buildings, points.
    # Within a kind, ways the legacy crop emits come first in id order (the historic
    # per-kind indices), then ways only the wider box adds, also in id order.
    order = {k: n for n, k in enumerate(['land','water','beach','area','plaza','road','path','barrier','tree_row',
             'waterway','rail','line','building','buildingpart','skyline','tree','signal','lamp','point','place'])}
    out.sort(key=lambda o: (order.get(o[3]['pearl'], 99), (o[3]['pearl'], o[0]) not in legacy, o[0]))
    added = sum(1 for o in out if (o[3]['pearl'], o[0]) not in legacy)
    esc = lambda s: s.replace('\\', '\\\\').replace('\t', '\\t').replace('\n', '\\n').replace('\r', '')
    def fmt(v):
        s = ('%.2f' % v).rstrip('0').rstrip('.')
        return '0' if s in ('-0', '') else s
    # World-coordinate corrections from the frame tracks and tower schedules in docs/Survey.md.
    # Preserve original OSM tags, updating only the derived height and our local drawing.
    corrections = {
        10711129: (-5.10, -1.80, 22.0), 614021972: (-2.35, -1.40, 22.4),
        912649423: (-4.90, -0.55, 21.8), 912649422: (-4.80, -0.50, 21.8),
        539858476: (0., 0., 201.), 548147178: (0., 0., 201.)
    }
    # EastFaces26, including the upper bands and roofs. See docs/GiardinoRow.md.
    giardino_roofs = {1430847211: 27.5, 1430847212: 29.0, 1430847213: 26.3,
                      1430847214: 25.9, 1430847215: 26.4, 1430847216: 26.5}
    # The pair opposite the outdoor pool, face31 rectifications and EastFaces26.
    # Top lips of the raised wings and the high centre. See docs/GiardinoPair.md.
    giardino_pair = {1035280664: 30.7, 1430847218: 30.5}
    # The curved corner before the last roundabout. Gold pilaster caps; the
    # curve's coping is at 27.8 m. See docs/GiardinoBend.md.
    giardino_bend = {1430847224: 30.2}
    # Floresta Gardens, elev32 rectifications. Coping of the two front towers
    # (measured), an estimate for the two behind and the parking deck of the
    # base. See docs/FlorestaRow.md.
    floresta = {1430846534: 16.0, 1430846535: 83.0, 1430846536: 84.0,
                1430846537: 86.0, 1430846538: 86.0}
    def register(i, pts, tags):
        # Video 03 and the CGIS plan, docs/GewanFork.md. Replace only the
        # surveyed approach. Keep the through node, last six points and deck.
        if i == 1034237764 and tags.get('pearl') == 'road':
            original = [(-1981.9, -270.73), (-1976.85, -265.95), (-1971.43, -261.88),
                        (-1965.65, -258.31), (-1959.58, -255.27), (-1944.92, -249.5),
                        (-1931.61, -244.3), (-1918.75, -238.06), (-1906.44, -230.84),
                        (-1894.74, -222.66), (-1883.74, -213.58)]
            junction = (-2038.92, -287.77)
            if pts == original and any(n == 615999327 and junction in q for n, _, q, _ in out):
                pts = [junction, (-2033, -284.58), (-2027, -280.92),
                       (-2021, -277.09), (-2015, -273.36), (-2009, -269.98),
                       (-2003, -267.21), (-1998.35, -265.65), (-1990, -263.39),
                       (-1980.97, -260.95), (-1976.97, -259.87), (-1971, -258.21),
                       (-1964, -256.13), (-1957, -253.87), (-1951, -251.78)] + pts[5:]
        # At the first Ras Saihan access, a boundary point on area 1081419002
        # produces two near-right angles in 6.4 m. Qatar CGIS shows a continuous
        # curve. Leave the area and the actual junction with 151523695 intact.
        if i == 151514601 and tags.get('pearl') == 'road':
            key = [(round(x, 2), round(z, 2)) for x, z in pts]
            for j in range(1, len(key) - 1):
                if key[j - 1:j + 2] == [(2717.62, 882.57), (2650.26, 968.44), (2654.30, 973.39)]:
                    pts = pts[:j] + pts[j + 1:]
                    break
        if tags.get('pearl') == 'building' and i in corrections:
            dx, dz, h = corrections[i]
            pts = [(round(x, 2) + dx, round(z, 2) + dz) for x, z in pts]
            tags = dict(tags, **{'pearl:height':str(h)})
        # Giardino, docs/GiardinoCourt.md. The two street elevations put
        # the crown near 30 m. Keep the source levels and any future survey.
        if (i == 1430847217 and tags.get('osm') == 'way' and tags.get('pearl') == 'building'
                and tags.get('building') == 'yes' and tags.get('building:levels') == '35'
                and tags.get('pearl:height') == '120.0' and tags.get('pearl:min_height') == '0.0'
                and not (tags.get('height') or tags.get('building:height'))):
            tags = dict(tags, **{'pearl:height': '30.0'})
        if (i in giardino_roofs and tags.get('osm') == 'way' and tags.get('pearl') == 'building'
                and tags.get('building') == 'yes' and tags.get('height') == '35'
                and tags.get('pearl:height') == '35.0' and tags.get('pearl:min_height') == '0.0'
                and not (tags.get('building:height') or tags.get('building:levels'))):
            tags = dict(tags, **{'pearl:height': str(giardino_roofs[i])})
        if (i in giardino_pair and len(pts) == 4 and tags.get('osm') == 'way'
                and tags.get('pearl') == 'building' and tags.get('building') == 'residential'
                and tags.get('height') == '35' and tags.get('building:levels') == '7'
                and tags.get('pearl:height') == '35.0' and tags.get('pearl:min_height') == '0.0'
                and not tags.get('building:height')):
            tags = dict(tags, **{'pearl:height': str(giardino_pair[i])})
        if (i in giardino_bend and len(pts) == 12 and tags.get('osm') == 'way'
                and tags.get('pearl') == 'building' and tags.get('building') == 'yes'
                and tags.get('height') == '35' and tags.get('pearl:height') == '35.0'
                and tags.get('pearl:min_height') == '0.0'
                and not (tags.get('building:height') or tags.get('building:levels'))):
            tags = dict(tags, **{'pearl:height': str(giardino_bend[i])})
        # Floresta Gardens, docs/FlorestaRow.md. Raw height tags stay.
        if (i in floresta and len(pts) == 8 and tags.get('osm') == 'way'
                and tags.get('pearl:min_height') == '0.0' and not tags.get('building:height')
                and ((i == 1430846534 and tags.get('pearl') == 'building'
                      and tags.get('building') == 'yes' and not tags.get('height')
                      and tags.get('pearl:height') == '10.0')
                     or (i != 1430846534 and tags.get('pearl') == 'buildingpart'
                         and tags.get('building:part') == 'yes' and tags.get('height') == '110'
                         and tags.get('pearl:height') == '110.0'))):
            tags = dict(tags, **{'pearl:height': str(floresta[i])})
        # Street 181, docs/CoolCorner.md. The industrial default misses
        # the recessed upper wing. A source height or level count wins.
        if (i == 489605875 and len(pts) == 14 and tags.get('osm') == 'way'
                and tags.get('pearl') == 'building' and tags.get('building') == 'industrial'
                and tags.get('name') == 'Qatar Cool' and tags.get('pearl:height') == '9'
                and tags.get('pearl:min_height') == '0.0'
                and not any(tags.get(k) for k in ('height', 'building:height', 'building:levels',
                                                  'roof:height', 'roof:levels'))):
            tags = dict(tags, **{'pearl:height': '30.9'})
        return pts, tags
    with open(dst, 'w', encoding='utf-8', newline='\n') as f:
        f.write('PEARLMAP 1\n')
        f.write('# The Pearl, Qatar. Data (c) OpenStreetMap contributors, ODbL 1.0. Geofabrik GCC 2026-12-11.\n')
        f.write('# Generated by tools/survey.py; format in docs/map.md. Units metres, +x east, +z south.\n')
        f.write('origin 51.55 25.37\n')
        f.write('count %d\n' % len(out))
        for i, closed, pts, tags in out:
            pts, tags = register(i, pts, tags)
            tags = {k: v for k, v in tags.items() if k and v is not None}
            f.write('W %d %d %d %d\n' % (i, 1 if closed else 0, len(pts), len(tags)))
            f.write('P ' + ' '.join('%s %s' % (fmt(x), fmt(z)) for x, z in pts) + '\n')
            for k in sorted(tags):
                f.write('%s\t%s\n' % (esc(k), esc(str(tags[k]))))
        f.write('END\n')
    stats = {}
    for o in out: stats[o[3]['pearl']] = stats.get(o[3]['pearl'], 0) + 1
    rep = {'ways': len(out), 'kinds': stats, 'entrance': [round(entr.x, 1), round(entr.y, 1)],
           'land_faces': len(land), 'faces': len(faces), 'mainland_area_km2': round(mainland.area / 1e6, 3),
           'island_land_km2': round(land_u.difference(mainland).area / 1e6, 3), 'beyond_legacy': added}
    print(json.dumps(rep), flush=True)
    if report:
        with open(report, 'w') as f: json.dump(rep, f, indent=1)

if __name__ == '__main__':
    main(*sys.argv[1:])
