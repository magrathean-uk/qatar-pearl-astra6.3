// Optional offscreen WebGPU capture. Uses the browser's exact GPU class,
// WGSL and Wasm. It does not load the UI or measure browser frame rates.
// npm run build && npm install --prefix build/dawn webgpu@0.6.2
// node web/tests/dawn.mjs web/tests/cameras/streets.txt --seconds 60
import {parseArgs} from 'node:util';
import {open,readFile,mkdir,rename,stat} from 'node:fs/promises';
import {resolve} from 'node:path';
import {pathToFileURL} from 'node:url';
import {spawn} from 'node:child_process';
import {once} from 'node:events';
import sharp from 'sharp';
import {GPU} from '../src/gpu.js';
import {buildWorld} from './world.mjs';

const {positionals,values:o}=parseArgs({allowPositionals:true,options:{
  output:{type:'string',default:'build/dawn-frames'},match:{type:'string',default:'.'},
  width:{type:'string',default:'1280'},height:{type:'string',default:'720'},
  quality:{type:'string',default:'2'},samples:{type:'string',default:'4'},
  seconds:{type:'string',default:'0'},fps:{type:'string',default:'24'},
  arrival:{type:'boolean'},dry:{type:'boolean'},resume:{type:'boolean'},
  backend:{type:'string'},stills:{type:'boolean'}
}});
const width=+o.width,height=+o.height,quality=+o.quality,samples=+o.samples,fps=+o.fps;
const seconds=+o.seconds,frames=seconds?Math.floor(seconds*fps):1;
if(![width,height,quality,samples,fps,frames].every(Number.isInteger)
   ||Math.min(width,height,samples,fps,frames)<1 || Math.max(width,height)>8192
   ||quality<0 || quality>2 || samples>64 || fps>120 || !Number.isFinite(seconds)
   ||(seconds && ((width|height)&1))) throw Error('Invalid capture options');
const match=new RegExp(o.match);
const jobs=[];
for(const file of positionals) {
  const manifest=await readFile(file,'utf8');
  for(const line of manifest.split('\n')) {
    const entry=line.split('#')[0].trim();
    if(!entry) continue;
    const parts=entry.match(/^([a-zA-Z0-9._-]+)\.png\s+(.+)$/);
    if(!parts) throw Error('Expected camera name and arguments in '+entry);
    if(!match.test(parts[1]+'.png')) continue;
    const name=parts[1],shot=(o.arrival?'--arrival ':'')+parts[2];
    const t=+(shot.match(/(?:^|\s)--time\s+(\S+)/)?.[1]||0);
    const start=Math.trunc(Math.fround(Math.fround(t)*120));
    if(!Number.isSafeInteger(start)||start<0) throw Error('Invalid time in '+entry);
    const file=resolve(o.output,name+(seconds?'.mp4':'.png'));
    jobs.push({name,shot,start,file});
  }
}
if(!jobs.length) throw Error('No matching camera in the supplied manifests.');
if(new Set(jobs.map(j=>j.name)).size!==jobs.length) throw Error('Duplicate output name.');
await mkdir(o.output,{recursive:true});
const path=resolve(process.env.PEARL_DAWN||'build/dawn/node_modules/webgpu','index.js');
const {create,globals}=await import(pathToFileURL(path));
Object.assign(globalThis,globals);
const gpu=create(o.backend?['backend='+o.backend]:[]);
Object.defineProperty(navigator,'gpu',{value:gpu});
const adapter=await gpu.requestAdapter({powerPreference:'high-performance'});
if(!adapter) throw Error('No WebGPU adapter found');
const device=await adapter.requestDevice();
let failure;
device.addEventListener('uncapturederror',e=>{failure=e.error;console.error(failure);});
device.lost.then(e=>{if(e.reason!=='destroyed') failure=Error(e.message||'Device lost');});
const name=adapter.info.description||adapter.info.device||adapter.info.vendor;
console.log('Dawn adapter',name);

// Node has no presentation surface or ImageBitmap. Read only files from
// the build and use the same alpha convention as browser bitmap uploads.
const files=new URL('../../build/web/',import.meta.url);
const src=new URL('../',import.meta.url);
globalThis.fetch=async url=>{
  if(!url.startsWith(src.href)) throw Error('Unexpected resource '+url);
  return new Response(await readFile(new URL(url.slice(src.href.length),files)));
};
globalThis.createImageBitmap=async blob=>{
  const {data,info}=await sharp(await blob.arrayBuffer()).ensureAlpha().raw().toBuffer({resolveWithObject:true});
  return {...info,data,close(){}};
};
device.queue.copyExternalImageToTexture=({source},{texture,origin,premultipliedAlpha},size)=>{
  const {width,data}=source;
  if(premultipliedAlpha) for(let i=0;i<data.length;i+=4) for(let k=0;k<3;k++) {
    data[i+k]=Math.round(data[i+k]*data[i+3]/255);
  }
  device.queue.writeTexture({texture,origin},data,{bytesPerRow:width*4},size);
};
const format='rgba8unorm',stride=Math.ceil(width/64)*256;
const output=device.createTexture({format,size:[width,height],
  usage:GPUTextureUsage.RENDER_ATTACHMENT|GPUTextureUsage.COPY_SRC});
const buffer=device.createBuffer({size:stride*height,usage:GPUBufferUsage.MAP_READ|GPUBufferUsage.COPY_DST});
const canvas={getContext:()=>({configure(){},getCurrentTexture:()=>output})};
const renderer=new GPU(canvas,device,adapter.info);
renderer.format=format;
const [sim]=await Promise.all([buildWorld(0,part=>renderer.upload(part)),renderer.init()]);
await device.queue.onSubmittedWorkDone();
if(failure) throw failure;
async function pixels() {
  const encoder=device.createCommandEncoder();
  encoder.copyTextureToBuffer({texture:output},{buffer,bytesPerRow:stride},[width,height]);
  device.queue.submit([encoder.finish()]);
  await buffer.mapAsync(GPUMapMode.READ);
  const raw=Buffer.from(buffer.getMappedRange());
  const data=Buffer.allocUnsafe(width*height*4);
  if(stride===4*width) raw.copy(data);
  else for(let y=0;y<height;y++) raw.copy(data,4*width*y,y*stride,y*stride+4*width);
  buffer.unmap();
  if(failure) throw failure;
  return data;
}
function movie(file) {
  const child=spawn('ffmpeg',['-hide_banner','-loglevel','error','-y','-f','rawvideo',
    '-pixel_format','rgba','-video_size',width+'x'+height,'-framerate',String(fps),'-i','pipe:0',
    '-an','-c:v','libx264','-threads','2','-crf','17','-preset','veryfast',
    '-vf','scale=out_color_matrix=bt709','-colorspace','bt709','-color_primaries','bt709',
    '-color_trc','bt709','-pix_fmt','yuv420p','-movflags','+faststart',file],
    {stdio:['pipe','ignore','inherit']});
  const done=once(child,'close').catch(error=>{failure=error;return [-1];});
  child.stdin.on('error',e=>{failure=e;});
  return {
    async push(data) {
      if(failure)throw failure;
      await new Promise((accept,reject)=>child.stdin.write(data,error=>error?reject(error):accept()));
    },
    async finish() {
      child.stdin.end();
      const [code]=await done;
      if(failure) throw failure;
      if(code!==0) throw Error('ffmpeg exited with '+code);
    }
  };
}
const png=(file,data)=>sharp(data,{raw:{width,height,channels:4}}).removeAlpha().png({compressionLevel:4}).toFile(file);
async function shoot({name:camera,shot,start,file}) {
  if(o.resume && (await stat(file).catch(()=>null))?.size>0) return;
  const tmp=resolve(o.output,camera+'.tmp.mp4');
  const log=await open(resolve(o.output,camera+'.jsonl'),'w');
  const clip=seconds?movie(tmp):null;
  const options={width,height,quality,temporal:samples>1||frames>1,water:!o.dry};
  const begin=performance.now();
  let last=0;
  try {
    sim.shot(shot);
    renderer.invalidate();
    for(let frame=0;frame<frames;frame++) {
      const tick=start+Math.round(frame*120/fps);
      const time=performance.now();
      let status;
      for(let s=0;s<(frame?1:samples);s++) {
        const shadows=s?0:frame%9===0?7:frame%3===0?3:1;
        const opts={...options,shadows,steps:tick-last};
        const packet=sim.frame(opts);
        status=renderer.render(packet,opts);
        last=tick;
      }
      const data=await pixels();
      const readbackMs=performance.now()-time;
      if(clip) {
        await clip.push(data);
        if(o.stills && (frame%fps===0 || frame===frames-1))
          await png(resolve(o.output,camera+'-'+String(frame).padStart(5,'0')+'.png'),data);
      } else await png(file,data);
      await log.write(JSON.stringify({camera,shot,frame,tick,width,height,quality,readbackMs,
        adapter:name,reflection:renderer.pond,moving:renderer.motionCount,...status})+'\n');
      if(frame%fps===0 || frame===frames-1) console.log(camera,frame+1+'/'+frames,
        status.distance.toFixed(1)+' m',status.hits+' hits',((performance.now()-begin)/1000).toFixed(1)+' s');
    }
  } finally {
    await log.close();
    await clip?.finish();
  }
  if(clip) await rename(tmp,file);
}
try {
  for(const job of jobs) await shoot(job);
} finally {
  buffer.destroy();
  output.destroy();
  device.destroy();
  // Dawn's native instance is retained while navigator.gpu is in scope.
  await new Promise(accept=>process.stdout.write('',accept));
}
process.exit(0);
