#!/usr/bin/env python3
"""Compare generated district geometry with the heights in the project audit."""
import csv
import sys
from collections import Counter, defaultdict
from pathlib import Path

root = Path(__file__).resolve().parents[2]
folder = Path(sys.argv[1])
inputs = list(csv.reader((root/'docs/continuation/Pearl-building-review.csv')
                         .open(encoding='utf-8-sig')))[1:]
models = defaultdict(list)
for row in csv.DictReader((folder/'models.csv').open()):
    models[row['type'],row['id'],row['part']].append(row)
report = []
for i, entry in enumerate(inputs,1):
    osm, identifier, part, name, tag, area, height, lat, lon, street, dist = entry[:11]
    options = models[osm,identifier,part]
    # Multipolygons can have several parts sharing a single ID. Match by
    # nearest footprint centre rather than assigning every part the tower.
    x = (float(lon) - 51.55) * 100645.7
    z = (25.37 - float(lat)) * 110778.4
    score = lambda r: (float(r['x'])-x)**2+(float(r['z'])-z)**2
    valid = [r for r in options if score(r)<1.]
    m = min(valid,key=score) if valid else None
    if m and int(m['triangles_near']):
        peak = float(m['peak_m'])
        delta = round(peak - float(height),2)
        model = m['model']
        details = [model, m['model_levels'] or '', m['wall_m'], m['crown_m'], peak,delta,
                   m['objects_all_lods'],m['triangles_near']]
        if model=='custom':
            details[1:4] = ['','','']
        status = 'check roof detail' if abs(delta)>2 else 'check street reference'
    else:
        details = ['shared or suppressed' if m else 'outside district pass']+['']*7
        status = 'inspect related landmark or shared mesh'
    report.append([i,osm,identifier,part,name,tag,area,street,dist,height,*details,status])
header = ('rank,type,id,part,name,building,area_m2,nearest,street_distance_m,derived_m,'
          'district_model,generated_levels,wall_m,crown_allowance_m,peak_m,peak_minus_derived_m,'
          'objects_all_lods,triangles_near,remaining_check').split(',')
for subset, rows in [('nearby',report[:48]),('untagged',report)]:
    path=folder/('buildings-'+subset+'.csv')
    with path.open('w',newline='') as output:
        w=csv.writer(output,lineterminator='\n')
        w.writerow(header)
        w.writerows(rows)
    print(subset,len(rows),'models',dict(Counter(r[10] for r in rows)))
    print('With measured geometry',sum(r[14]!='' for r in rows),
          'peaks over 2m from derived height',sum(r[15]!='' and abs(r[15])>2 for r in rows))
