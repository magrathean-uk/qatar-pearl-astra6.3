// Camera targets use the local east/up/south system of pearl.map. The street
// position of a landmark and its best aerial viewpoint can be very different.
import { starts } from './locations.js';

const rad=Math.PI/180;
const clamp=(v,a,b)=>Math.min(b,Math.max(a,v));
const delta=(a,b)=>Math.atan2(Math.sin(b-a),Math.cos(b-a));
const views=[
  // district or named landmark, thumbnail, focus X/Z, elevation at focus,
  // distance, compass heading and downward tilt in degrees.
  ['Entire island',11,595,260,3,3870,0,69],
  [0,0,-475,-884,7,360,32,40],
  [1,1,-1488,-390,58,625,100,21],
  [2,2,-620,98,30,1265,5,46],
  [3,3,95,94,6,498,42,42],
  [4,4,752,339,28,1130,-17,40],
  [6,6,-24,-661,10,470,135,25],
  ['Gewan Island',12,-1130,-922,6,855,52,33],
  ['Marsa Arabia',10,-597,85,20,463,-26,27],
  ['Giardino Village',13,722,-407,8,748,110,47],
  ['Floresta Gardens',14,1213,299,15,802,-55,44],
  ['Isola Dana',15,2894,530,0,1590,13,49],
  ['La Plage South',16,-146,578,6,613,-8,42],
  [7,7,1805,1354,6,615,-35,41],
  [5,5,-607,-853,6,183,39,29],
  [8,8,-500,-495,10,485,85,32],
  [9,9,-1960,-341,12,735,93,24],
];
export const districts=views.map(([place,art,x,z,base,r,yaw,tilt],id)=>{
  const street=typeof place==='number'?starts[place]:null;
  return {id,art,title:street?.title??place,street,focus:{x,z,base,r,yaw:yaw*rad,tilt:tilt*rad}};
});
export const districtOf=point=>districts.find(d=>d.street?.i===point.i);
export function destination(point) {
  if(point.focus) return point;
  const district=districtOf(point);
  if(district) return district;
  const {x,z,yaw=0}=point;
  return {title:point.title,street:point,focus:{x:point.focusX??x,z:point.focusZ??z,base:2,r:256,yaw,tilt:51*rad}};
}
export function aerialCamera(p,aspect=16/9) {
  const {x,z,base,yaw,tilt,r}=p;
  // In portrait, dolly out far enough to fit the outermost causeway.
  const radius=r*(1+clamp((r-2500)/1200,0,1)*Math.max(0,1/aspect-.645));
  const span=radius*Math.cos(tilt);
  // Broaden the field on a portrait display to keep both banks in frame.
  const vfov=clamp(53/Math.pow(aspect*9/16,.35),48,83)*rad;
  return [x-span*Math.sin(yaw),base+radius*Math.sin(tilt),z+span*Math.cos(yaw),yaw,-tilt,vfov];
}

// Independent of traffic and frame rate. All movement is in metres and
// radians. A change of district rises over the skyline before descending.
export class Flight {
  constructor(place) {
    this.place=place;
    this.goal={...place.focus};
    this.at={...this.goal};
    this.keys=new Set();
    this.pointers=new Map();
    this.motion=null;
    this.turning=false;
  }
  travel(place) {
    this.clear();
    this.place=place;
    this.goal={...place.focus};
    const distance=Math.hypot(this.at.x-this.goal.x,this.at.z-this.goal.z);
    this.motion={from:{...this.at},progress:0,duration:Math.min(3.25,.9+distance/1000),
      lift:Math.min(1450,distance*.47)};
  }
  clear() {
    this.pointers.clear();this.keys.clear();this.then=0;this.tap=null;
  }
  interrupt(){
    if(this.motion){this.motion=null;this.goal={...this.at};}
    this.turning=false;
  }
  orient(dx,dy) {
    this.interrupt();
    this.goal.yaw-=dx*.005;
    this.goal.tilt=clamp(this.goal.tilt+dy*.004,7*rad,89.9*rad);
  }
  zoom(scale) {
    this.interrupt();
    this.goal.r=clamp(this.goal.r*scale,9,4950);
    this.goal.base=Math.min(this.goal.base,.19*this.goal.r);
  }
  pan(across,forward) {
    this.interrupt();
    const p=this.goal,c=Math.cos(p.yaw),s=Math.sin(p.yaw);
    p.x=clamp(p.x+c*across+s*forward,-2700,3550);
    p.z=clamp(p.z+s*across-c*forward,-1640,1700);
  }
  frame(now,aspect) {
    const dt=this.then?clamp((now-this.then)*.001,0,.25):0;
    this.then=now;
    const a=this.at,g=this.goal,k=key=>+this.keys.has(key);
    const speed=.68*g.r*dt*(k('ShiftLeft')||k('ShiftRight')?2.5:1);
    const x=k('KeyD')-k('KeyA'),z=k('KeyW')-k('KeyS');
    const y=k('KeyR')-k('KeyF')+k('Minus')-k('Equal');
    const dx=k('ArrowRight')-k('ArrowLeft'),dy=k('ArrowUp')-k('ArrowDown');
    if(x||z)this.pan(x*speed,z*speed);
    if(y)this.zoom(Math.exp(y*dt*1.46));
    if(dx||dy)this.orient(-dx*dt*226,dy*dt*244);
    if(this.motion){
      const m=this.motion;
      m.progress=Math.min(1,m.progress+dt/m.duration);
      const t=m.progress**2*(3-2*m.progress),b=m.from;
      const rise=Math.sin(t*Math.PI);
      for(const name of ['x','z','r','tilt','base'])a[name]=b[name]+(g[name]-b[name])*t;
      a.r+=m.lift*rise;
      a.tilt=Math.min(89.9*rad,a.tilt+.22*rise);
      a.yaw=b.yaw+delta(b.yaw,g.yaw)*t;
      if(m.progress===1)this.motion=null;
    }else{
      if(this.turning)g.yaw+=.047*dt;
      const f=1-Math.exp(-13*dt);
      for(const name of ['x','z','r','tilt','base'])a[name]+=(g[name]-a[name])*f;
      a.yaw+=delta(a.yaw,g.yaw)*f;
    }
    return aerialCamera(a,aspect);
  }
  // Convert a screen position to the plane through the point of interest.
  focus(pixelX,pixelY,width,height) {
    const [x,y,z,yaw,pitch,fov]=aerialCamera(this.at,width/height);
    const u=(2*pixelX-width)*Math.tan(.5*fov)/height;
    const v=(height-2*pixelY)*Math.tan(.5*fov)/height;
    const drop=-Math.sin(pitch)-v*Math.cos(pitch);
    if(drop<.05)return;
    const t=(y-this.at.base)/drop,f=Math.cos(pitch)-v*Math.sin(pitch);
    this.interrupt();
    this.goal.x=clamp(x+t*(Math.sin(yaw)*f+Math.cos(yaw)*u),-2700,3550);
    this.goal.z=clamp(z+t*(Math.sin(yaw)*u-Math.cos(yaw)*f),-1640,1700);
    this.zoom(.53);
  }
  pointer(e,canvas) {
    const id=e.pointerId,all=this.pointers;
    const p={x:e.clientX,y:e.clientY};
    if(e.type==='pointerdown') {
      canvas.setPointerCapture(id);
      all.set(id,p);this.down=p;this.dragged=all.size>1;return;
    }
    const previous=all.get(id);
    if(!previous)return;
    if(e.type!=='pointermove'){
      all.delete(id);
      if(!this.dragged && !all.size && e.type==='pointerup'){
        const now=e.timeStamp;
        if(this.tap && now-this.tap.time<350 && Math.hypot(p.x-this.tap.x,p.y-this.tap.y)<14){
          const b=canvas.getBoundingClientRect();
          this.focus(p.x-b.left,p.y-b.top,b.width,b.height);
          this.tap=null;
        }else this.tap={...p,time:now};
      }
      return;
    }
    if(Math.hypot(this.down.x-p.x,this.down.y-p.y)>4)this.dragged=true;
    const dx=p.x-previous.x,dy=p.y-previous.y;
    const scale=2*this.at.r*Math.tan(aerialCamera(this.at,canvas.clientWidth/canvas.clientHeight)[5]/2)/canvas.clientHeight;
    if(all.size>=2) {
      const [other]=Array.from(all).find(([key])=>key!==id).slice(1);
      const d=Math.hypot(other.x-previous.x,other.y-previous.y);
      if(d>12)this.zoom(d/Math.max(12,Math.hypot(other.x-p.x,other.y-p.y)));
      this.pan(-dx*.5*scale,dy*.5*scale);
    } else if(e.shiftKey||e.buttons&6)this.pan(-dx*scale,dy*scale);
    else this.orient(dx,dy);
    all.set(id,p);
  }
}
