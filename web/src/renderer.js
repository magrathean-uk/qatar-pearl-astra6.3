import {resource} from './files.js';
import {createTextures,nearestProbes} from './textures.js';
import {state} from './simulation.js';

const glsl=async name=>{
  const r=await fetch(resource('shaders/'+name+'.glsl'));
  if(!r.ok) throw Error('Failed to load '+name);
  return r.text();
};
const jitter=[[.125,-.375],[-.125,.375],[.375,.125],[-.375,-.125],
  [.0625,.1875],[-.1875,-.3125],[.3125,-.0625],[-.4375,.4375]];

function program(gl,vs,fs) {
  const p=gl.createProgram();
  const compile=(type,source)=>{
    const s=gl.createShader(type);
    gl.shaderSource(s,source); gl.compileShader(s);
    gl.attachShader(p,s);gl.deleteShader(s);
    return s;
  };
  const vertex=compile(gl.VERTEX_SHADER,vs),fragment=compile(gl.FRAGMENT_SHADER,fs);
  gl.linkProgram(p);
  return ()=>{
    if(!gl.getProgramParameter(p,gl.LINK_STATUS))
      throw Error('WebGL program failed. '+[gl.getShaderInfoLog(vertex),gl.getShaderInfoLog(fragment),
        gl.getProgramInfoLog(p)].filter(Boolean).join('\n'));
    const loc={};
    for(let i=0;i<gl.getProgramParameter(p,gl.ACTIVE_UNIFORMS);i++) {
      const {name}=gl.getActiveUniform(p,i);
      loc[name.replace(/\[0\]$/,'')]=gl.getUniformLocation(p,name);
    }
    return {p,loc};
  };
}

export class Renderer {
  constructor(canvas,{singleDraw=false}={}) {
    const gl=this.gl=canvas.getContext('webgl2',{alpha:false,antialias:false,depth:false,
      stencil:false,preserveDrawingBuffer:false,powerPreference:'high-performance'});
    if (!gl) throw Error('WebGL 2 is required. Enable hardware acceleration and restart your browser.');
    this.api='WebGL 2';
    const info=gl.getExtension('WEBGL_debug_renderer_info');
    this.device=info?gl.getParameter(info.UNMASKED_RENDERER_WEBGL):'WebGL 2';
    this.software=/swiftshader|llvmpipe|software/i.test(this.device);
    this.multi=!singleDraw && gl.getExtension('WEBGL_multi_draw');
    this.layers=[];
    this.size='';
    this.samples=0;
    this.frameNo=0;
    this.triangles=0;
    this.meshCount=0;
    this.textureBuffers={};
    this.empty=gl.createVertexArray();
  }
  async init() {
    const gl=this.gl;
    const names=['common','world.vert','full.vert','material.frag','light.frag','shadow.frag','resolve.frag','display.frag'];
    const files=await Promise.all(names.map(glsl));
    const [common,world,full,material,light,shadow,resolve,display]=files;
    const link=(vs,fs,define='')=>{
      const header='#version 300 es\n';
      const multi=vs===world && this.multi?'#extension GL_ANGLE_multi_draw : require\n#define MULTI\n':'';
      const flag=define?'#define '+define+'\n':'';
      return program(gl,header+multi+flag+common+vs,header+flag+common+fs);
    };
    const programs={
      world:link(world,material), shadow:link(world,shadow,'SHADOW'),
      reflection:link(world,material,'REFLECTION'),light:link(full,light),
      resolve:link(full,resolve),display:link(full,display)
    };
    this.textures=await createTextures(gl);
    if(this.streetGrid) this.textures.lightGrid=this.streetGrid;
    this.programs=Object.fromEntries(Object.entries(programs).map(([name,done])=>[name,done()]));
    this.check('texture and shader setup');
  }
  check(stage) {
    const err=this.gl.getError();
    if(err) throw Error('WebGL error '+err+' during '+stage);
  }
  upload({i,vertices,indices,meshes,grid}) {
    const gl=this.gl,vao=this.layers[i]=gl.createVertexArray();
    if(grid) {
      // The same unsigned words as the WebGPU storage buffer, arranged
      // into 1024-wide rows for texelFetch in WebGL2.
      this.streetGrid=gl.createTexture();
      const t=gl.TEXTURE_2D,rows=Math.ceil(grid.byteLength/4096);
      const raw=new Uint32Array(rows*1024);
      raw.set(new Uint32Array(grid.buffer,grid.byteOffset,grid.byteLength/4));
      gl.bindTexture(t,this.streetGrid);
      gl.texParameteri(t,gl.TEXTURE_MIN_FILTER,gl.NEAREST);
      gl.texParameteri(t,gl.TEXTURE_MAG_FILTER,gl.NEAREST);
      gl.texImage2D(t,0,gl.R32UI,1024,rows,0,gl.RED_INTEGER,gl.UNSIGNED_INT,raw);
      if(this.textures) this.textures.lightGrid=this.streetGrid;
    }
    gl.bindVertexArray(vao);
    for(const [target,data] of [[gl.ARRAY_BUFFER,vertices],[gl.ELEMENT_ARRAY_BUFFER,indices]]) {
      gl.bindBuffer(target,gl.createBuffer());
      gl.bufferData(target,data,gl.STATIC_DRAW);
    }
    const attr=(index,count,format,offset,norm=false)=>{
      gl.enableVertexAttribArray(index);
      gl.vertexAttribPointer(index,count,format,norm,28,offset);
    };
    attr(0,3,gl.FLOAT,0);
    attr(1,2,gl.FLOAT,12);
    attr(2,3,gl.BYTE,20,true);
    attr(3,1,gl.UNSIGNED_BYTE,23,true);
    attr(4,4,gl.UNSIGNED_BYTE,24);
    gl.bindVertexArray(null);
    this.check('uploading world layer '+i);
    this.triangles+=indices.length/12;
    this.meshCount=meshes;
  }
  // Each target is immutable between changes to display size or quality.
  allocate(width,height,quality) {
    const gl=this.gl;
    const signature=[width,height,quality].join('/');
    if(this.size===signature) return;
    this.size=signature;
    this.invalidate();
    for(const key of this.bufferNames||[]) gl.deleteTexture(this.textures[key]);
    for(const f of Object.values(this.fbos||{})) gl.deleteFramebuffer(f);
    this.bufferNames=[];
    this.fbos={};
    const tex=(key,format,w=width,h=height,filter=gl.NEAREST,depth=0)=>{
      this.bufferNames.push(key);
      const t=this.textures[key]=gl.createTexture(),target=depth?gl.TEXTURE_2D_ARRAY:gl.TEXTURE_2D;
      gl.bindTexture(target,t);
      if(depth) gl.texStorage3D(target,1,format,w,h,depth);
      else gl.texStorage2D(target,1,format,w,h);
      gl.texParameteri(target,gl.TEXTURE_MIN_FILTER,filter);
      gl.texParameteri(target,gl.TEXTURE_MAG_FILTER,filter);
      gl.texParameteri(target,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);
      gl.texParameteri(target,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);
      if(depth) gl.texParameteri(target,gl.TEXTURE_COMPARE_MODE,gl.COMPARE_REF_TO_TEXTURE);
      return t;
    };
    const fbo=(key,colours,depth,layer)=>{
      const f=this.fbos[key]=gl.createFramebuffer();
      gl.bindFramebuffer(gl.FRAMEBUFFER,f);
      const attach=(to,t)=>gl.framebufferTexture2D(gl.FRAMEBUFFER,to,gl.TEXTURE_2D,t,0);
      const buffers=colours.map((t,i)=>{attach(gl.COLOR_ATTACHMENT0+i,t);return gl.COLOR_ATTACHMENT0+i;});
      if(depth && layer===undefined) attach(gl.DEPTH_ATTACHMENT,depth);
      else if(depth) gl.framebufferTextureLayer(gl.FRAMEBUFFER,gl.DEPTH_ATTACHMENT,depth,0,layer);
      gl.drawBuffers(buffers.length?buffers:[gl.NONE]);
      if(!buffers.length) gl.readBuffer(gl.NONE);
      if(gl.checkFramebufferStatus(gl.FRAMEBUFFER)!==gl.FRAMEBUFFER_COMPLETE)
        throw Error('Could not create '+key+' framebuffer');
    };
    const depth=gl.DEPTH_COMPONENT24,rgba=gl.RGBA8;
    const res=this.shadowRes=[768,1536,2048][quality];
    const shadows=tex('shadows',depth,res,res,gl.LINEAR,3);
    for(let i=0;i<3;i++) fbo('sun'+i,[],shadows,i);
    fbo('world',[tex('colourMap',rgba),tex('normalMap',rgba)],tex('depthMap',depth));
    this.rw=Math.max(64,width>>1);this.rh=Math.max(64,height>>1);
    fbo('reflection',[tex('reflection',rgba,this.rw,this.rh,gl.LINEAR)],tex('waterDepth',depth,this.rw,this.rh));
    for(const name of ['lit','ping','pong']) fbo(name,[tex(name,rgba,width,height,gl.LINEAR)]);
    gl.bindFramebuffer(gl.FRAMEBUFFER,null);
    this.check('frame buffers');
  }
  invalidate() {
    this.previous=null;
    this.maps=[];
    this.samples=0;
    this.history='ping';
  }
  stream(name,data,n,integers=false) {
    const gl=this.gl,T=gl.TEXTURE_2D;
    const stride=1024*(integers?1:4);
    const rows=Math.max(1,Math.ceil(n/stride));
    const tex=this.textureBuffers[name]??={};
    if(!tex.height || rows>tex.height) {
      if(rows>gl.getParameter(gl.MAX_TEXTURE_SIZE)) throw Error('Too many visible instances');
      tex.height=2**Math.ceil(Math.log2(rows));
      tex.array=integers?new Uint32Array(stride*tex.height):new Float32Array(stride*tex.height);
      if(this.textures[name]) gl.deleteTexture(this.textures[name]);
      gl.bindTexture(T,this.textures[name]=gl.createTexture());
      gl.texStorage2D(T,1,integers?gl.R32UI:gl.RGBA32F,1024,tex.height);
      gl.texParameteri(T,gl.TEXTURE_MIN_FILTER,gl.NEAREST);gl.texParameteri(T,gl.TEXTURE_MAG_FILTER,gl.NEAREST);
    } else gl.bindTexture(T,this.textures[name]);
    tex.array.set(data.subarray(0,n));
    gl.texSubImage2D(T,0,0,0,1024,rows,integers?gl.RED_INTEGER:gl.RGBA,integers?gl.UNSIGNED_INT:gl.FLOAT,tex.array);
  }
  prepareDraws(objects,draws) {
    const n=draws.length/5;
    if(!this.offsets || this.offsets.length<n) {
      const size=Math.max(2048,n*2);
      this.offsets=new Int32Array(size);this.counts=new Int32Array(size);
      this.instances=new Int32Array(size);this.first=new Uint32Array(size);
    }
    for(let i=0;i<n;i++) {
      this.counts[i]=draws[5*i+1];this.offsets[i]=draws[5*i+2];
      this.first[i]=draws[5*i+3];this.instances[i]=draws[5*i+4];
    }
    this.stream('objects',objects,objects.length);
    this.stream('starts',this.first,n,true);
  }
  use(name,target,width,height,inputs) {
    const gl=this.gl,{p,loc}=this.programs[name];
    gl.useProgram(p);
    gl.bindFramebuffer(gl.FRAMEBUFFER,this.fbos[target]||null);
    gl.viewport(0,0,width,height);
    const {haze,night,clear}=this.stats;
    gl.uniform4fv(loc.view,this.view);
    gl.uniform1i(loc.night,night);gl.uniform1i(loc.haze,haze);gl.uniform1i(loc.clearSky,clear);
    gl.uniform1i(loc.quality,this.quality);
    let slot=0;
    for(const name of inputs) {
      if(!loc[name]) continue;
      const array=['sheets','tiles','normals','shadows'].includes(name);
      gl.activeTexture(gl.TEXTURE0+slot);
      gl.bindTexture(array?gl.TEXTURE_2D_ARRAY:gl.TEXTURE_2D,this.textures[name]);
      gl.uniform1i(loc[name],slot++);
    }
    return loc;
  }
  batch(loc,j) {
    const gl=this.gl;
    const end=this.pass[j+1];
    for(let a=this.pass[j];a<end;) {
      const group=this.draws[5*a];
      let b=a+1;
      while(b<end && this.draws[5*b]===group) b++;
      gl.bindVertexArray(this.layers[group]);
      if(this.multi) {
        gl.uniform1i(loc.baseDraw,a);
        this.multi.multiDrawElementsInstancedWEBGL(gl.TRIANGLES,this.counts,a,gl.UNSIGNED_INT,
          this.offsets,a,this.instances,a,b-a);
      } else {
        for(let i=a;i<b;i++) {
          gl.uniform1i(loc.baseDraw,i);
          gl.drawElementsInstanced(gl.TRIANGLES,this.counts[i],gl.UNSIGNED_INT,this.offsets[i],this.instances[i]);
        }
      }
      a=b;
    }
  }
  render(packet,options) {
    const {header,objects,draws}=packet;
    const {width:w,height:h,quality:q,shadows,water}=options;
    this.allocate(w,h,q);
    const gl=this.gl;
    this.stats=state(header.subarray(252));
    this.quality=q;
    this.view=header.subarray(12,104);
    this.draws=draws;
    this.pass=new Uint32Array(header.buffer,header.byteOffset,6);
    const eye=this.view.subarray(12,15);
    this.prepareDraws(objects,draws);
    gl.enable(gl.DEPTH_TEST);
    gl.depthFunc(gl.LESS);
    gl.clearDepth(1);
    const geometry=['objects','starts','tiles','normals','sheets','signs'];
    const shadowCount=this.stats.night?0:q===2?3:2;
    const shadowView=new Float32Array(48),origins=new Float32Array(9);
    for(let j=0;j<shadowCount;j++) {
      if(shadows & (1<<j)) {
        const loc=this.use('shadow','sun'+j,this.shadowRes,this.shadowRes,geometry);
        gl.uniform1i(loc.pass,j);
        gl.clear(gl.DEPTH_BUFFER_BIT);
        this.batch(loc,1+j);
        this.maps[j]={eye:eye.slice(),view:this.view.slice(28+16*j,44+16*j)};
      }
      const map=this.maps[j];
      if(map) {
        shadowView.set(map.view,16*j);
        for(let i=0;i<3;i++) origins[j*3+i]=eye[i]-map.eye[i];
      }
    }
    gl.clearDepth(0);gl.depthFunc(gl.GREATER);
    gl.clearColor(0,0,0,0);
    const pond=water && this.pass[5]>this.pass[4];
    const geometryPass=(name,width,height,index)=>{
      const loc=this.use(name,name,width,height,geometry);
      gl.uniform3fv(loc.means,this.textures.means);
      gl.clear(gl.DEPTH_BUFFER_BIT|gl.COLOR_BUFFER_BIT);
      this.batch(loc,index);
    };
    if(pond) geometryPass('reflection',this.rw,this.rh,4);
    const temporal=q>0 && options.temporal!==false;
    if(temporal) {
      const [jx,jy]=jitter[this.samples%jitter.length];
      this.view[24]=2*jx/w;this.view[25]=2*jy/h;
    }
    geometryPass('world',w,h,0);
    gl.disable(gl.DEPTH_TEST);
    gl.bindVertexArray(this.empty);
    const screen=()=>gl.drawArrays(gl.TRIANGLES,0,3);
    const light=this.use('light','lit',w,h,['colourMap','normalMap','depthMap','sky','twilight','streets',
      'ground','shore','probes','reflection','shadows','lightGrid']);
    gl.uniform1i(light.shadowCount,shadowCount);
    gl.uniform3fv(light.mapOrigin,origins);
    gl.uniform4fv(light.shadowView,shadowView);
    gl.uniform1i(light.pond,pond);
    gl.uniform3fv(light.probe,nearestProbes(this.textures.points,eye));
    gl.uniform1i(light.carCount,new Uint32Array(header.buffer,header.byteOffset+248*4,1)[0]);
    gl.uniform4fv(light.cars,header.subarray(108,248));
    screen();
    this.textures.imageMap=this.textures.lit;
    if(temporal) {
      const next=this.history==='ping'?'pong':'ping';
      this.textures.history=this.textures[this.history];
      const loc=this.use('resolve',next,w,h,['imageMap','depthMap','colourMap','history']);
      gl.uniform1i(loc.valid,!!this.previous);
      if(this.previous) {
        gl.uniform4fv(loc.previous,this.previous.subarray(0,16));
        gl.uniform2fv(loc.previousJitter,this.previous.subarray(24,26));
      }
      screen();
      this.textures.imageMap=this.textures[next];
      this.history=next;
    }
    this.previous=this.view.slice();
    const display=this.use('display',null,gl.canvas.width,gl.canvas.height,['imageMap']);
    gl.uniform1i(display.filtering,!temporal);
    screen();
    if(!this.samples) this.check('drawing the scene');
    this.samples++; this.frameNo++;
    return this.stats;
  }
}
