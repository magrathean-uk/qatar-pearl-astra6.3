import {resource} from './files.js';
import {Feedback} from './feedback.js';
// Native WebGPU path. Mesh uploads are immutable. The only geometry traffic
// per frame is the compact array of currently visible instance transforms.
import {image,unpack,nearestProbes} from './textures.js';
import {state} from './simulation.js';
import {maxMotions,matchVehicles} from './motion.js';
const cabinOffset=239*4+maxMotions*12;

const samplePattern=[[.125,-.375],[-.125,.375],[.375,.125],[-.375,-.125],
  [.0625,.1875],[-.1875,-.3125],[.3125,-.0625],[-.4375,.4375]];
const geometry=[
  {arrayStride:28,attributes:['float32x3','float32x2','uint8x4','uint8x4'].map((format,i)=>
    ({format,shaderLocation:i,offset:[0,12,20,24][i]}))},
  {arrayStride:64,stepMode:'instance',attributes:[0,1,2,3].map(i=>
    ({format:'float32x4',shaderLocation:4+i,offset:16*i}))}
];
const colour='rgba8unorm',hdr='rgba16float',depth='depth32float';
const shader=async name=>{
  const r=await fetch(resource('shaders/'+name+'.wgsl'));
  if (!r.ok) throw Error('Could not read '+name+' shader');
  return r.text();
};
const attachment=(view,clearValue=[0,0,0,0])=>({view,loadOp:'clear',storeOp:'store',clearValue});
const depthAttachment=(view,inverted=true,keep=true)=>({view,depthLoadOp:'clear',
  depthStoreOp:keep?'store':'discard',depthClearValue:inverted?0:1});
const sampler=(device,options={})=>device.createSampler({
  magFilter:'linear',minFilter:'linear',mipmapFilter:'linear',...options});
const view=(tex,layer,mip=0)=>tex.createView(layer===undefined?{}:{
  dimension:'2d',baseArrayLayer:layer,arrayLayerCount:1,baseMipLevel:mip,mipLevelCount:1});

export async function pipelines(device,format) {
  const [common,world,lighting,optics,mip,streets,interiors,cabins,aggregate,foliage,windscreen,spray,fountains,instruments]=await Promise.all(
    ['common','world','lighting','optics','mipmap','streets','interiors','cabins','aggregate','foliage','windscreen',
      'spray','fountains','instruments'].map(shader));
  const module=(label,code)=>device.createShaderModule({label,code});
  const scene=module('Street materials',common+streets+interiors+cabins+foliage+fountains+world+instruments);
  const light=module('Deferred lighting',common+lighting);
  const post=module('Reflections and optics',common+optics+windscreen);
  const mips=module('Surface mipmaps',mip);
  const stones=module('Dry road aggregate',aggregate);
  const jets=module('Lawn and lagoon jets',common+spray);
  for(const source of [scene,light,post,mips,stones,jets]) {
    const info=await source.getCompilationInfo();
    const errors=info.messages.filter(m=>m.type==='error');
    if(errors.length) throw Error(source.label+' '+errors.map(m=>m.lineNum+' '+m.message).join('\n'));
  }
  const frag=GPUShaderStage.FRAGMENT;
  const layout=(label,types,vertex=[])=>device.createBindGroupLayout({label,entries:types.map((kind,binding)=>{
    const entry={binding,visibility:frag};
    if(vertex.includes(binding)) entry.visibility|=GPUShaderStage.VERTEX;
    if(kind==='uniform') {entry.buffer={type:kind};entry.visibility|=GPUShaderStage.VERTEX;}
    else if(kind==='storage') entry.buffer={type:'read-only-storage'};
    else if(kind==='filtering'||kind==='comparison') entry.sampler={type:kind};
    else entry.texture={sampleType:kind.startsWith('depth')?'depth':kind==='uint'?'uint':'float',
        viewDimension:kind.endsWith('array')?'2d-array':'2d'};
    return entry;
  })});
  const layouts={
    scene:layout('View and local lights',['uniform']),
    material:layout('Surface tiles',['filtering','array','array','array','2d','filtering','2d']),
    cabin:layout('Driver mirrors and instruments',['array','2d']),
    field:layout('Baked illumination',['filtering','filtering','comparison',...Array(6).fill('2d')],[0,5]),
    light:layout('G-buffer and sun',['depth','2d','2d','depth-array','2d','depth','storage']),
    optics:layout('Temporal input',['filtering','2d','2d','depth','2d','2d','uint','depth-array','comparison','uint']),
    reduce:layout('Image pair',['filtering','2d'])
  };
  const pipe=(label,impl,groups,vertex,fragment,outputs,constants={},useDepth=false)=>{
    const desc={
      label, layout:device.createPipelineLayout({bindGroupLayouts:groups.map(key=>layouts[key])}),
      vertex:{module:impl,entryPoint:vertex,buffers:useDepth===true?geometry:[],constants},

      primitive:{topology:'triangle-list',cullMode:'none'}
    };
    if(fragment) desc.fragment={module:impl,entryPoint:fragment,
      targets:outputs.map(output=>typeof output==='string'?{format:output}:output)};
    if(useDepth) desc.depthStencil={format:depth,depthWriteEnabled:true,depthCompare:vertex==='shadow'?'less':'greater'};
    if(useDepth==='sky') desc.depthStencil={format:depth,depthWriteEnabled:false,depthCompare:'always'};
    return device.createRenderPipelineAsync(desc);
  };
  const geo=['scene','material'],opt=['scene','optics'];
  // Spray blends with the HDR lighting in the same pass. Preserve the
  // clear-coat channel for the subsequent screen-space reflections.
  const wet=[{format:hdr,writeMask:GPUColorWrite.RED|GPUColorWrite.GREEN|GPUColorWrite.BLUE,
    blend:{color:{srcFactor:'one',dstFactor:'one-minus-src-alpha'},alpha:{}}}];
  const items={
    seed:device.createComputePipelineAsync({label:'Fractured stone',layout:'auto',
      compute:{module:stones,entryPoint:'seedAggregate'}}),
    world:pipe('Opaque street geometry',scene,[...geo,'cabin'],'world','opaque',[colour,colour,'r8uint'],{},true),
    worldMask:pipe('Cutout street geometry',scene,[...geo,'cabin'],'world','gbuffer',[colour,colour,'r8uint'],{},true),
    rearSky:pipe('Sky behind driver',light,['scene','field'],'screen','rearSky',[hdr],{},'sky'),
    rear:pipe('Traffic behind driver',scene,geo,'world','rearSurface',[hdr],{},true),
    mirror:pipe('Planar water reflection',scene,geo,'mirror','mirrored',[colour],{},true),
    light:pipe('Sun and ambient light',light,['scene','field','light'],'meteredScreen','illuminate',[hdr]),
    lawn:pipe('Qanat sprinklers',jets,['scene','field','light'],'lawnBounds','sprinkler',wet),
    lagoon:pipe('Porto Arabia lagoon',jets,['scene','field','light'],'lagoonBounds','aerator',wet),
    resolve:pipe('Temporal resolve',post,opt,'screen','resolve',[hdr]),
    glow:pipe('Thresholded bloom',post,opt,'screen','diffusion',[hdr]),
    display:pipe('Film response',post,opt,'screen','display',[format]),
    reduce:pipe('Mip chain',mips,['reduce'],'main','reduce',[colour])
  };
  for(let j=0;j<3;j++) {
    items['sun'+j]=pipe('Opaque sun cascade '+j,scene,geo,'shadow',null,[],{cascade:j},true);
    items['sun'+j+'Mask']=pipe('Cutout sun cascade '+j,scene,geo,'shadow','cutout',[],{cascade:j},true);
  }
  return {layouts,programs:Object.fromEntries(await Promise.all(Object.entries(items).map(async([k,v])=>[k,await v])))};
}

export class GPU {
  static async create(canvas,onLost) {
    if (!navigator.gpu) return null;
    const adapter=await navigator.gpu.requestAdapter({powerPreference:'high-performance'});
    if(!adapter) return null;
    const requiredFeatures=adapter.features.has('timestamp-query')?['timestamp-query']:[];
    const device=await adapter.requestDevice({requiredFeatures});
    const result=new GPU(canvas,device,adapter.info);
    device.lost.then(reason=>{if(reason.reason!=='destroyed') onLost(reason.message||'Device lost');});
    device.addEventListener('uncapturederror',e=>{console.error(e.error.message);onLost(e.error.message);});
    return result;
  }
  constructor(canvas,device,info) {
    this.canvas=canvas; this.gpu=device;
    this.api='WebGPU';
    this.device=info?.description||info?.architecture||info?.vendor||this.api;
    this.software=/swiftshader|llvmpipe|software/i.test(this.device)||!!info?.isFallbackAdapter;
    this.format=navigator.gpu.getPreferredCanvasFormat();
    this.layers=[];
    this.frameNo=0;this.meshCount=0;this.triangles=0;
    this.uniforms=new Float32Array(cabinOffset+36);
    this.invalidate();
  }
  group(key,resources) {
    return this.gpu.createBindGroup({label:key,layout:this.layouts[key],
      entries:resources.map((resource,binding)=>({binding,resource}))});
  }
  async init() {
    const d=this.gpu;
    d.pushErrorScope('validation');
    const [p,feedback,config]=await Promise.all([pipelines(d,this.format),
      shader('visibility').then(source=>Feedback.create(d,source)),
      fetch(resource('world/surfaces.json')).then(r=>r.json())]);
    Object.assign(this,p);
    this.feedback=feedback;
    this.buffer=d.createBuffer({label:'Camera and illumination',size:this.uniforms.byteLength,
      usage:GPUBufferUsage.UNIFORM|GPUBufferUsage.COPY_DST});
    this.frameGroup=this.group('scene',[{buffer:this.buffer}]);
    this.rearViews=Array.from({length:3},(_,i)=>{
      const buffer=d.createBuffer({label:'Rear camera '+i,size:this.uniforms.byteLength,
        usage:GPUBufferUsage.UNIFORM|GPUBufferUsage.COPY_DST});
      return {buffer,group:this.group('scene',[{buffer}]),uniforms:new Float32Array(this.uniforms.length)};
    });
    this.filter=sampler(d);
    const assets=await Promise.all([
      this.atlas(config.layers,1024),this.atlas(config.layers.map(n=>n+'_n'),768),
      this.atlas(['Leaves','Hedge','Facade','Merchants'],1024),this.atlas(['Sign'],4096),
      this.field('sky',1024,512,hdr),this.field('twilight',2048,512,'rgb9e5ufloat'),
      this.field('streets',1824,1328,colour),this.field('ground',6250,3340,'rg8unorm'),
      this.field('shore',1536,1120,'rg8unorm'),this.field('probes',0,0,colour),
      this.stones(),this.field('navigation',4096,3072,'r8unorm')
    ]);
    this.navigation=assets[11];
    this.materialGroup=this.group('material',[
      sampler(d,{maxAnisotropy:4,addressModeU:'repeat',addressModeV:'repeat'}),
      ...assets.slice(0,4),sampler(d,{maxAnisotropy:8}),assets[10]]);
    this.paneSampler=sampler(d,{compare:'less-equal'});
    this.environmentGroup=this.group('field',[this.filter,sampler(d,{addressModeU:'repeat'}),
      this.paneSampler,...assets.slice(4,10)]);
    config.stats.forEach((v,i)=>this.uniforms.set(v,4*(132+i)));
    config.meanHedge.forEach((v,i)=>{this.uniforms[4*(132+i)+3]=v;});
    const error=await d.popErrorScope();
    if(error) throw Error(error.message);
    this.context=this.canvas.getContext('webgpu');
    this.context.configure({device:d,format:this.format,alphaMode:'opaque'});
  }
  async field(name,width,height,format) {
    const data=await unpack(name);
    let offset=name==='twilight'?48:0;
    if(name==='probes'){
      const n=new Uint32Array(data,12,1)[0];
      [width,height]=new Uint32Array(data,32,2);
      this.points=new Float32Array(data,64,n*3).slice();
      offset=64+n*12;
    }
    if(name==='ground' && data.byteLength!==width*height*2)
      throw Error('Unexpected ground lighting grid');
    const tex=this.gpu.createTexture({label:name,size:[width,height],format,
      usage:GPUTextureUsage.COPY_DST|GPUTextureUsage.TEXTURE_BINDING});
    this.gpu.queue.writeTexture({texture:tex},data,{offset,bytesPerRow:(data.byteLength-offset)/height},[width,height]);
    return view(tex);
  }
  async atlas(names,size) {
    const d=this.gpu;
    const mipLevelCount=1+Math.floor(Math.log2(size));
    const tex=d.createTexture({label:names[0]+' atlas',size:[size,size,names.length],format:colour,mipLevelCount,
      usage:GPUTextureUsage.COPY_DST|GPUTextureUsage.TEXTURE_BINDING|GPUTextureUsage.RENDER_ATTACHMENT});
    await Promise.all(names.map(async(name,i)=>{
      const bitmap=await image(name);
      d.queue.copyExternalImageToTexture({source:bitmap},
        {texture:tex,origin:[0,0,i],premultipliedAlpha:name==='Leaves'},[size,size]);
      bitmap.close();
    }));
    const encoder=d.createCommandEncoder({label:'Build material mipmaps'});
    this.mipmaps(encoder,tex,names.length);
    d.queue.submit([encoder.finish()]);
    return view(tex);
  }
  stones() {
    const d=this.gpu, size=this.software?512:1024, seed=this.programs.seed;
    const tex=d.createTexture({label:'Dry road aggregate',size:[size,size],format:colour,
      mipLevelCount:Math.log2(size)+1,
      usage:GPUTextureUsage.STORAGE_BINDING|GPUTextureUsage.TEXTURE_BINDING|GPUTextureUsage.RENDER_ATTACHMENT});
    const output=d.createBindGroup({layout:seed.getBindGroupLayout(0),
      entries:[{binding:0,resource:view(tex,0)}]});
    const encoder=d.createCommandEncoder({label:'Dry road aggregate and mipmaps'});
    const pass=encoder.beginComputePass();
    pass.setPipeline(seed);pass.setBindGroup(0,output);
    pass.dispatchWorkgroups(size/8,size/8);
    pass.end();
    this.mipmaps(encoder,tex,1);
    d.queue.submit([encoder.finish()]);
    return view(tex);
  }
  mipmaps(encoder,tex,layers) {
    for(let i=0;i<layers;i++) for(let mip=1;mip<tex.mipLevelCount;mip++) {
      const src=this.group('reduce',[this.filter,view(tex,i,mip-1)]);
      const pass=encoder.beginRenderPass({colorAttachments:[attachment(view(tex,i,mip))]});
      pass.setPipeline(this.programs.reduce);pass.setBindGroup(0,src);pass.draw(3);pass.end();
    }
  }
  upload({i,meshes,vertices,indices,grid}) {
    const gpuBuffer=(data,usage,label)=>{
      const buffer=this.gpu.createBuffer({label,size:data.byteLength,usage,mappedAtCreation:true});
      new Uint8Array(buffer.getMappedRange()).set(data);
      buffer.unmap();return buffer;
    };
    if(grid) this.streetGrid=gpuBuffer(grid,GPUBufferUsage.STORAGE,'Streetlight grid');
    this.layers[i]={vertices:gpuBuffer(vertices,GPUBufferUsage.VERTEX,'Layer '+i+' vertices'),
      indices:gpuBuffer(indices,GPUBufferUsage.INDEX,'Layer '+i+' indices')};
    this.meshCount=meshes;this.triangles+=indices.length/12;
  }
  get waterVisible() {return this.feedback?.visible;}
  invalidate() {this.feedback?.reset();this.maps=[];this.samples=0;this.history=0;this.previous=null;}
  allocate(w,h,q) {
    const key=[w,h,q].join('/');
    if(this.size===key) return;
    this.invalidate();
    this.size=key;
    const d=this.gpu;
    for(const texture of Object.values(this.targets||{})) texture.destroy();
    const targets=this.targets={};
    const make=(name,format,size=[w,h])=>{
      const tex=targets[name]=d.createTexture({label:name,size,format,
        usage:GPUTextureUsage.RENDER_ATTACHMENT|GPUTextureUsage.TEXTURE_BINDING});
      return view(tex);
    };
    const resolution=[768,1536,2048][q];
    const half=[Math.ceil(w/2),Math.ceil(h/2)];
    this.rearHeight=[96,144,192][q];
    const rear=[this.rearHeight*2,this.rearHeight];
    const g=this.views={
      paint:make('paint',colour),normal:make('normal',colour),depth:make('depth',depth),
      vehicle:[make('partA','r8uint'),make('partB','r8uint')],
      mirror:make('mirror',colour,half),mirrorDepth:make('mirrorDepth',depth,half),
      cabin:make('cabin',hdr,[...rear,3]),rearDepth:make('rearDepth',depth,rear),
      shadows:make('shadows',depth,[resolution,resolution,3]),
      lit:make('lit',hdr),ping:make('ping',hdr),pong:make('pong',hdr),
      glow:make('glow',hdr,[Math.ceil(w/4),Math.ceil(h/4)])
    };
    g.sun=[0,1,2].map(j=>view(targets.shadows,j));
    g.rear=[0,1,2].map(j=>view(targets.cabin,j));
    this.cabinGroup=this.group('cabin',[g.cabin,this.navigation]);
    this.feedback.bind(g);
    this.gbuffer=this.group('light',[g.depth,g.paint,g.normal,g.shadows,g.mirror,g.mirrorDepth,{buffer:this.streetGrid}]);
    this.post=[g.ping,g.pong].map((image,i)=>{
      const optics=(source,secondary)=>this.group('optics',[this.filter,source,secondary,g.depth,g.paint,g.normal,
        g.vehicle[i],g.shadows,this.paneSampler,g.vehicle[1-i]]);
      return {image,resolve:optics(g.lit,i?g.ping:g.pong),glow:optics(image,g.lit),display:optics(image,g.glow)};
    });
  }
  prepare(packet,opt) {
    const {header,objects,draws}=packet;
    const {quality:q,water,shadows}=opt;
    const d=this.gpu,u=this.uniforms;
    this.stats=state(header.subarray(252,276));
    const s=this.stats;
    const [mask,...ends]=new Uint32Array(header.buffer,header.byteOffset+664*4,4);
    this.pass=[...new Uint32Array(header.buffer,header.byteOffset,6),...ends];
    this.rearMask=mask;
    this.commands=draws;
    const layers=this.cascades=s.night?+(q>0):q===2?3:2;
    const [visible,opaque]=new Uint32Array(header.buffer,header.byteOffset+40,2);
    this.mask=[opaque,header[277],header[278],header[279]];
    this.pond=water && this.pass[5]>this.pass[4];
    this.temporal=q>0 && opt.temporal!==false;
    u.set(header.subarray(12,104),0);
    if(s.night) u.copyWithin(28,76,92); // nearest sun slice becomes the overhead night shadow map
    if(this.temporal) {
      const [x,y]=samplePattern[this.samples%8];
      u[24]=2*x/opt.width;u[25]=2*y/opt.height;
    }
    u.set([s.night,s.haze,s.clear,q,layers,+this.pond,+(!!this.previous&&this.temporal),
      this.temporal?this.samples%8:0],23*4);
    if(this.previous) {
      u.set(this.previous.subarray(0,16),25*4);
      u.set(this.previous.subarray(24,26),29*4);
    }
    const eye=u.subarray(12,15);
    this.lawn=q>0 && !s.night && Math.hypot(eye[0]+377,eye[1]-.22,eye[2]+773)<66;
    this.lagoon=q>0 && Math.hypot(eye[0]+1195.491,eye[2]+181.375)<328;
    for(let j=0;j<layers;j++) {
      if(shadows&(1<<j)) this.maps[j]={eye:eye.slice(),view:u.slice(28+j*16,44+j*16)};
      const map=this.maps[j];
      if(map){
        u.set(map.view,30*4+j*16);
        for(let k=0;k<3;k++) u[(42+j)*4+k]=eye[k]-map.eye[k];
      }
    }
    const probes=nearestProbes(this.points,eye,u.subarray(cabinOffset+16,cabinOffset+32));
    for(let j=0;j<4;j++)u.set(probes.subarray(j*3,j*3+3),(45+j)*4);
    u[118]=0;
    u[119]=new Uint32Array(header.buffer,header.byteOffset+248*4,1)[0];
    u.set(header.subarray(108,248),97*4);
    u.set(header.subarray(276,664),142*4);
    u[26]=mask;
    u.set(header.subarray(728,744),cabinOffset);
    const rpm=new Uint32Array(header.buffer,header.byteOffset+106*4,1)[0];
    u.set([Math.abs(s.speed)*3.6,rpm,s.gear,s.yaw],cabinOffset+32);
    const bodies=matchVehicles(u,objects,visible,this.previous?this.bodies:null);
    this.bodies=bodies.current;
    this.motionCount=bodies.count;
    d.queue.writeBuffer(this.buffer,0,u);
    for(let i=0;i<3;i++) if(mask&(1<<i)) {
      const rear=this.rearViews[i],v=rear.uniforms,h=this.rearHeight;
      v.set(u);
      v.set(header.subarray(668+i*20,688+i*20));
      v.set([h*2,h,.5/h,1/h,0,0,0,0],20);
      d.queue.writeBuffer(rear.buffer,0,v);
    }
    if(!this.instances || this.instances.size<objects.byteLength) {
      this.instances?.destroy();
      this.instances=d.createBuffer({label:'Visible instances',size:Math.max(1024*1024,2**Math.ceil(Math.log2(objects.byteLength))),
        usage:GPUBufferUsage.COPY_DST|GPUBufferUsage.VERTEX});
    }
    d.queue.writeBuffer(this.instances,0,objects);
    this.previous=u.slice(0,26);
  }
  drawGeometry(encoder,key,j,targets,depthTarget) {
    const rear=j>=5;
    const pass=encoder.beginRenderPass({label:key,timestampWrites:this.feedback.stamp(),colorAttachments:targets.map(v=>attachment(v)),
      depthStencilAttachment:depthAttachment(depthTarget,j===0||j>=4,!rear)});
    const camera=rear?this.rearViews[j-5].group:this.frameGroup;
    if(rear) {
      pass.setPipeline(this.programs.rearSky);
      pass.setBindGroup(0,camera);
      pass.setBindGroup(1,this.environmentGroup);
      pass.draw(3);
    }
    pass.setPipeline(this.programs[key]);
    pass.setBindGroup(0,camera);
    pass.setBindGroup(1,this.materialGroup);
    if(j===0) pass.setBindGroup(2,this.cabinGroup);
    pass.setVertexBuffer(1,this.instances);
    let bound=-1;
    const draw=this.commands;
    const end=this.pass[j+1]*5,mask=this.mask[j]*5;
    for(let i=this.pass[j]*5;i<end;i+=5) {
      if(i===mask) pass.setPipeline(this.programs[key+'Mask']);
      if(draw[i]!==bound) {
        bound=draw[i];
        pass.setVertexBuffer(0,this.layers[bound].vertices);
        pass.setIndexBuffer(this.layers[bound].indices,'uint32');
      }
      pass.drawIndexed(draw[i+1],draw[i+4],draw[i+2]>>>2,0,draw[i+3]);
    }
    pass.end();
  }
  render(packet,options) {
    this.allocate(options.width,options.height,options.quality);
    this.prepare(packet,options);
    const encoder=this.gpu.createCommandEncoder({label:'Pearl frame'});
    const g=this.views;
    this.feedback.begin(this.frameNo,options.quality);
    for(let j=0;j<this.cascades;j++) if(options.shadows&(1<<j))
      this.drawGeometry(encoder,'sun'+j,1+j,[],g.sun[j]);
    if(this.pond) this.drawGeometry(encoder,'mirror',4,[g.mirror],g.mirrorDepth);
    for(let i=0;i<3;i++) if(this.rearMask&(1<<i))
      this.drawGeometry(encoder,'rear',5+i,[g.rear[i]],g.rearDepth);
    this.drawGeometry(encoder,'world',0,[g.paint,g.normal,g.vehicle[this.history]],g.depth);
    const full=(key,target,group,extra)=>{
      const pass=encoder.beginRenderPass({label:key,timestampWrites:this.feedback.stamp(key==='display'),colorAttachments:[attachment(target)]});
      pass.setPipeline(this.programs[key]);pass.setBindGroup(0,this.frameGroup);pass.setBindGroup(1,group);
      if(extra) pass.setBindGroup(2,extra);
      pass.draw(3);
      if(key==='light' && (this.lawn||this.lagoon)) {
        pass.setPipeline(this.lawn?this.programs.lawn:this.programs.lagoon);
        pass.draw(6,this.lawn?5:3);
      }
      pass.end();
    };
    const post=this.post[this.history];
    full('light',g.lit,this.environmentGroup,this.gbuffer);
    full('resolve',post.image,post.resolve);
    full('glow',g.glow,post.glow);
    full('display',view(this.context.getCurrentTexture()),post.display);
    this.feedback.resolve(encoder);
    this.gpu.queue.submit([encoder.finish()]);
    this.feedback.submitted();
    this.samples++;this.frameNo++;this.history^=1;
    return this.stats;
  }
}
