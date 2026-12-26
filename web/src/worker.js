import {resource} from './files.js';
import Pearl from '../engine/pearl.mjs';
import { Simulation, stages } from './simulation.js';
import {mountWorld} from './archive.js';

let sim,timer,input={},lastTime=0,lastReport=0,serial=0,horizon=0;
// Don't drive blind through a suspended compositor, GPU stall or debugger
// pause. Run at full speed between normal frames, keeping at most 250 ms
// of *simulated* movement after the last frame request. Discard stalled
// wall time instead of replaying a stale throttle when the GPU recovers.
const maxLead=250;

// Time the controls at their arrival in this worker. A slow compositor or
// an expensive draw cannot skip a tap between two animation frames. Physics
// uses fixed 1/120 s steps. Camera manifests never start this real-time clock.
function advance() {
  if(!timer) return;
  const now=performance.now();
  const seconds=Math.max(0,Math.min(now,horizon)-lastTime)*.001;
  lastTime=now;
  if(!seconds) return;
  const stats=sim.advance({seconds,input});
  input.dx=input.dy=0;
  if(now-lastReport>100) {
    postMessage({type:'status',stats,serial});
    lastReport=now;
  }
}
function clock(running) {
  if(timer) {advance();clearInterval(timer);timer=null;}
  input={};
  sim.action('Q');
  if(running) {
    lastTime=performance.now();
    horizon=lastTime+maxLead;
    timer=setInterval(()=>{
      try {advance();}
      catch(e) {clearInterval(timer);timer=null;error(e);}
    },8);
  }
}
const engineFile = name => resource('engine/'+name.split('/').pop());
const error = e => postMessage({type:'error',message:e.message||String(e)});
async function init() {
  // Stream-compile the module while the map and ambient field download.
  const [wasm,data]=await Promise.all([
    Pearl({locateFile:engineFile,printErr:text=>console.info(text),onAbort:error}),
    fetch(engineFile('pearl.data')).then(response=>{
      if(!response.ok) throw Error('Could not download island data');
      return response.arrayBuffer();
    })]);
  sim=new Simulation(mountWorld(wasm,data));
  for(let i=0;i<stages.length;i++) {
    postMessage({type:'loading',stage:stages[i],i});
    const layer=sim.build(i);
    const transfer=[layer.vertices.buffer,layer.indices.buffer];
    if(layer.grid) transfer.push(layer.grid.buffer);
    postMessage({type:'layer',...layer},transfer);
  }
  wasm._releaseUpload();
  postMessage({type:'ready',stats:sim.tick(0)});
}
self.onmessage = ({data:d}) => {
  try {
    if(timer && ['action','input','frame','place','lighting'].includes(d.type)) advance();
    serial=d.serial??serial;
    switch(d.type) {
      case 'clock': clock(d.running);break;
      case 'input': input=d.input;break;
      case 'init': init().catch(error); break;
      case 'action': sim.action(d.key); break;
      case 'lighting': sim.w._lighting(d.sun,d.haze,d.clear); break;
      case 'place': sim.w._placeCar(d.x,d.z,d.yaw); break;
      case 'shot': sim.shot(d.options); break;
      case 'frame': {
        horizon=performance.now()+maxLead;
        const packet=sim.frame(d);
        postMessage({type:'frame',generation:d.generation,...packet},Object.values(packet).map(a=>a.buffer));
        break;
      }
      case 'audio': {
        const audio=sim.sound(d.n);
        postMessage({type:'audio',audio,id:d.id},[audio.buffer]);
        break;
      }
    }
  } catch(e) {error(e);}
};
