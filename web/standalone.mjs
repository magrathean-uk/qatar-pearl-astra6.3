// Pack the same files as the static site into an HTML document that can
// run directly from disk, without file:// imports, a CDN, or a local server.
import {build as bundle} from 'esbuild';
import {readFileSync as read,writeFileSync as write} from 'node:fs';
import {extname} from 'node:path';
import {gzipSync} from 'node:zlib';
import {build,out} from './build.mjs';

const files=await build();
const result='build/The-Pearl.html';
const types={'.webp':'image/webp','.svg':'image/svg+xml','.woff2':'font/woff2','.wasm':'application/wasm',
  '.json':'application/json','.txt':'text/plain','.pdf':'application/pdf','.wgsl':'text/plain','.glsl':'text/plain'};
const mime=path=>types[extname(path)]||'application/octet-stream';
const inline=path=>'data:'+mime(path)+';base64,'+read(out+path).toString('base64');
async function code(file) {
  const result=await bundle({entryPoints:[out+'src/'+file+'.js'],bundle:true,write:false,platform:'browser',target:'es2022',
    external:['node:*','module'],format:'esm',minify:true,legalComments:'inline'});
  return result.outputFiles[0].text;
}
const [worker,main]=await Promise.all([code('worker'),code('main')]);
const css=read(out+'app.css','utf8').replace(/url\("(.+?)"\)/g,(_,path)=>'url("'+inline(path)+'")');
let html=read(out+'index.html','utf8')
  .replace(/<link rel="manifest".*?>/,'')
  .replace(/<link rel="stylesheet".*?>/,'<style>'+css+'</style>')
  .replace(/"(art\/(?:pearl.svg|marina.webp))"/g,(_,path)=>'"'+inline(path)+'"');
const parts=[];
for(const path of files){
  if(!/^(?:world|art|shaders|engine)\//.test(path)&&!/(?:pdf|txt|json)$/.test(path))continue;
  if(path.endsWith('.mjs')||/marina\.webp|pearl\.svg|icon-\d+\.png/.test(path))continue;
  const compress=/\.(?:wasm|data|glsl|wgsl|txt)$/.test(path);
  let data=read(out+path);
  if(compress)data=gzipSync(data,{level:9});
  parts.push(`<script type="application/octet-stream" data-name="${path}" data-type="${mime(path)}" data-z="${+compress}">${data.toString('base64')}</script>`);
}
// ES modules in this file are local and trusted at build time. Keep arbitrary
// source text away from the HTML parser, including any script end tags.
const quote=js=>JSON.stringify(js).replaceAll('<','\\u003c');
const loader=`
const files=globalThis.PEARL_FILES={};
const url=(data,type)=>URL.createObjectURL(new Blob(data,{type}));
const bytes=b64=>Uint8Array.fromBase64?Uint8Array.fromBase64(b64):Uint8Array.from(atob(b64),v=>v.charCodeAt(0));
for(const item of document.querySelectorAll('script[data-name]')){
  const {name,type,z}=item.dataset;
  let data=bytes(item.textContent);
  item.remove();
  if(z==='1')data=await new Response(new Blob([data]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer();
  files[name]=url([data],type);
}
const wasm={'engine/pearl.data':files['engine/pearl.data'],'engine/pearl.wasm':files['engine/pearl.wasm']};
files['src/worker.js']=url(['globalThis.PEARL_FILES='+JSON.stringify(wasm)+';\\n',${quote(worker)}],'text/javascript');
await import(url([${quote(main)}],'text/javascript'));
`;
html=html.replace('<script type="module" src="src/main.js"></script>',()=>parts.join('\n')+'\n<script type="module">'+loader+'</script>');
write(result,html);
console.log(result+' · '+(Buffer.byteLength(html)/1048576).toFixed(1)+' MiB');
