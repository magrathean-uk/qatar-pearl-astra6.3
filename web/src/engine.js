import { Renderer } from './renderer.js';
import { GPU } from './gpu.js';
import { resource } from './files.js';

// GPU work is allowed to trail the simulation by at most two frames. The
// worker keeps steering, audio and the 120 Hz transmission running even
// when either graphics backend is temporarily saturated.
const pixelLimits=[1_050_000,2_300_000,8_294_400];
export class Engine {
  constructor(canvas,hooks) {
    this.canvas=canvas;
    this.hooks=hooks;
    this.generation=0;
    this.quality='auto';
    this.cap=60;
    this.desired=1;
    this.epoch=0;
    this.scale=1;
    this.pending=false;
    this.running=false;
    this.fences=[];
    this.invalidate();
  }
  async init(forceGL=false) {
    const epoch=++this.epoch;
    const ownsDevice=()=>epoch===this.epoch;
    let failed=false;
    const fail=message=>{
      if(!ownsDevice() || failed) return;
      failed=true;
      this.stop();
      this.hooks.error(String(message),!forceGL && !!this.renderer?.gpu);
    };
    try {
      if(!forceGL) {
        try {this.renderer=await GPU.create(this.canvas,fail);}
        catch(error) {console.warn('WebGPU unavailable',error);}
      }
      if(!this.renderer) this.renderer=new Renderer(this.canvas);
      const r=this.renderer;
      this.hooks.device(r);
      if(r.gl) this.canvas.addEventListener('webglcontextlost',e=>{
        e.preventDefault();
        fail('The graphics context was lost. Reload to restore the island.');
      });
      this.desired=r.software?0:1;
      this.scale=r.software?.62:1;
      this.ready=false;
      const pipelines=r.init();
      pipelines.catch(fail);
      const worker=this.worker=new Worker(resource('src/worker.js'),{type:'module',name:'Pearl · 120 Hz'});
      worker.onerror=e=>fail(e.message || 'Could not load the driving engine');
      worker.onmessage=async({data})=>{
        if(!ownsDevice() || failed) return;
        try {
          switch(data.type) {
            case 'error': fail(data.message);break;
            case 'loading': this.hooks.progress(data.stage,data.i);break;
            case 'layer': r.upload(data);break;
            case 'ready':
              await pipelines;
              if(!ownsDevice() || failed) return;
              this.ready=true;
              this.hooks.ready(data.stats,r);
              break;
            case 'audio': this.hooks.audio(data.audio,data.id);break;
            case 'status':
              if(data.serial===this.generation) this.hooks.status(data.stats);
              break;
            case 'frame':
              this.pending=false;
              if(data.generation!==this.generation) break;
              this.present(data);
              break;
          }
        } catch(error){fail(error);}
      };
      worker.postMessage({type:'init'});
    } catch(error) {fail(error);}
  }
  dispose() {
    this.stop();
    this.epoch++;
    this.worker?.terminate();
    this.renderer?.gpu?.destroy();
    this.renderer?.gl?.getExtension('WEBGL_lose_context')?.loseContext();
  }
  send(message) { this.worker.postMessage({...message,serial:this.generation}); }
  action(key) {
    if('0123456789TIJVGEFKXZCLNHBUDA'.includes(key)) this.invalidate();
    this.send({type:'action',key});
  }
  invalidate() {
    this.generation++;
    this.lastFrame=-Infinity;
    this.lastPresented=0;
    this.measurements=[];
    this.lastTuned=performance.now();
    this.renderer?.invalidate();
  }
  start() {
    if(this.running || !this.ready) return;
    this.running=true;
    this.previousInput=null;
    this.send({type:'clock',running:true});
    this.inputs();
    this.lastFrame=-Infinity;
    this.lastPresented=0;
    this.id=requestAnimationFrame(this.animate);
  }
  stop() {
    this.running=false;
    cancelAnimationFrame(this.id);
    if(this.ready) this.send({type:'clock',running:false});
  }
  size() {
    const q=this.quality==='auto'?this.desired:+this.quality;
    const w=this.canvas.clientWidth||innerWidth,h=this.canvas.clientHeight||innerHeight;
    const scale=this.quality==='auto'?this.scale:1;
    const ratio=Math.min(devicePixelRatio, Math.sqrt(pixelLimits[q]/(w*h)),4096/Math.max(w,h))*scale;
    const width=Math.max(2,2*Math.round(w*ratio/2)),height=Math.max(2,2*Math.round(h*ratio/2));
    return {width,height,quality:q};
  }
  options() {
    const r=this.renderer;
    const {width,height,quality:q}=this.size();
    const frame=r.frameNo;
    const resized=this.canvas.width!==width || this.canvas.height!==height || this.lastQuality!==q;
    const first=!r.samples || resized;
    const frequency=q===2?[1,3,9]:q===1?[1,5]:[3,12];
    let shadows=0;
    frequency.forEach((period,j)=>{
      if(first||!r.maps?.[j]||frame%period===0) shadows|=1<<j;
    });
    return {width,height,shadows,quality:q,software:q===0 && r.software,temporal:q>0,water:q>0 && r.waterVisible!==false};
  }
  freeSlot() {
    const gl=this.renderer.gl;
    if(gl) {
      while(this.fences.length) {
        const first=this.fences[0];
        if(gl.clientWaitSync(first,0,0)===gl.TIMEOUT_EXPIRED) break;
        gl.deleteSync(first);
        this.fences.shift();
      }
    }
    return this.fences.length < (this.renderer.software ? 1:2);
  }
  inputs() {
    if(!this.running) return;
    const input=this.hooks.controls();
    if(!this.running)return;
    if(!this.previousInput || input.dx || input.dy ||
       Object.keys(input).some(k=>input[k]!==this.previousInput[k])) {
      this.send({type:'input',input});
      this.previousInput=input;
    }
  }
  animate=now=>{
    if(!this.running) return;
    this.id=requestAnimationFrame(this.animate);
    this.inputs();
    // Keep the camera and gestures on the presentation clock, including
    // while a slower adapter is still drawing the previous city view.
    const eye=this.hooks.eye?.(now,this.canvas.clientWidth/Math.max(1,this.canvas.clientHeight));
    if(!this.running || this.pending || now-this.lastFrame<1000/this.cap-1.9 || !this.freeSlot()) return;
    this.pending=true;
    this.lastFrame=now;
    this.frameOptions=this.options();
    this.frameOptions.eye=eye;
    this.send({type:'frame',generation:this.generation,...this.frameOptions});
  };
  present(packet) {
    const o=this.frameOptions;
    const r=this.renderer;
    if(this.canvas.width!==o.width || this.canvas.height!==o.height) {
      this.canvas.width=o.width;
      this.canvas.height=o.height;
    }
    const status=r.render(packet,o);
    this.lastQuality=o.quality;
    if(r.gpu) {
      const done=r.gpu.queue.onSubmittedWorkDone();
      this.fences.push(done);
      const drained=()=>{if(this.fences[0]===done) this.fences.shift();};
      done.then(drained,drained);
    } else {
      const gl=r.gl;
      this.fences.push(gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE,0));
      gl.flush();
    }
    const now=performance.now();
    if(this.lastPresented && this.running) this.tune(now,now-this.lastPresented);
    this.lastPresented=now;
    this.hooks.status(status);
    this.hooks.present(r,o);
  }
  tune(now,ms) {
    this.measurements.push(ms);
    if(this.measurements.length<45 && now-this.lastTuned<4000) return;
    const times=this.measurements;
    const mean=times.reduce((a,b)=>a+b,0)/times.length;
    this.fps=Math.round(10000/mean)/10;
    this.measurements=[];
    if(this.quality!=='auto'||this.renderer.software||now-this.lastTuned<3000) return;
    this.lastTuned=now;
    const ideal=1000/this.cap;
    if(mean>ideal*1.34) {
      if(this.desired===2) this.desired=1;
      else if(this.scale>.78) this.scale=Math.max(.76,this.scale-.12);
      else this.desired=0;
    } else if(mean<ideal*1.06) {
      if(this.scale<1) this.scale=Math.min(1,this.scale+.08);
      else if(this.desired===0) this.desired=1;
    }
  }
}
