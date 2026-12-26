// Create a self-contained static site. Runtime requests never leave this origin.
import { createHash } from 'node:crypto';
import { readdirSync,readFileSync as read, writeFileSync as write, cpSync, mkdirSync, statSync, existsSync } from 'node:fs';
import { gzipSync } from 'node:zlib';
import { fileURLToPath } from 'node:url';
import { resolve, dirname } from 'node:path';
import sharp from 'sharp';
import { buildChart } from './chart.mjs';
import { navigation } from './navigation.mjs';
import { hedgeRelief } from './hedge.mjs';
import { engineInputs as inputs, packWorld } from './src/archive.js';

export const out = fileURLToPath(new URL('../build/web/',import.meta.url));
process.chdir(fileURLToPath(new URL('../',import.meta.url)));
const changed = (file,...sources) => !existsSync(file) ||
  sources.some(source => statSync(source).mtimeMs > statSync(file).mtimeMs);
const gzip = (file, data) => write(file,gzipSync(data,{level:7}));

function copy(src, dest) {
  if (!changed(out+dest,src)) return;
  mkdirSync(dirname(out+dest),{recursive:true});
  cpSync(src,out+dest);
}

// Average independent channels. The fourth channel in the radiance and street
// fields encodes coverage or distance, never opacity. Don't premultiply it.
function shrink(bytes,w,h,n,s) {
  const width=Math.floor(w/s),height=Math.floor(h/s);
  const result=Buffer.alloc(width*height*n);
  for(let y=0;y<height;y++) for(let x=0;x<width;x++) {
    for(let c=0;c<n;c++) {
      let total=0;
      const base=(y*w+x)*s*n+c;
      for(let j=0;j<s;j++) for(let i=0;i<s;i++) total+=bytes[base+(j*w+i)*n];
      result[(y*width+x)*n+c]=Math.round(total/(s*s));
    }
  }
  return result;
}

function fields() {
  const save = (name,src,convert) => {
    const dest=out+'world/'+name+'.gz';
    if(changed(dest,src,'web/build.mjs')) gzip(dest,convert(read(src)));
  };
  save('sky','assets/sky/spec0.rgba16f', b=>b);
  save('twilight','assets/sky/twilight.rgb9e5', b=>b);
  save('streets','assets/sky/streets.rgba8', b=>shrink(b,3648,2656,4,2));
  save('shore','assets/sky/shore.rg8', b=>shrink(b.subarray(32),3072,2240,2,2));
  for (const field of ['ground','probes']) copy('web/engine/'+field+'.gz','world/'+field+'.gz');
}

async function surfaces() {
  const stats=[], layers=['Stucco','Asphalt','Pavers','Concrete','Stone','Sand','Grass','Wood','Tile','Bark'];
  for(const [id,name] of layers.entries()) {
    const src='assets/textures/'+name;
    const dest=out+'world/'+name;
    if(changed(dest+'.webp',src+'.jpg','web/build.mjs')) {
      const pixels=await sharp(src+'.jpg').resize(1024).removeAlpha().raw().toBuffer();
      const sum=[0,0,0];
      for(let i=0;i<pixels.length;i++) sum[i%3]+=pixels[i];
      write(dest+'.json',JSON.stringify(sum.map(v=>v*3/(pixels.length*255))));
      await sharp(src+'.jpg').resize(1024).webp({quality:89}).toFile(dest+'.webp');
    }
    stats[id]=JSON.parse(read(dest+'.json'));
    if(changed(dest+'_n.webp',src+'_n.png','web/build.mjs'))
      await sharp(src+'_n.png').resize(768).webp({quality:90}).toFile(dest+'_n.webp');
  }
  const hedge=out+'world/Hedge';
  const input='assets/textures/Hedge.png';
  if(changed(hedge+'.webp',input,'web/build.mjs','web/hedge.mjs')||!existsSync(hedge+'.json')){
    const side=1024;
    const data=await sharp(input).resize(side).ensureAlpha().raw().toBuffer();
    const mean=hedgeRelief(data,side);
    write(hedge+'.json',JSON.stringify(mean));
    await sharp(data,{raw:{width:side,height:side,channels:4}})
      .webp({quality:95,alphaQuality:98}).toFile(hedge+'.webp');
  }
  const meanHedge=JSON.parse(read(hedge+'.json'));
  write(out+'world/surfaces.json',JSON.stringify({layers,stats,meanHedge}));
  for(const [name,size] of Object.entries({Leaves:1024,Facade:1024,Merchants:1024,Sign:4096})) {
    const dest=out+'world/'+name+'.webp', src='assets/textures/'+name+'.png';
    if(changed(dest,src,'web/build.mjs'))
      await sharp(src).resize(size).webp({quality:95,alphaQuality:98,lossless:name==='Sign'}).toFile(dest);
  }
}

async function chart() {
  const file=out+'world/map.gz';
  const nav=out+'world/navigation.gz';
  const sources=[inputs[0],'web/build.mjs','web/chart.mjs','web/navigation.mjs'];
  if (!changed(file,...sources) && !changed(nav,...sources)) return;
  const data=buildChart(read(inputs[0],'utf8'));
  gzip(file,JSON.stringify(data));
  gzip(nav,await navigation(data));
}
export async function build() {
  for (const sub of ['world','engine','fonts']) mkdirSync(out+sub,{recursive:true});
  for(const name of ['src','shaders','art']) if(existsSync('web/'+name))
    cpSync('web/'+name,out+name,{recursive:true});
  for(const name of ['app.css','app.webmanifest']) if(existsSync('web/'+name)) copy('web/'+name,name);
  if(!WebAssembly.validate(read('web/engine/pearl.wasm')))
    throw Error('Invalid engine. Complete npm run engine before packaging.');
  for(const file of ['pearl.mjs','pearl.wasm']) copy('web/engine/'+file,'engine/'+file);
  write(out+'engine/pearl.data',packWorld(inputs.map(path=>read(path))));
  for(const f of ['Map.pdf','Credits.txt','Surface-sources.json']) copy('assets/guide/'+f,f);
  for(const [pkg,font] of [['@fontsource-variable/manrope','manrope-latin-wght-normal'],
      ['@fontsource/bodoni-moda','bodoni-moda-latin-400-normal'],
      ['@fontsource/bodoni-moda','bodoni-moda-latin-400-italic']]) {
    copy('node_modules/'+pkg+'/files/'+font+'.woff2','fonts/'+font+'.woff2');
    copy('node_modules/'+pkg+'/LICENSE','fonts/'+pkg.split('/')[1]+'-LICENSE.txt');
  }
  fields(); await chart(); await surfaces();
  const html=read('web/index.html','utf8').replace('<head>','<head>\n  <meta name="offline" content="enabled">');
  write(out+'index.html',html);
  const files=readdirSync(out,{recursive:true}).filter(name=>name!=='sw.js'&&statSync(out+name).isFile() &&
    !/^world\/(?!surfaces)\w+\.json$/.test(name)).map(name=>name.replaceAll('\\','/')).sort();
  const worker=read('web/sw.js','utf8');
  const version=createHash('sha256').update(worker);
  for(const name of files) version.update(name).update(read(out+name));
  write(out+'sw.js',worker.replace('/* assets */[]',JSON.stringify(files)).replace('__VERSION__',version.digest('hex').slice(0,16)));
  console.log('Static simulator built in build/web');
  return files;
}
if (resolve(process.argv[1])===fileURLToPath(import.meta.url)) await build();
