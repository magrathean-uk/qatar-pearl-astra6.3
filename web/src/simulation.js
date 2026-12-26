// These bindings also run in Node for deterministic drives and camera tests.
export const stages = ['Coastline','Roads & bridges','Districts','Landmarks','Gardens','Street life','Traffic'];
const fields = ['x','y','z','yaw','speed','distance','hits','onRoad','contacts','pilot','camera',
  'night','haze','clear','sun','traffic','seconds','drone','parked','segments','objects',
  'recessMeshes','lamps','gear'];
export function state(data) {
  return Object.fromEntries(fields.map((key,i)=>[key,data[i]]));
}
export class Simulation {
  constructor(wasm,seed=0) {
    this.w = wasm;
    if (!wasm._loadWorld(seed)) throw Error('World data is missing or corrupt.');
    this.remainder = 0;
  }
  build(i) {
    const w=this.w, p=w._buildLayer(i)>>>2;
    const [v,n,t,m,meshes,g,bytes]=w.HEAPU32.subarray(p,p+7);
    return {i, meshes, vertices:w.HEAPU8.slice(v,v+n), indices:w.HEAPU8.slice(t,t+m),grid:bytes?w.HEAPU8.slice(g,g+bytes):null};
  }
  action(key) { this.w._action(key.charCodeAt(0)); }
  shot(options) {
    const text = new TextEncoder().encode(options+'\0');
    if(text.length>1024) throw Error('Camera description too long');
    const p=this.w._shotBuffer();
    this.w.HEAPU8.set(text,p);
    if(!this.w._setShot()) throw Error('Invalid camera description');
  }
  tick(steps, input={}) {
    const {gas=0,brake=0,turn=0,hand=0,reverse=0,pad=0,x=0,y=0,dx=0,dy=0,lift=0,fast=0,behind=0}=input;
    const p=this.w._tick(steps,gas,brake,turn,hand,reverse,pad,x,y,dx,dy,lift,fast,behind)>>>2;
    const result=state(this.w.HEAPF32.subarray(p,p+24));
    result.canReturn=!!this.w._canReturn();
    result.endOfRoad=!!(result.pilot && Math.abs(result.speed)<.3 && result.distance>1 && this.w._endOfRoad());
    return result;
  }
  advance({seconds=0,input,steps}) {
    this.remainder+=Math.min(seconds,0.1)*120;
    if (steps===undefined) {
      steps=Math.floor(this.remainder);
      this.remainder-=steps;
    }
    return this.tick(steps,input);
  }
  frame(options) {
    const {width,height,quality,shadows,water}=options;
    this.advance(options);
    if(options.eye)this.w._observe(...options.eye);
    const w=this.w, p=w._renderFrame(width,height,options.software?-1:quality,shadows,water)>>>2;
    const [instances,count,t,c]=w.HEAPU32.subarray(p+6,p+10);
    const header=w.HEAPF32.slice(p,p+744);
    return {header, objects:w.HEAPF32.slice(t>>>2,(t>>>2)+instances*16),
      draws:w.HEAPU32.slice(c>>>2,(c>>>2)+count*5)};
  }
  sound(n) {
    const p=this.w._stereo(n)>>>2;
    return this.w.HEAPF32.slice(p,p+2*n);
  }
}
