// Test the deployable binary with the production glue, at the same 120 Hz as
// the interactive worker. The GPU is exercised separately in browser.py.
import assert from 'node:assert/strict';
import test,{before} from 'node:test';
import {readFileSync} from 'node:fs';
import {buildWorld} from './world.mjs';
import {drive} from './drive.mjs';
import {starts,tours} from '../src/locations.js';
import {aerialCamera,districts} from '../src/island.js';
import {motionRows,matchVehicles,maxMotions} from '../src/motion.js';

const near=(value,want,eps=.001)=>assert.ok(Math.abs(value-want)<=eps,
  `${value} vs ${want} ± ${eps}`);
let sim,streetGrid;
const sizes=[];
const start=(key='1')=>{
  sim.action('!');
  sim.action(key);
  sim.w._lighting(0,0,0);
  return sim.tick(0);
};

before(async()=>{
  sim=await buildWorld(0,layer=>{
    const {i,vertices,indices,meshes,grid}=layer;
    if(grid) {
      assert.equal(i,6);
      streetGrid=grid;
    }
    assert.equal(i,sizes.length);
    assert.equal(vertices.byteLength%28,0);
    assert.equal(indices.byteLength%12,0);
    const n=vertices.byteLength/28;
    const data=new Uint32Array(indices.buffer);
    // Validate *every* triangle, before testing command offsets into it.
    let largest=0;
    for(const id of data) if(id>largest) largest=id;
    assert.ok(largest<n);
    sizes.push({meshes,vertices:n,indices:data.length});
  });
});

test('all seven scene layers, physics, light fields and AO are present',()=>{
  const w=start();
  assert.equal(sizes.length,7);
  assert.ok(sizes.at(-1).meshes>=7200);
  assert.ok(sizes.reduce((n,s)=>n+s.indices/3,0)>5_300_000);
  assert.ok(w.objects>260000 && w.segments>63000 && w.parked>3700 && w.lamps>6500);
  assert.ok(w.recessMeshes>=2800);
  assert.ok(w.traffic>10);
});

// Map pins from the two-minute island survey. Start with ordinary traffic,
// engage the hands-free driver and check every physics step, including brief
// kerb departures between the once-per-second distance readings.
for(const [name,x,z,yaw,seconds,minimum] of [
  ['Porto Arabia Tower 15',-325.843,-307.743,.627685,60,300],
  ['Porto Arabia Tower 21',-43.269,-25.101,-2.927149,40,95],
  ['private ramp at the roundabout',-1076.323,221.491,-1.85914,120,480],
  ['southern roundabout exits',-1332.929,63.641,2.405667,120,640],
  ['park corner',977.922,-382.542,-2.393412,60,330],
  ['La Plage North Drive',235.633,-1011.739,.606026,60,135],
  ['western approach',-1532.451,-66.16,1.941433,120,480],
  ['northern approach',-1087.173,-580.846,-.372517,60,310],
  ['Al Safliya customer turnaround',-2251.65,354.89,1.934,140,535],
]) test('island survey · '+name,()=>{
  sim.action('!');
  sim.w._placeCar(x,z,yaw);
  sim.action('P');
  const {note,turns}=drive(sim,seconds);
  assert.equal(note.hits,0,name+' impacts');
  assert.equal(note.offTicks,0,name+' ticks off road');
  assert.equal(note.contacts,0,name+' fixture contacts');
  assert.ok(note.metres>=minimum,name+' travelled '+note.metres+' m');
  assert.doesNotMatch(turns,/,1041613171,/,'entered the private parking ramp');
  if(name==='Al Safliya customer turnaround'){
    assert.match(turns,/,1258955841,/,'missing customer approach');
    assert.match(turns,/,548147993,/,'missing westbound exit');
  }
});

test('all eight terminal approaches in the survey offer a safe return on the opposite lane',()=>{
  for(const [x,z,yaw] of [
    [-1161.234,250.051,1.260829],[-69.251,162.463,-1.335477],
    [-116.349,-148.215,-2.028464],[-481.403,596.434,-.286806],
    [-468.996,626.563,-.524663],[1305.045,405.338,1.681103],
    [-650.208,621.373,-.771622],[-490.441,565.1,-.229676]
  ]){
    sim.action('!');
    sim.w._placeCar(x,z,yaw);sim.action('P');
    assert.equal(sim.tick(1).endOfRoad,false);
    const end=sim.tick(120*20-1);
    assert.ok(end.endOfRoad && end.speed<.05);
    assert.equal(end.hits+end.contacts,0);
    sim.action('!');
    sim.w._placeCar(end.x,end.z,end.yaw+Math.PI);sim.action('P');
    const {note}=drive(sim,30);
    assert.ok(note.metres>110 && !sim.tick(0).endOfRoad);
    assert.equal(note.hits+note.contacts+note.offTicks,0);
  }
});

test('one continuous streetlight grid covers every fixture',()=>{
  const words=new Uint32Array(streetGrid.buffer);
  const [width,height,lights,indices]=words.slice(4,8);
  assert.equal(lights,start().lamps);
  assert.equal(words.length,8+width*height*2+indices+lights*8);
  const [x,z,multiplier,cell]=new Float32Array(words.buffer,0,4);
  near(cell*multiplier,1);
  const listed=new Uint32Array(lights);
  const e=new Float32Array(words.buffer,(8+width*height*2+indices)*4);
  let used=0;
  for(let i=0;i<width*height;i++) {
    const k=8+i*2;
    assert.equal(words[k],used);
    for(let j=0;j<words[k+1];j++){
      const id=words[8+width*height*2+used++];
      assert.ok(id<lights);
      listed[id]++;
      const dx=Math.max(0,Math.abs(e[id*8]-x-cell*(i%width+.5))-cell*.5);
      const dz=Math.max(0,Math.abs(e[id*8+2]-z-cell*(Math.floor(i/width)+.5))-cell*.5);
      assert.ok(Math.hypot(dx,dz)<=e[id*8+3]+.001);
    }
  }
  assert.equal(used,indices);
  assert.ok(listed.every(n=>n>0));
});

test('pilot telemetry preserves road IDs, lane, direction, layer and connector transitions',()=>{
  start();
  assert.equal(sim.w._pilotPath(),0);
  sim.action('P');
  let first,turn=false;
  for(let tick=0;tick<120*24;tick++) {
    const state=sim.tick(1);
    const p=sim.w._pilotPath();
    assert.ok(p && p%8===0);
    const a=new Float64Array(sim.w.HEAPU8.buffer,p,16);
    if(!first) first=a.slice();
    assert.ok(a[2]>=0 && a[2]<=a[3]+.001 && a[4]<2);
    near(a[5],state.y,.5);
    for(const i of [6,11]) {
      assert.ok(Number.isSafeInteger(a[i]) && a[i]>0);
      assert.ok(Number.isInteger(a[i+1]) && a[i+1]>=0 && a[i+2]>=0);
      assert.ok(Math.abs(a[i+3])===1);
    }
    turn ||= a[1]===1;
  }
  const road=readFileSync('assets/pearl.map','utf8');
  assert.ok(road.includes('\nW '+first[6]+' '));
  assert.ok(turn);
  sim.action('!');
  assert.equal(sim.w._pilotPath(),0);
});

test('ten district starts agree with the supplied start list',()=>{
  const lines=readFileSync('assets/spawns.txt','utf8').trim().split('\n').filter(t=>t&&!t.startsWith('#'));
  assert.equal(lines.length,starts.length);
  for(const [index,line] of lines.entries()){
    const [x,z,yaw]=line.split(/\s+/).slice(0,3).map(Number);
    const place=starts[index],w=start(place.key);
    near(place.x,x);near(place.z,z);near(place.yaw,yaw*Math.PI/180);
    near(w.x,x);near(w.z,z);near(w.yaw,place.yaw,.002);
    assert.equal(w.distance,0);
    assert.equal(w.speed,0);
    assert.equal(w.pilot,0);
    assert.equal(w.hits,0);
    assert.equal(w.onRoad,1);
  }
});

test('all guided routes drive in traffic and release on steering',()=>{
  for(const route of tours){
    const state=start(route.key);
    assert.equal(state.pilot,1,route.title);
    const first=sim.tick(120*8);
    assert.ok(first.distance>1,route.title);
    assert.equal(first.hits+first.contacts,0,route.title);
    assert.equal(sim.tick(1,{turn:1}).pilot,0);
  }
});

test('Qanat tour follows the preserved 60 and 120 second checkpoints',()=>{
  start('T');
  near(sim.tick(7200).distance,342.589,.12);
  const second=sim.tick(7200);
  near(second.distance,714.041,.12);
  assert.equal(second.hits+second.contacts,0);
});

test('hotel and causeway drivers reach the end, brake and hold',()=>{
  for(const [key,seconds,metres] of [['J',150,597.70],['I',300,2062.59]]){
    start(key);
    const end=sim.tick(120*seconds);
    near(end.distance,metres,1);
    near(end.speed,0,.02);
    assert.equal(end.hits+end.contacts,0);
    near(sim.tick(120*10).distance,end.distance,.03);
  }
});

test('gas, steering, braking, reverse and pilot override',()=>{
  const origin=start();
  const w=sim.tick(240,{gas:1});
  assert.ok(w.speed>3 && w.distance>4 && w.z<origin.z);
  const turning=sim.tick(24,{turn:1});
  assert.ok(turning.yaw!==w.yaw);
  const brake=sim.tick(180,{brake:1});
  assert.ok(brake.speed<w.speed);
  start();
  assert.ok(sim.tick(120,{reverse:1}).speed<0);
  start();
  sim.action('P');
  assert.equal(sim.tick(1).pilot,1);
  sim.action('5');
  assert.equal(sim.tick(1).pilot,1);
  sim.action('!');
  assert.equal(sim.tick(0).pilot,0);
  start('E');
  sim.action('5');
  assert.equal(sim.tick(0).pilot,0);
});

test('map selects a fitted pose, camera changes and recovery preserve location',()=>{
  start('4');
  sim.w._placeCar(110,144,3.2);
  const w=sim.tick(0);
  assert.ok(w.onRoad && Math.hypot(w.x-110,w.z-144)<60);
  sim.tick(120,{gas:1});
  sim.action('X');
  const reset=sim.tick(0);
  near(reset.x,w.x);near(reset.z,w.z);
  for(const value of [1,2,0]){
    sim.action('C');
    assert.equal(sim.tick(0).camera,value);
  }
  sim.action('U');
  assert.equal(sim.tick(100,{lift:1,gas:1}).drone,1);
  sim.action('U');
  assert.equal(sim.tick(0).drone,0);
  for(const [sun,haze,clear] of [[-1,1,0],[-1,0,1],[2,0,0]]){
    sim.w._lighting(sun,haze,clear);
    const state=sim.tick(0);
    assert.deepEqual([state.night,state.haze,state.clear],[sun<0?1:0,haze,clear]);
  }
});

test('draw ranges, instance transforms, cascades, reflections and local lamps',()=>{
  start();
  for(const shot of [
    '--pose -383.82 -765.00 13.13 --vfov 50',
    '--eye -146 95 242 -85 -5 --vfov 38 --sun -.957 .135 -.205',
    '--pose 108.12 130.61 207 --night'
  ]){
    sim.shot(shot);
    const packet=sim.frame({width:1600,height:900,quality:2,shadows:7,water:true});
    const {objects,draws,header}=packet;
    assert.equal(header.length,744);
    assert.equal(objects.length%16,0);
    assert.ok(objects.every(Number.isFinite));
    assert.ok(header.slice(12,104).every(Number.isFinite));
    assert.equal(draws.length%5,0);
    const passes=new Uint32Array(header.buffer,0,6);
    assert.equal(passes[0],0);
    assert.ok(passes[1]>0);
    for(let j=1;j<passes.length;j++) assert.ok(passes[j]>=passes[j-1]);
    const [mirrors,...ends]=new Uint32Array(header.buffer,664*4,4);
    for(let i=0,start=passes[5];i<3;start=ends[i++]) {
      assert.ok(ends[i]>=start);
      if(!(mirrors&(1<<i))) assert.equal(ends[i],start);
    }
    assert.equal(ends[2],draws.length/5);
    const [visible,opaque]=new Uint32Array(header.buffer,40,2);
    let total=0;
    for(let i=0;i<passes[1];i++) total+=draws[i*5+4];
    assert.equal(total,visible);
    const cut=[opaque,header[277],header[278],header[279]];
    for(let j=0;j<4;j++)assert.ok(passes[j]<=cut[j] && cut[j]<=passes[j+1]);
    if(shot.includes('--night')) {
      assert.equal(passes[2],passes[4]);
      assert.ok(passes[2]>passes[1]); // overhead shadow slice
    } else assert.ok(passes[4]>passes[1]);
    if(shot.includes('--eye')) assert.ok(passes[5]>passes[4]);
    for(let i=0;i<draws.length;i+=5){
      const [layer,count,offset,first,n]=draws.subarray(i,i+5);
      assert.ok(layer<sizes.length && n>0 && count>0);
      assert.ok(offset%4===0 && offset/4+count<=sizes[layer].indices);
      assert.ok((first+n)*16<=objects.length);
    }
  }
  assert.throws(()=>sim.shot('--pose NaN 7 3'),/Invalid camera/);
  assert.throws(()=>sim.shot('x'.repeat(1024)),/too long/);
  sim.shot('--vfov 50');
});

test('each district produces visible geometry at the requested aerial eye',()=>{
  const parked=start();
  for(const site of districts){
    const eye=aerialCamera(site.focus);
    const {header,draws}=sim.frame({width:1280,height:720,quality:0,shadows:0,water:false,steps:0,eye});
    for(let i=0;i<3;i++)near(header[24+i],eye[i],.002);
    assert.ok(draws.length>0,site.title);
    assert.equal(header[743],0);
    assert.equal(new Uint32Array(header.buffer)[664],0);
  }
  const after=sim.tick(0);
  near(after.x,parked.x);
  near(after.z,parked.z);
  assert.equal(start().drone,0);
});

test('the driver glass and three live rear views follow the actual seat and sight lines',()=>{
  const shot='--pose -383.82 -765 13.13 --vfov 50';
  const options={width:1280,height:720,quality:2,shadows:7,water:true,steps:0};
  for(const [dx,dy,mask] of [[0,0,0],[-185,15,1],[240,15,2],[65,-70,4]]) {
    sim.shot(shot);
    const {header:h,draws}=sim.frame({...options,input:{dx,dy}});
    const [visible,...end]=new Uint32Array(h.buffer,664*4,4);
    assert.equal(visible,mask);
    near(h[743],1);
    const dot=(a,b)=>h[a]*h[b]+h[a+1]*h[b+1]+h[a+2]*h[b+2];
    let first=new Uint32Array(h.buffer)[5];
    for(let i=0;i<3;i++){
      if(visible&(1<<i)) {
        assert.ok(end[i]>first);
        const forward=676+20*i;
        near(dot(forward,forward),1);
        assert.ok(dot(forward,20)<-.3); // behind the camera
        assert.ok(dot(forward,736)>.95); // looking back along the car
      } else assert.equal(end[i],first);
      first=end[i];
    }
    assert.equal(first*5,draws.length);
  }
  sim.shot(shot);
  sim.action('C');
  const {header}=sim.frame(options);
  assert.equal(header[743],0);
  assert.equal(new Uint32Array(header.buffer)[664],0);
  sim.shot('--vfov 50');
});

test('stereo output is finite and contains a signal under throttle',()=>{
  start();
  sim.tick(180,{gas:1});
  const samples=sim.sound(4096);
  assert.equal(samples.length,8192);
  assert.ok(samples.every(Number.isFinite));
  assert.ok(samples.some(x=>Math.abs(x)>.0001));
});

test('rigid history follows rotation, translation and unique vehicle IDs',()=>{
  // Bases occupy columns. The fourth component of each column stores one
  // coordinate of the translation. A vertex local (2,1,3) maps to (7,4,0).
  const a=[0,0,1,10, 0,1,0,3, -1,0,0,-2];
  const b=[1,0,0,3, 0,1,0,2, 0,0,1,5];
  const out=new Float32Array(2000);
  motionRows(out,0,a,b);
  for(const [i,v] of [5,3,8].entries())
    near(out[i*4]*7+out[i*4+1]*4+out[i*4+3],v);
  const instance=(pose,id)=>[...pose,1,1,1,-id];
  const snapshot=new Float32Array([...instance(b,86),...instance(b,0)]);
  const {current,count}=matchVehicles(out,snapshot,2,null);
  assert.equal(count,0);
  const now=new Float32Array([...instance(a,3),...instance(a,86),...instance(a,86)]);
  const result=matchVehicles(out,now,3,current);
  assert.equal(result.count,1);
  assert.equal(now[15],-2);
  assert.ok(out.slice(239*4+12,239*4+24).every(x=>x===0));
  assert.equal(now[31],-1);
  assert.equal(now[47],-1);
});

test('the four spinning LC300 wheels separately reproject their actual contact poses',()=>{
  sim.shot('--pose -383.82 -765 13.13 --camera chase --vfov 50');
  const uniforms=new Float32Array(239*4+maxMotions*12+16);
  function pose(steps,prior) {
    const {header,objects}=sim.frame({width:1280,height:720,quality:2,shadows:7,water:true,
      steps,input:{gas:1,turn:.2}});
    return matchVehicles(uniforms,objects,new Uint32Array(header.buffer)[10],prior).current;
  }
  const beginning=pose(0);
  const a=pose(100,beginning);
  const b=pose(4,a);
  const parts=[8,9,10,11,12];
  assert.equal(new Set(parts.map(k=>b.get(k).slot)).size,5);
  for(const key of parts) {
    const last=a.get(key),now=b.get(key);
    assert.equal(now.slot,last.slot);
    if(key!==8) assert.ok(Math.abs(last.pose[5]-now.pose[5])+Math.abs(last.pose[6]-now.pose[6])>.02);
    // Transform a point away from the hub in both frames, independently
    // of motionRows. Both steering lock and mirrored spin affect the result.
    const onWheel=p=>[0,1,2].map(i=>p[i]+.31*p[i+4]-.17*p[i+8]+p[4*i+3]);
    const point=onWheel(now.pose),expected=onWheel(last.pose);
    for(let i=0;i<3;i++) {
      const base=239*4+(now.slot-1)*12+i*4;
      near(point.reduce((sum,x,j)=>sum+x*uniforms[base+j],uniforms[base+3]),expected[i],.0001);
    }
  }
  sim.shot('--vfov 50');
});

test('retired part IDs are unavailable for a frame even when all slots fill up',()=>{
  const u=new Float32Array(239*4+maxMotions*12+16);
  const fill=start=>{
    const instances=new Float32Array((maxMotions+1)*16);
    for(let i=0;i<=maxMotions;i++) instances[16*i+15]=-start-i;
    return instances;
  };
  const a=matchVehicles(u,fill(1),maxMotions+1);
  assert.equal(a.current.get(maxMotions+1).slot,0);
  const b=matchVehicles(u,fill(500),maxMotions+1,a.current);
  assert.equal(b.current.get(500).slot,0);
  const c=matchVehicles(u,fill(500),maxMotions+1,b.current);
  assert.equal(c.current.get(500).slot,1);
  assert.equal(c.count,0);
});
