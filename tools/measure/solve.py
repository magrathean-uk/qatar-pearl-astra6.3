"""Offline reference measurement. Input Q_abcd.jpg is video 01 at abcd/3 seconds."""
from pathlib import Path
import os
import pycolmap as pc, numpy as np, json, time
start=time.monotonic()
f=Path('frames'); out=Path('solutions');out.mkdir(exist_ok=True)
db=Path('features.db')
pc.logging.minloglevel=pc.logging.WARNING
reader=pc.ImageReaderOptions(); reader.camera_model="SIMPLE_RADIAL"; reader.camera_params=os.getenv("INITIAL_FOCAL","960") + ",640,360,0"
opts=pc.FeatureExtractionOptions();opts.num_threads=6;opts.use_gpu=False;opts.sift.max_num_features=3800
pc.extract_features(db, f, camera_mode=pc.CameraMode.SINGLE,reader_options=reader,extraction_options=opts,device=pc.Device.cpu)
print("extracted",round(time.monotonic()-start,1),flush=True)
pair=pc.SequentialPairingOptions();pair.overlap=5;pair.quadratic_overlap=True;pair.num_threads=6
matching=pc.FeatureMatchingOptions();matching.num_threads=6;matching.use_gpu=False
pc.match_sequential(db, matching_options=matching, pairing_options=pair,device=pc.Device.cpu)
print("matched",round(time.monotonic()-start,1),flush=True)
op=pc.IncrementalPipelineOptions();op.num_threads=6;op.random_seed=12;op.max_num_models=8;op.min_model_size=12
op.ba_global_max_num_iterations=32;op.ba_local_max_num_iterations=20
results=pc.incremental_mapping(db,f,out,options=op)
for i,r in results.items():
    shots={};cloud={}
    for idx,img in r.images.items():
        shots[img.name]=[img.projection_center().tolist(),img.cam_from_world().rotation.matrix().tolist(),img.camera.params.tolist()]
        if img.name not in {'Q_0858.jpg','Q_0870.jpg','Q_0882.jpg','Q_0906.jpg','Q_0930.jpg'}: continue
        cloud[img.name]=np.array([list(obs.xy)+list(r.points3D[obs.point3D_id].xyz)+[r.points3D[obs.point3D_id].error] for obs in img.points2D if obs.has_point3D()])
    (out/f'path{i}.json').write_text(json.dumps(shots,sort_keys=True))
    np.savez_compressed(out/f'p{i}.npz',pts=np.array([list(p.xyz)+list(p.color)+[p.error] for p in r.points3D.values()]),**cloud)
    print('MODEL',i,min(shots),max(shots),r.summary(),next(iter(shots.values()))[2],flush=True)
print('elapsed',time.monotonic()-start,flush=True)
if not results: raise SystemExit('could not align')
