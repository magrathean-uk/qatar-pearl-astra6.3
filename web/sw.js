// build.mjs supplies the content version and the exact local files in this
// release. Do not activate a partial island or mix WASM, data and shaders.
const files=/* assets */[];
const prefix='pearl-'+self.registration.scope+'-';
const version=prefix+'__VERSION__';
self.addEventListener('install',event=>{
  event.waitUntil((async()=>{
    const cache=await caches.open(version);
    await cache.addAll(files.map(name=>new Request(new URL(name,self.registration.scope),{cache:'reload'})));
  })());
});
self.addEventListener('activate',event=>{
  event.waitUntil((async()=>{
    const keys=await caches.keys();
    await Promise.all(keys.filter(k=>k.startsWith(prefix)&&k!==version).map(key=>caches.delete(key)));
    await self.clients.claim();
  })());
});
const paths=new Set(files.map(name=>new URL(name,self.registration.scope).pathname));
self.addEventListener('fetch',event=>{
  if(event.request.method!=='GET')return;
  const url=new URL(event.request.url);
  if(url.origin!==location.origin)return;
  if(url.href.split('?')[0]===self.registration.scope)url.pathname+='index.html';
  if(!paths.has(url.pathname))return;
  event.respondWith((async()=>{
    const cache=await caches.open(version);
    return (await cache.match(url.href,{ignoreSearch:true}))||fetch(event.request);
  })());
});
