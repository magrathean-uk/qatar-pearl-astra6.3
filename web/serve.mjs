import {createServer} from 'node:http';
import {readFileSync, existsSync, statSync} from 'node:fs';
import {extname, resolve} from 'node:path';
import {gzipSync} from 'node:zlib';
import {build,out} from './build.mjs';

await build();
const args=process.argv.slice(2);
const value=(option,fallback)=>args.includes(option)?args[args.indexOf(option)+1]:fallback;
const port=Number(value('--port',process.env.PORT||3000));
const host=value('--host','0.0.0.0');
const types={'.html':'text/html; charset=utf-8','.mjs':'text/javascript','.js':'text/javascript',
  '.wasm':'application/wasm','.wgsl':'text/plain','.glsl':'text/plain','.json':'application/json','.webmanifest':'application/manifest+json',
  '.css':'text/css','.woff2':'font/woff2','.pdf':'application/pdf','.svg':'image/svg+xml',
  '.webp':'image/webp','.jpg':'image/jpeg','.png':'image/png','.txt':'text/plain; charset=utf-8'};
const dev=args.includes('--dev'),cache=new Map();
createServer((req,res)=>{
  let url;
  try {url=decodeURIComponent(new URL(req.url,'http://localhost').pathname);}
  catch { res.writeHead(400).end(); return; }
  if(url==='/') url='/index.html';
  const live=dev && /^\/(index\.html|app\.css|sw\.js|(?:src|shaders|art)\/[\w.-]+)$/.test(url);
  const file=resolve(live?'web':out,'.'+url);
  if((!live && !file.startsWith(out)) || !existsSync(file) || !statSync(file).isFile()){
    res.writeHead(404).end('Not found');return;
  }
  const ext=extname(file), stats=statSync(file);
  res.setHeader('Content-Type',types[ext]||'application/octet-stream');
  res.setHeader('Cache-Control','no-cache');
  const tag='"'+stats.size+'-'+stats.mtimeMs+'"';
  res.setHeader('ETag',tag);
  if(req.headers['if-none-match']===tag){res.writeHead(304).end();return;}
  const compress=/\bgzip\b/.test(req.headers['accept-encoding']||'') && /\.(?:wasm|data|js|mjs|glsl|wgsl|css|html|json|txt)$/.test(file);
  res.setHeader('Vary','Accept-Encoding');
  let data;
  if(compress) {
    res.setHeader('Content-Encoding','gzip');
    if(cache.get(file)?.tag!==tag) cache.set(file,{tag,data:gzipSync(readFileSync(file),{level:4})});
    data=cache.get(file).data;
  } else data=readFileSync(file);
  res.setHeader('Content-Length',data.length);
  res.end(req.method==='HEAD'?null:data);
}).listen(port,host,()=>console.log('The Pearl listening on http://'+host+':'+port));
