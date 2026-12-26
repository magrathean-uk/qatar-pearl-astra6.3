import { starts } from './locations.js';
const clamp=(n,a,b)=>Math.max(a,Math.min(n,b));

export function streetsOf({shapes,streets}) {
  return streets.map(s=>({...s,line:shapes[s.service?'service':'road'][s.index]}));
}
const headingName=yaw=>['North','Northeast','East','Southeast','South','Southwest','West','Northwest']
  [(Math.round(yaw*4/Math.PI)%8+8)%8];
export function face(place,yaw) {
  return {...place,yaw,tag:headingName(yaw)+(place.one?' · One way':'')};
}

// Project onto a mapped centreline. Motion::spawnNear resolves the final
// spawn against fitted lanes, levels, walls, barriers and parked vehicles.
export function nearRoad(roads,x,z,yaw=0) {
  let best=Infinity, distance=Infinity, found;
  for(const {line,one,restricted,name,service} of roads) {
    if(restricted) continue;
    for(let i=2;i<line.length;i+=2) {
      const ax=line[i-2],az=line[i-1],dx=line[i]-ax,dz=line[i+1]-az;
      const len=dx*dx+dz*dz;
      if(!len) continue;
      const f=clamp(((x-ax)*dx+(z-az)*dz)/len,0,1);
      const px=ax+f*dx,pz=az+f*dz;
      const gap=(px-x)**2+(pz-z)**2;
      // An entrance and its through street often overlap near a junction.
      const score=gap+(service?36:0);
      if(score>=best) continue;
      best=score;
      distance=Math.sqrt(gap);
      let heading=Math.atan2(dx,-dz);
      if(!one && Math.cos(heading-yaw)<0) heading+=Math.PI;
      found=face({x:px,z:pz,i:-1,one,title:name||(service?'Service road':'Map location')},heading);
    }
  }
  return {found,distance};
}

function normalize(s) {
  return s.normalize('NFKD').replace(/\p{Mark}/gu,'').toLowerCase()
    .replace(/[٠-٩]/g,c=>String(c.charCodeAt(0)-1632)).replace(/[^\p{L}\p{N}]+/gu,' ').trim();
}
function midpoint({line}) {
  let length=0, x,z;
  const lengths=[];
  for(let i=2;i<line.length;i+=2) {
    length+=Math.hypot(line[i]-line[i-2],line[i+1]-line[i-1]);
    lengths.push(length);
  }
  const i=lengths.findIndex(n=>n>=length/2),p=2*i;
  if(i<0 || length===0) return null;
  const prev=lengths[i-1]||0,t=(length*.5-prev)/(lengths[i]-prev);
  x=line[p]+t*(line[p+2]-line[p]);z=line[p+1]+t*(line[p+3]-line[p+1]);
  return {x,z,length};
}

export function gazetteer(roads,places) {
  const catalog=[],seen=new Set();
  function add(item) {
    const {name,x,z,aliases=[]}=item;
    const placeKey=normalize(name)+' '+Math.round(x/30)+' '+Math.round(z/30);
    if(seen.has(placeKey))return;
    seen.add(placeKey);
    catalog.push({...item,terms:[name,...aliases].map(normalize)});
  }
  for(const start of starts) add({name:start.title,x:start.x,z:start.z,kind:'start',start});
  const major=new Map();
  for(const road of roads) {
    if(!road.name||road.restricted)continue;
    const centre=midpoint(road);
    if(!centre) continue;
    const old=major.get(road.name);
    if(!old||old.length<centre.length) major.set(road.name,{...road,...centre,kind:'road'});
  }
  for(const r of [...major.values()].sort((a,b)=>b.length-a.length)) add(r);
  for(const p of places) add(p);
  return catalog;
}
export function search(catalog,query,limit=6) {
  const q=normalize(query);
  if(!q)return [];
  const words=q.split(' ');
  const rank=term=>term===q?0:term.startsWith(q)?1:term.includes(' '+q)?2:
    term.includes(q)?3:words.every(w=>term.includes(w))?4:5;
  return catalog.map(place=>({place,score:Math.min(...place.terms.map(rank))}))
    .filter(r=>r.score<5).sort((a,b)=>a.score-b.score||Number(!!b.place.start)-Number(!!a.place.start)||
      a.place.name.length-b.place.name.length||
      a.place.name.localeCompare(b.place.name,'en',{numeric:true}))
    .slice(0,limit).map(r=>r.place);
}
export function locationOf(place,roads,yaw=0) {
  if(place.start) return place.start;
  if(place.kind==='road') return nearRoad([place],place.x,place.z,yaw).found;
  // At a tower, favour the public approach over the parking ramp or
  // service loop under the building. A manual pin can still select it.
  let {found,distance}=nearRoad(roads.filter(r=>!r.service),place.x,place.z,yaw);
  if(distance>135) ({found,distance}=nearRoad(roads,place.x,place.z,yaw));
  // Keep the landmark and its street approach distinct. A road already
  // has a valid centreline position and needs no aerial offset.
  if(found && distance<=280) return {...found,title:place.name,focusX:place.x,focusZ:place.z};
}

export const canReversePin=place=>place.i===-1 && place.one===false && place.focusX===undefined;

// Sample the travelled route by distance. A new start creates a new trace.
export class Trail {
  points=[];
  sample({x,z,distance}) {
    const p=this.points.at(-1);
    if(!Number.isFinite(x+z+distance))return;
    if(p && (distance+.1<p.distance || Math.hypot(x-p.x,z-p.z)>100))this.points=[];
    else if(p && distance-p.distance<2)return;
    this.points.push({x,z,distance});
    if(this.points.length>20000)this.points.splice(0,1000);
  }
}
