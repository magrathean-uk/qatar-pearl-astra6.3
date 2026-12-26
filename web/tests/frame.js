// The browser capture driver and the interactive UI share the renderer,
// worker, C++ camera parser and fixed-step world. No input clock in this mode.
import {Renderer} from './renderer.js';
import {GPU} from './gpu.js';

const canvas=document.querySelector('canvas');
const useGL=new URL(location.href).searchParams.get('renderer')==='webgl';
const onError=message=>{
  window.failure=String(message);
  console.error(message);
  rendering?.reject(Error(message));
};
let rendering;
const renderer=(!useGL && await GPU.create(canvas,onError)) || new Renderer(canvas);
const worker=new Worker(new URL('./worker.js',import.meta.url),{type:'module'});
const programs=renderer.init();
programs.catch(onError);
window.rr=renderer;
window.backend=renderer.gpu?'WebGPU':'WebGL2';
worker.onerror=e=>onError(e.message);
worker.onmessage=async({data})=>{
  try {
    if(data.type==='error') throw Error(data.message);
    if(data.type==='layer') renderer.upload(data);
    if(data.type==='ready') {
      await programs;
      window.ready=true;
    }
    if(data.type==='frame') {
      const {options,resolve}=rendering;
      const before=performance.now();
      const state=renderer.render(data,options);
      // Serialise immediately, while the current presentation texture exists.
      const pixels=options.read?canvas.toDataURL():null;
      if(!pixels && renderer.gpu) await renderer.gpu.queue.onSubmittedWorkDone();
      window.lastFrame={...state,renderMs:performance.now()-before,
        backend:window.backend,device:renderer.device,triangles:renderer.triangles,
        moving:renderer.motionCount,reflection:renderer.pond};
      rendering=null;
      resolve(pixels);
    }
  } catch(error) {onError(error);}
};
worker.postMessage({type:'init'});
window.frame=({key,shot,steps=0,width=1024,height=576,quality=1,shadows=7,water=false,
               temporal=false,read=true,input,reset=false,software=false}={})=>{
  if(window.failure) throw Error(window.failure);
  if(rendering) throw Error('Previous frame still pending');
  if(reset) renderer.invalidate();
  if(canvas.width!==width || canvas.height!==height) {canvas.width=width;canvas.height=height;}
  if(shot) worker.postMessage({type:'shot',options:shot});
  if(key) for(const k of key) worker.postMessage({type:'action',key:k});
  const options={type:'frame',width,height,quality,shadows,water,steps,temporal,input,read,software};
  return new Promise((resolve,reject)=>{rendering={options,resolve,reject};worker.postMessage(options);});
};
