// Rigid reprojection. Chassis, glass and trim share a transform. Each
// steering or road wheel moves separately. The orthonormal bases and
// translations are relative to the two respective camera positions.
export const maxMotions=192;
export function motionRows(out,base,now,old) {
  for(let i=0;i<3;i++) {
    let offset=old[4*i+3];
    for(let j=0;j<3;j++) {
      const r=old[i]*now[j]+old[i+4]*now[j+4]+old[i+8]*now[j+8];
      offset-=r*now[4*j+3];
      out[base+i*4+j]=r;
    }
    out[base+i*4+3]=offset;
  }
}
export function matchVehicles(uniforms,instances,visible,previous) {
  const current=new Map();
  // R8 IDs stay constant across the two history buffers. Keep departed
  // parts' slots reserved for one frame, even if a new car arrives at
  // exactly the same depth. The overflow path uses no temporal samples.
  const used=new Uint8Array(maxMotions+1);
  if(previous) for(const part of previous.values()) used[part.slot]=1;
  let count=0,free=1;
  for(let i=0;i<visible*16;i+=16) {
    const id=-instances[i+15];
    if(!(id>0)) continue;
    let part=current.get(id);
    if(!part) {
      part={pose:instances.slice(i,i+12),slot:0};
      const old=previous?.get(id);
      if(old?.slot) {
        part.slot=old.slot;
        motionRows(uniforms,239*4+(part.slot-1)*12,part.pose,old.pose);
        count++;
      } else {
        while(free<=maxMotions && used[free]) free++;
        if(free<=maxMotions) {
          part.slot=free++;
          const start=239*4+(part.slot-1)*12;
          uniforms.fill(0,start,start+12);
        }
      }
      current.set(id,part);
    }
    instances[i+15]=-part.slot;
  }
  return {current,count};
}
