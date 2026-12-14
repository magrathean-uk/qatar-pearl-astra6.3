#!/usr/bin/env python3
"""Stage 1 of the map survey: cut a small, referentially complete OSM extract
out of the Geofabrik GCC PBF using pyosmium only (no osmium-tool needed).

usage: survey_extract.py <gcc.osm.pbf> <out.osm.pbf>
Keeps every node inside BBOX, every way touching one, every multipolygon or
building relation using such a way, plus all ways and nodes those reference, so
rings and coastlines are complete. Streams the input four times; memory is the
id sets only (a few hundred MB at most)."""
import sys, time
import osmium

# lon/lat bounds of the wide survey (island, Gewan, Lusail edge, distant skyline)
BBOX = (51.470, 25.285, 51.625, 25.445)

def inbox(lon, lat):
    return BBOX[0] <= lon <= BBOX[2] and BBOX[1] <= lat <= BBOX[3]

def main(src, dst):
    t = time.time()
    near = set()
    for n in osmium.FileProcessor(src, osmium.osm.NODE):
        loc = n.location
        if loc.valid() and inbox(loc.lon, loc.lat):
            near.add(n.id)
    print('nodes in bbox', len(near), round(time.time() - t), 's', flush=True)
    ways, rels, member_ways = set(), set(), set()
    for o in osmium.FileProcessor(src, osmium.osm.WAY | osmium.osm.RELATION):
        if isinstance(o, osmium.osm.Way):
            if any(r.ref in near for r in o.nodes):
                ways.add(o.id)
        else:
            typ = o.tags.get('type', '')
            if typ not in ('multipolygon', 'building'):
                continue
            mw = [m.ref for m in o.members if m.type == 'w']
            if any(w in ways for w in mw):
                rels.add(o.id)
                member_ways.update(mw)
    print('ways', len(ways), 'relations', len(rels), round(time.time() - t), 's', flush=True)
    ways |= member_ways
    need = set()
    for w in osmium.FileProcessor(src, osmium.osm.WAY):
        if w.id in ways:
            need.update(r.ref for r in w.nodes)
    print('nodes needed', len(need), round(time.time() - t), 's', flush=True)
    keepn = near | need
    wr = osmium.SimpleWriter(dst, overwrite=True)
    for o in osmium.FileProcessor(src):
        if isinstance(o, osmium.osm.Node):
            if o.id in keepn: wr.add_node(o)
        elif isinstance(o, osmium.osm.Way):
            if o.id in ways: wr.add_way(o)
        elif isinstance(o, osmium.osm.Relation):
            if o.id in rels: wr.add_relation(o)
    wr.close()
    print('done', round(time.time() - t), 's', flush=True)

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
