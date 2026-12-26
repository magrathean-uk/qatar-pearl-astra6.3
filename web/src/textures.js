import {resource} from './files.js';
async function response(path) {
  const r=await fetch(resource(path));
  if (!r.ok) throw Error('Could not load '+path+' ('+r.status+')');
  return r;
}
export async function unpack(name) {
  const r=await response('world/'+name+'.gz');
  // Some static hosts automatically apply Content-Encoding to .gz files.
  const bytes=await r.arrayBuffer();
  if(new Uint8Array(bytes)[0]!==31) return bytes;
  const decoded=new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'));
  return new Response(decoded).arrayBuffer();
}
export async function image(name) {
  const src=await response('world/'+name+'.webp');
  return createImageBitmap(await src.blob(), {colorSpaceConversion:'none',premultiplyAlpha:'none'});
}

export async function createTextures(gl) {
  const textures={};
  const aniso=gl.getExtension('EXT_texture_filter_anisotropic');
  function sampler(target,repeat,levels,filter) {
    gl.texParameteri(target,gl.TEXTURE_WRAP_S,repeat?gl.REPEAT:gl.CLAMP_TO_EDGE);
    gl.texParameteri(target,gl.TEXTURE_WRAP_T,repeat===true?gl.REPEAT:gl.CLAMP_TO_EDGE);
    gl.texParameteri(target,gl.TEXTURE_MIN_FILTER,levels?gl.LINEAR_MIPMAP_LINEAR:gl.LINEAR);
    gl.texParameteri(target,gl.TEXTURE_MAG_FILTER,gl.LINEAR);
    if(filter && aniso) gl.texParameterf(target,aniso.TEXTURE_MAX_ANISOTROPY_EXT,
      Math.min(filter,gl.getParameter(aniso.MAX_TEXTURE_MAX_ANISOTROPY_EXT)));
  }
  const T=gl.TEXTURE_2D, A=gl.TEXTURE_2D_ARRAY;
  async function array(name,size,names,filter) {
    const tex=textures[name]=gl.createTexture();
    gl.bindTexture(A,tex);
    gl.texStorage3D(A,1+Math.floor(Math.log2(size)),gl.RGBA8,size,size,names.length);
    sampler(A,true,true,filter);
    await Promise.all(names.map(async(name,i)=>{
      const bitmap=await image(name);
      if(bitmap.width!==size||bitmap.height!==size) throw Error('Invalid size for '+name);
      gl.bindTexture(A,tex);
      gl.texSubImage3D(A,0,0,0,i,size,size,1,gl.RGBA,gl.UNSIGNED_BYTE,bitmap);
      bitmap.close();
    }));
    gl.bindTexture(A,tex);
    gl.generateMipmap(A);
  }
  async function field(name,w,h,format,channels,type=gl.UNSIGNED_BYTE) {
    const bytes=await unpack(name);
    const tex=textures[name]=gl.createTexture();
    gl.bindTexture(T,tex);
    let data=new Uint8Array(bytes);
    if(name==='probes') {
      const count=new Uint32Array(bytes,12,1)[0];
      [w,h]=new Uint32Array(bytes,32,2);
      textures.points=new Float32Array(bytes,64,count*3).slice();
      data=data.subarray(64+count*12);
    } else if(name==='sky') data=new Uint16Array(bytes);
    else if(name==='twilight') data=new Uint32Array(bytes,48);
    gl.texImage2D(T,0,format,w,h,0,channels,type,data);
    const sky=name==='sky'||name==='twilight';
    sampler(T,sky?'horizontal':false,false);
  }
  async function signs() {
    const bitmap=await image('Sign');
    gl.bindTexture(T,textures.signs=gl.createTexture());
    gl.texImage2D(T,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,bitmap);
    sampler(T,false,true,8);
    gl.generateMipmap(T);
    bitmap.close();
  }
  const {stats,layers}=await (await response('world/surfaces.json')).json();
  textures.means=new Float32Array(stats.flat());
  gl.pixelStorei(gl.UNPACK_ALIGNMENT,1);
  await Promise.all([
    array('tiles',1024,layers,4),array('normals',768,layers.map(n=>n+'_n'),2),
    array('sheets',1024,['Leaves','Hedge','Facade','Merchants'],2),signs(),
    field('streets',1824,1328,gl.RGBA8,gl.RGBA),
    field('ground',6250,3340,gl.RG8,gl.RG),
    field('shore',1536,1120,gl.RG8,gl.RG),
    field('sky',1024,512,gl.RGBA16F,gl.RGBA,gl.HALF_FLOAT),
    field('twilight',2048,512,gl.RGB9_E5,gl.RGB,gl.UNSIGNED_INT_5_9_9_9_REV),
    field('probes',0,0,gl.RGBA8,gl.RGBA)
  ]);
  return textures;
}

// Inverse-distance weights follow src/Probes.hpp. Precompute atlas coordinates
// once per view instead of dividing the probe ID in each reflective pixel.
export function nearestProbes(points,eye,origins) {
  const dist=[Infinity,Infinity,Infinity,Infinity],ids=[0,0,0,0];
  for(let i=0;i<points.length;i+=3) {
    const x=points[i]-eye[0],y=points[i+1]-eye[1],z=points[i+2]-eye[2];
    const d=x*x+y*y+z*z;
    if(d>=dist[3]) continue;
    let j=3;
    while(j && d<dist[j-1]) {dist[j]=dist[j-1];ids[j]=ids[j-1];j--;}
    dist[j]=d;ids[j]=i/3;
  }
  const fade=Math.min(1,Math.max(0,(140-Math.sqrt(dist[0]))/60));
  const weights=dist.map(d=>d<19600?1/(d+25):0);
  const norm=weights.reduce((a,b)=>a+b,0)||1;
  if(origins) for(let i=0;i<4;i++) {
    const p=ids[i]*3;
    for(let c=0;c<3;c++)origins[4*i+c]=points[p+c]-eye[c];
    origins[4*i+3]=Number.isFinite(dist[i])?Math.sqrt(dist[i]):1e6;
  }
  return new Float32Array(ids.flatMap((id,i)=>[(id%32)*130+1,Math.floor(id/32)*66+1,fade*weights[i]/norm]));
}
