import { Engine } from './engine.js';
import { Controls } from './controls.js';
import { DrivingAudio } from './audio.js';
import { Capture } from './capture.js';
import { resource } from './files.js';
import { icon } from './icons.js';
import { islandMap } from './map.js';
import { Trail } from './atlas.js';
import { starts, tours, skies, cameras, pad } from './locations.js';
import { districts, destination, Flight } from './island.js';

const $=id=>document.getElementById(id);
const query=new URLSearchParams(location.search);
const home=$('home'),hud=$('hud'),panel=$('panel'),layer=$('layer'),places=$('places');
let canvas=$('road');
let selected=districts[0], current=starts[0], guided=null, stats,engine,controls,capture,flight=null;
let playing=false,controlsHidden=false,modal=null,returnTo=null,cancelMap;
let stage='Island data',pct=3,device='',issue=null;
let quality='auto',cap=60,camera=0,volume=.67,muted=false;
let light=0,day=0,haze=false,clear=false;
let pendingDrive,waiting=false,noticeTimer,hideTimer;
const audio=new DrivingAudio(message=>engine.send(message));
let trail=new Trail();
const textHTML=text=>{
  const span=document.createElement('span');
  span.textContent=text;
  return span.innerHTML;
};
const active=()=>playing && !modal;
const sky=()=>skies.find(s=>s.value===light);
const round=(op,image,title)=>`<button class="round" data-op="${op}" title="${title}">${icon(image)}</button>`;
const menuItem=(op,image,text)=>`<button class="menu-item" data-op="${op}">${icon(image)}${text}</button>`;
const pill=(op,image,text)=>`<button class="pill" data-op="${op}" title="${text}">${icon(image)}<span>${text}</span></button>`;
const seg=(op,labels,choice,values)=>`<div class="seg">${labels.map((name,i)=>`<button class="${(values?.[i]??i)===choice?'active':''}" data-op="${op}" data-value="${values?.[i]??i}">${name}</button>`).join('')}</div>`;
const toggle=(op,label,on)=>`<div class="row">${label}<button class="toggle ${on?'on':''}" data-op="${op}" title="${label}"></button></div>`;
const download=(file,label)=>`<a href="${resource(file)}" download="${file}">${label}</a>`;

for(const node of document.querySelectorAll('[data-icon]')) node.innerHTML=icon(node.dataset.icon);
function toolbar() {
  const sound=round('sound',muted?'mute':'sound',muted?'Turn sound on (M)':'Mute sound (M)');
  const screen=document.fullscreenEnabled?round('screen',document.fullscreenElement?'shrink':'fullscreen','Full screen'):'';
  $('quick').innerHTML=pill('map','map','Island map')+round('tours','route','Guided drives')+round('keys','key','Controls')+sound+
    round('settings','sliders','Settings')+screen;
  $('aerial').hidden=!flight;
  hud.classList.toggle('airborne',!!flight);
  if(flight) {
    $('drivebar').innerHTML=round('map','map','Map (Tab)')+round('weather',sky().icon,'Time and weather')+
      round('photo','camera','Save photo (O)')+round('pause','pause','Options (Esc)');
    $('journey').innerHTML=round('before','back','Previous area')+pill('orbit','orbit','Orbit')+
      round('after','next','Next area')+'<i></i>'+round('tourIsland','play','Tour the island');
    $('district').textContent=flight.place.title;
  } else $('drivebar').innerHTML=round('map','map','Map (Tab)')+
    round('view','view','Change camera (C)')+round('photo','camera','Save photo (O)')+
    sound+round('pause','pause','Pause (Esc)');
  const pedals=[['KeyA','back'],['KeyD','next'],['KeyS','brake'],['KeyW','gas']].map(([k,i])=>
    `<button data-hold="${k}">${icon(i)}</button>`);
  if(!$('touch').children.length) $('touch').innerHTML='<div>'+pedals.slice(0,2).join('')+'</div><div>'+pedals.slice(2).join('')+'</div>';
}
function notify(message,duration=1800) {
  const el=$('toast');
  clearTimeout(noticeTimer);
  el.textContent=message;el.hidden=false;
  noticeTimer=setTimeout(()=>{el.hidden=true;},duration);
}
function peek() {
  hud.classList.remove('quiet');
  clearTimeout(hideTimer);
  hideTimer=setTimeout(()=>hud.classList.add('quiet'),2300);
}
function toggleControls() {
  controlsHidden=!controlsHidden;
  if(modal)resume();
  hud.hidden=controlsHidden;
  $('toast').hidden=true;
  if(!hud.hidden)peek();
}
function select(value,reveal=true) {
  const place=selected=destination(value);
  $('location').innerHTML=icon('pin')+textHTML(place.title);
  $('weather').innerHTML=icon(sky().icon)+sky().name+icon('down');
  $('position').innerHTML='<b>'+(place.id===undefined?'–':pad(place.id+1))+'</b><i>/</i>'+districts.length;
  for(const [i,el] of [...places.children].entries()) el.classList.toggle('chosen',place.id===i);
  const el=places.children[place.id];
  if(!reveal||!el) return;
  const rail=places.getBoundingClientRect(),box=el.getBoundingClientRect();
  let offset=0;
  if(box.left<rail.left+5)offset=box.left-rail.left-6;
  if(box.right>rail.right-5)offset=box.right-rail.right+6;
  if(offset)places.scrollBy({left:offset,behavior:'smooth'});
}
function adjacent(n) {
  const i=((selected.id??0)+n+districts.length)%districts.length;
  if(flight)explore(districts[i]);
  else select(districts[i]);
}
function changeDistrict(n) {
  if(!active() || (!stats.pilot && Math.abs(stats.speed)>.5)) return;
  begin(starts[(Math.max(0,current.i)+n+starts.length)%starts.length]);
}
places.innerHTML=districts.map(s=>`<button class="place" data-op="select" data-value="${s.id}" title="${s.title}">
  <img src="${resource('art/'+s.art+'.webp')}" alt=""><span class="number">${pad(s.id+1)}</span>
  <i>${icon('check')}</i><span>${s.title}</span></button>`).join('');
places.onwheel=e=>{
  if(!e.deltaY||Math.abs(e.deltaX)>Math.abs(e.deltaY))return;
  e.preventDefault();places.scrollBy({left:Math.sign(e.deltaY)*places.children[0].offsetWidth,behavior:'smooth'});
};
toolbar();select(selected,false);
function progress(text,percent) {
  stage=text;pct=percent;
  $('loading-line').style.setProperty('--pct',pct+'%');
  $('loading-line').style.opacity=pct===100?0:1;
  if(modal==='wait') {
    $('stage').textContent=stage;
    $('percent').textContent=pct+'%';
    $('progress').style.width=pct+'%';
  }
}
function setLighting() {
  select(selected,false);
  if(engine.ready) {
    engine.invalidate();
    engine.send({type:'lighting',sun:light,haze:+haze,clear:+clear});
  }
}
function setCamera(next) {
  const c=stats?.camera??0;
  // All three car cameras share the native cycle. Leaving the drone keeps
  // the previous car camera until changed explicitly.
  if(stats?.drone) engine.action('U');
  const mode=next===3?camera:next;
  for(let i=0;i<(mode-c+3)%3;i++)engine.action('C');
  camera=mode;
  if(next===3) engine.action('U');
  stats={...stats,camera,drone:+(next===3)};
}
function sound() {
  audio.set(active() && !flight && !document.hidden,muted?0:volume);
}
function stop() {
  engine.stop();controls.clear();capture.pause();
  audio.set(false);
}
function dismiss() {
  cancelMap?.();cancelMap=null;
  returnTo=modal=null;layer.hidden=true;panel.replaceChildren();
}
function resume() {
  dismiss();
  home.hidden=true;hud.hidden=controlsHidden;playing=true;
  if(flight){flight.then=0;flight.lastStop=performance.now();}
  document.activeElement?.blur();
  sound();capture.resume();engine.start();
  if(flight && !controlsHidden)peek();
  else hud.classList.add('quiet');
}
function close() {
  if(modal==='wait') {waiting=false;pendingDrive=null;}
  if(returnTo) {const back=returnTo;returnTo=null;open(back);return;}
  dismiss();
  if(playing)resume();
}
function toMenu() {
  stop();capture.stop();$('recording').hidden=true;
  playing=false;controlsHidden=false;waiting=false;pendingDrive=null;guided=null;
  flight=null;toolbar();dismiss();home.hidden=false;hud.hidden=true;select(selected);
  $('toast').hidden=true;
}
function streetOf(place) {
  if(place.street)return place.street;
  if(place.id===0)return starts[0];
  return {...place.focus,i:-1,title:place.title,tag:'Nearby street'};
}
function pinFor(place) {
  return place.street??{...place.focus,i:-1,title:place.title,tag:'Island view'};
}
function explore(place) {
  if(issue){open('error');return;}
  if(!engine.ready) {
    pendingDrive={place,exploring:true};waiting=true;
    open('wait');return;
  }
  const fresh=!flight;
  controls.clear();
  if(fresh){
    engine.action('!');
    engine.action('1');
    flight=new Flight(place);
  }else flight.travel(place);
  waiting=false;pendingDrive=null;guided=null;
  current=streetOf(place);
  select(place,false);
  $('turnaround').hidden=true;
  toolbar();
  if(fresh)setLighting();
  resume();
  if(fresh)notify(matchMedia('(pointer: coarse)').matches?
    'Drag to orbit   ·   Pinch to zoom   ·   Two fingers to pan':
    'Drag to orbit   ·   Scroll to zoom   ·   Right-drag to pan',3600);
}
function islandEye(now,aspect) {
  if(!flight)return;
  const view=flight.frame(now,aspect);
  const p=flight.at;
  const altitude=Math.round(view[1]).toLocaleString('en-US')+' m';
  if($('altitude').textContent!==altitude)$('altitude').textContent=altitude;
  $('needle').style.transform='rotate('+(-p.yaw)+'rad)';
  const orbit=$('journey').querySelector('[data-op="orbit"]');
  orbit.classList.toggle('lit',flight.turning);
  const play=$('journey').querySelector('[data-op="tourIsland"]');
  if(!flight.turning)flight.tour=false;
  if(play.classList.toggle('lit',!!flight.tour)!==(play.dataset.on==='yes')){
    play.dataset.on=flight.tour?'yes':'no';
    play.innerHTML=icon(flight.tour?'pause':'play');
    play.title=flight.tour?'Pause tour':'Tour the island';
  }
  if(flight.tour && !flight.motion && now-flight.lastStop>12500) {
    flight.lastStop=now;
    adjacent(1);
  }
  return view;
}
function begin(place,route=null) {
  if(issue){open('error');return;}
  if(!muted)audio.unlock();
  if(!engine.ready) {
    pendingDrive={place,route};waiting=true;
    open('wait');return;
  }
  waiting=false;pendingDrive=null;
  if(flight){flight=null;toolbar();}
  current=place;guided=route;
  trail=new Trail();
  $('turnaround').hidden=true;
  if(!route)select(place);
  controls.clear();
  // A numeric jump preserves a deliberately armed P drive. Scripted
  // journeys cancel themselves in Simulation::jump. Menu starts are fresh.
  if(!playing || place.i<0) engine.action('!');
  if(route) engine.action(route.key);
  else if(place.i<0) {
    engine.invalidate();
    engine.send({type:'place',x:place.x,z:place.z,yaw:place.yaw});
  } else engine.action(place.key);
  stats={...stats,drone:0};
  setCamera(camera);
  setLighting();
  resume();
  $('toast').hidden=true;
}
function startTour(tour) {
  begin(tour.i===10?starts[2]:starts[tour.i],tour);
}
function updateStats(data) {
  // Render packets omit the worker's journey history.
  if(!('canReturn' in data)) data.canReturn=stats?.canReturn;
  stats=data;
  if('endOfRoad' in data) $('turnaround').hidden=!data.endOfRoad;
  if(playing && !flight)trail.sample(data);
  hud.classList.toggle('guided',Boolean(stats.pilot));
  if(!stats.pilot)guided=null;
}
function boot(gl=false) {
  issue=null;
  engine=new Engine(canvas,{
    device:r=>{device=r.api;document.body.dataset.api=device;},
    controls:()=>flight?{}:controls.sample(),
    eye:islandEye,
    progress:(text,i)=>progress(text,[13,26,42,52,64,75,84][i]),
    audio:(samples,id)=>audio.receive(samples,id),
    status:updateStats,
    present:()=>{capture.frame();},
    ready:(data,r)=>{
      progress('Ready',100);
      if('serviceWorker' in navigator && document.querySelector('meta[name=offline]') &&
          !globalThis.PEARL_FILES && (!query.has('inspect')||query.has('offline'))) {
        navigator.serviceWorker.register(resource('sw.js')).catch(error=>console.warn('Offline cache unavailable',error));
      }
      updateStats(data);
      document.body.dataset.ready='true';
      if(pendingDrive && waiting) {
        if(pendingDrive.exploring)explore(pendingDrive.place);
        else begin(pendingDrive.place,pendingDrive.route);
      }
      else if(query.has('view'))explore(districts[Number(query.get('view'))]??districts[0]);
      else if(query.has('start')) {
        const id=query.get('start').toUpperCase();
        const t=tours.find(t=>t.key===id);
        if(t)startTour(t);else begin(starts.find(p=>p.key===id)||starts[0]);
      }
    },
    error:(message,recoverable)=>{
      console.warn(message);
      if(recoverable) {
        const restore=playing || waiting;
        if(playing) {
          pendingDrive=flight?{place:flight.place,exploring:true}:{place:current,route:guided};
          flight=null;toolbar();waiting=true;
        }
        stop();capture.stop();controls.detach();engine.dispose();
        canvas.replaceWith(canvas=canvas.cloneNode(false));
        document.body.dataset.ready='false';
        if(restore){playing=false;home.hidden=false;hud.hidden=true;open('wait');}
        progress('Restarting graphics',5);boot(true);return;
      }
      issue=message;progress('Unavailable',0);
      document.body.dataset.error=message;
      if(playing||waiting)open('error');
      else $('explore').innerHTML=icon('info')+' Graphics unavailable';
    }
  });
  engine.quality=quality;engine.cap=cap;
  capture=new Capture(canvas,audio,notify);
  controls=new Controls(canvas,{
    flight:()=>flight,orbit:()=>command('orbit'),
    active,shortcut,drone:()=>stats?.drone,changed:()=>engine.inputs(),
    takeOver:()=>{if(!stats?.drone)engine.action('!');},
    centre:()=>engine.action('Z'),camera:()=>command('view'),pause:()=>open('pause'),district:changeDistrict
  });
  engine.init(gl);
}
const titles={map:'Island map',keys:'Controls',pause:'Drive paused',tours:'Guided drives',settings:'Settings',
  weather:'Time & weather',credits:'About the island',wait:'Preparing the island',error:'Graphics unavailable'};
const help=[
  ['Accelerate','W','↑'],['Brake · hold to reverse','S','↓'],['Steer','A','D','←','→'],
  ['Handbrake','Space'],['Look around · centre','Drag','Right click'],['Switch camera · drone','C','U'],
  ['Look behind','X'],['Drone up · down · boost','R','F','Shift'],['Hands-free driving','P'],
  ['Recover on road','Delete'],['Restart drive','Shift','Delete'],['Previous journey','Backspace'],
  ['Island map · pause','Tab','Esc'],['District starts','1–9','0'],['Change sunlight · night','L','N'],
  ['Hide or show controls','Z'],['Marine haze · blue sky','H','B'],['Photo · record','O','Y'],['Sound','M']
];
function options() {
  const r=engine.renderer;
  const details=r?device+(r.software?' · Software rendering':'')+(r.frameNo>0?' · '+canvas.width+' × '+canvas.height:'')+
    (engine.fps?' · '+engine.fps+' fps':''):'Connecting to graphics device';
  return `
    <div class="group">
      <h3>Graphics</h3>
      ${seg('quality',['Auto','Eco','High','Ultra'],quality,['auto','0','1','2'])}
      <p class="fine">${details}</p>
      <div class="row">Frame limit ${seg('cap',['30 fps','60 fps'],cap,[30,60])}</div>
    </div>
    <div class="group" ${flight?'hidden':''}>
      <h3>Camera</h3>
      ${seg('camera',playing?cameras:cameras.slice(0,3),playing && stats?.drone ? 3:camera)}
    </div>
    <div class="group">
      <h3>Sound</h3>
      <label class="row">Volume<input id="level" type="range" min="0" max="100" value="${muted?0:Math.round(volume*100)}"><span id="value">${muted?0:Math.round(volume*100)}%</span></label>
    </div>
    <div class="menu">
      ${menuItem('weather',sky().icon,'Time & weather')}
      ${menuItem('keys','key','Controls')}
    </div>
    <div class="info"><button data-op="credits">Map & credits</button>${document.fullscreenEnabled?'<button data-op="screen">Full screen</button>':''}</div>`;
}
function content(name) {
  switch(name) {
    case 'wait': return `<div class="wait">
      <p>${textHTML(pendingDrive?.route?.title||pendingDrive?.place?.title||selected.title)}</p>
      <div class="bar"><i id="progress" style="width:${pct}%"></i></div>
      <div class="row"><small id="stage">${stage}</small><small id="percent">${pct}%</small></div></div>`;
    case 'error':return '<p id="detail"></p><p>Enable hardware acceleration or try a current browser with WebGPU or WebGL 2.</p><div class="actions"><button class="primary" data-op="reload">Retry</button></div>';
    case 'pause':if(flight)return `
      <small>${textHTML(flight.place.title)}</small>
      <button class="primary wide" data-op="resume">${icon('city')} Continue exploring</button>
      <div class="menu">
        ${menuItem('map','map','Island map')}${menuItem('overview','focus','Entire island')}
        ${menuItem('weather',sky().icon,'Time & weather')}${menuItem('resetView','orbit','Reset view')}
        ${menuItem('photo','camera','Save photo')}${menuItem('hideControls','view',controlsHidden?'Show controls':'Hide controls')}
        ${capture.supportsVideo?menuItem('video',capture.recording?'stop':'video',capture.recording?'Save recording':'Record flight'):''}
        ${menuItem('settings','sliders','Settings')}${menuItem('keys','key','Controls')}
        ${menuItem('drive','wheel','Drive here')}${menuItem('tours','route','Guided drives')}
      </div><div class="info"><button data-op="home">${icon('home')} All locations</button>
        <button data-op="credits">Map & credits</button></div>`;
    return `
      <small>${textHTML(guided?.title||current.title)}</small>
      <div class="row stats"><span>${(stats.distance/1000).toFixed(2)} km</span><span>${Math.round(Math.abs(stats.speed)*3.6)} km/h</span><span>${stats.drone?'Drone':cameras[camera]}</span></div>
      <button class="primary wide" data-op="resume">${icon('play')} Continue driving</button>
      <div class="menu">
        ${menuItem('map','map','Island map')}${menuItem('tours','route','Guided drives')}
        ${menuItem('above','city','Explore above')}
        ${menuItem('pilot','wheel',stats.pilot?'Take control':'Hands-free')}
        ${menuItem('reset','reset',guided?'Restart drive':'Reset car')}
        ${menuItem('recover','wheel','Recover on road')}
        ${stats.canReturn?menuItem('previous','back','Previous journey'):''}
        ${menuItem('weather',sky().icon,'Time & weather')}
        ${menuItem('view','view','Camera')}
        ${menuItem('photo','camera','Save photo')}${menuItem('hideControls','view',controlsHidden?'Show controls':'Hide controls')}
        ${capture.supportsVideo?menuItem('video',capture.recording?'stop':'video',capture.recording?'Save recording':'Record drive'):''}
        ${menuItem('settings','sliders','Settings')}${menuItem('keys','key','Controls')}
      </div><div class="info"><button data-op="home">${icon('home')}Starting locations</button><button data-op="sound">${icon(muted?'mute':'sound')}${muted?'Sound off':'Sound on'}</button></div>`;
    case 'map':return '<div id="island"></div>';
    case 'tours':return `
      <div class="tours">${tours.map(t=>`
      <button class="tour" data-op="tour" data-value="${t.key}">
        <img src="${resource('art/'+t.i+'.webp')}" alt="">
        <div><b>${t.title}</b><span>${t.tag}</span></div><kbd>${t.key}</kbd>
      </button>`).join('')}</div>
      <p>Choose a hands-free drive. Steer, accelerate or brake to take over at any time.</p>`;
    case 'keys':return `${!playing||flight?'<h3>Explore in 3D</h3><p>Drag to orbit. Use the wheel or pinch to zoom. Right-drag or use two fingers to pan. Double-click or double-tap to move closer.</p><p>W A S D moves the focus. Arrow keys rotate and tilt. Space toggles orbit. Use [ and ] to change location, Home for the whole island and Tab to open the map. Press O to save a photo.</p>':''}
      ${flight?'':'<h3>Driving</h3>'}<div class="legend">${(flight?help.slice(-4):help).map(([action,...keys])=>`<div class="row"><span>${action}</span><div class="keys">${keys.map(key=>'<kbd>'+key+'</kbd>').join('')}</div></div>`).join('')}</div>
      <p class="fine">Use the on-screen pedals on touch devices. With a controller, steer on the left stick and look on the right. Use the right trigger for throttle and the left trigger to brake. A pulls the handbrake and B selects reverse.</p>`;
    case 'settings':return options();
    case 'weather':return `<div class="group weather">
      ${skies.map(s=>`<button data-op="time" data-value="${s.value}" class="menu-item ${light===s.value?'active':''}">
        ${icon(s.icon)}${s.name}${light===s.value?icon('check'):''}</button>`).join('')}
      </div>
      <div class="group">
        ${toggle('haze','Marine haze',haze)}
        ${toggle('clear','Clear blue sky',clear)}
        <p class="fine">Clear blue sky applies to daylight without haze.</p>
      </div>
      <button class="primary wide" data-op="apply">Done</button>`;
    case 'credits':return `
      <p>The Pearl, Doha, Qatar. Explore the island and its approaches in a real-time reconstruction based on mapped streets, reference film and hand-built landmarks.</p>
      <p>Building heights, hidden façades and traffic patterns include estimates. The simulation is for exploration.</p>
      <p>Map data © OpenStreetMap contributors, ODbL. Textures and lighting sources are listed in the credits.</p>
      <div class="info">${download('Map.pdf','Driving map')}${download('Credits.txt','Credits')}${download('Surface-sources.json','Surface sources')}</div>
      <div class="info">${download('fonts/manrope-LICENSE.txt','Manrope license')}${download('fonts/bodoni-moda-LICENSE.txt','Bodoni Moda license')}</div>`;
  }
}
function open(name) {
  if(!modal && playing)stop();
  cancelMap?.();cancelMap=null;
  if(modal!==name) {
    if(modal==='pause'||modal==='settings') returnTo=modal;
    else if(name==='pause'||name==='wait') returnTo=null;
  }
  modal=name;hud.hidden=true;
  panel.className=name==='map'?'map-panel':name==='tours'?'tour-panel':'';
  layer.hidden=false;
  const scroll=panel.scrollTop;
  panel.innerHTML=`<div class="panel-head"><h2>${name==='pause'&&flight?'Island explorer':titles[name]}</h2>${round('close','close','Close')}</div>`+content(name);
  panel.scrollTop=scroll;
  if(name==='map') {
    islandMap($('island'),{chosen:playing&&!flight?current:pinFor(selected),car:playing&&!flight?stats:null,
      trail:playing&&!flight?trail.points:[],focus:flight?.at,
      choose:p=>{if(!playing)select(p);},explore:p=>explore(destination(p)),drive:p=>begin(p)})
        .then(cancel=>{if(modal==='map')cancelMap=cancel;else cancel?.();})
        .catch(e=>{console.error(e);notify('Island map could not load');});
  } else if(name==='error') $('detail').textContent=issue;
  else if(name==='settings') $('level').oninput=e=>{
    volume=e.target.value/100;muted=volume===0;
    $('value').textContent=Math.round(volume*100)+'%';toolbar();
  };
}
function updateLight(key) {
  if(key==='L') light=day=(day+1)%4;
  if(key==='N')light=light<0?day:-1;
  if(key==='H')haze=!haze;
  if(key==='B')clear=!clear;
  setLighting();
}
function command(op,value) {
  switch(op) {
    case 'prev':adjacent(-1);break;
    case 'next':adjacent(1);break;
    case 'select':select(districts[+value]);break;
    case 'close':close();break;
    case 'home':toMenu();break;
    case 'reload':location.reload();break;
    case 'resume':resume();break;
    case 'hideControls':toggleControls();break;
    case 'apply':if(playing && !returnTo)resume();else close();break;
    case 'explore':explore(selected);break;
    case 'above':explore(destination({...stats,i:-1,title:current.title}));break;
    case 'overview':explore(districts[0]);break;
    case 'resetView':explore(flight.place);break;
    case 'drive':
      if(flight&&Math.hypot(flight.at.x-selected.focus.x,flight.at.z-selected.focus.z)>24)
        begin({...flight.at,i:-1,title:'Map location',tag:'Nearby street'});
      else begin(streetOf(selected));
      break;
    case 'before':adjacent(-1);break;
    case 'after':adjacent(1);break;
    case 'closer':flight.zoom(.62);break;
    case 'farther':flight.zoom(1/.62);break;
    case 'north':
      flight.interrupt();flight.goal.yaw=0;flight.goal.tilt=Math.PI*.499;break;
    case 'orbit':
      flight.turning=!flight.turning;
      flight.tour=false;
      break;
    case 'tourIsland':
      flight.turning=flight.tour=!flight.tour;
      if(flight.tour)adjacent(1);
      break;
    case 'tour':startTour(tours.find(t=>t.key===value));break;
    case 'screen': {
      const p=document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen();
      p.catch(()=>notify('Full screen unavailable'));break;
    }
    case 'sound': {
      if(!volume)volume=.67;
      muted=!muted;
      if(!muted)audio.unlock();
      sound();toolbar();
      if(['pause','settings'].includes(modal))open(modal);
      break;
    }
    case 'clear':case 'haze':updateLight(op==='clear'?'B':'H');open('weather');break;
    case 'time':
      light=+value;if(light>=0)day=light;
      setLighting();open('weather');break;
    case 'view':setCamera(stats.drone?camera:(camera+1)%3);if(modal)resume();break;
    case 'camera':
      if(!playing)camera=+value;
      else setCamera(+value);
      open('settings');break;
    case 'quality':engine.quality=quality=value;engine.invalidate();open('settings');break;
    case 'cap':engine.cap=cap=+value;open('settings');break;
    case 'reset':
      begin(current,guided);
      break;
    case 'recover':
    case 'previous':
      if(op==='previous' && !stats.canReturn) {notify('No previous journey yet');break;}
      controls.clear();
      guided=null;
      trail=new Trail();
      $('turnaround').hidden=true;
      engine.action(op==='previous'?'A':'D');
      if(modal)resume();
      break;
    case 'pilot':engine.action('P');if(modal)resume();break;
    case 'turnaround':
      if(!active() || $('turnaround').hidden)return;
      begin({i:-1,x:stats.x,z:stats.z,yaw:stats.yaw+Math.PI,title:'Return drive',tag:'Opposite lane'});
      engine.action('P');
      break;
    case 'photo':capture.still=true;if(modal)resume();break;
    case 'video':
      if(!muted)audio.unlock();
      $('recording').hidden=!capture.video();
      if(modal)resume();break;
    default: if(titles[op])open(op);
  }
}
function shortcut(e) {
  const key=e.key.length===1?e.key.toUpperCase():e.key;
  if(key==='Escape'){
    if(modal)close();else if(playing)open('pause');else return false;
  } else if(key==='M') command('sound');
  else if(key==='Tab'||e.code==='Slash'){
    if(modal==='map')close();else if(!modal)open('map');else return false;
  } else if(modal) {
    if(modal==='tours' && tours.some(t=>t.key===key))command('tour',key);
    else return false;
  } else if(key==='Enter' && !playing && !e.target.matches('button'))explore(selected);
  else if(playing && key==='Z')toggleControls();
  else if(!playing && key==='ArrowRight')adjacent(1);
  else if(!playing && key==='ArrowLeft')adjacent(-1);
  else if(flight && key==='Home')command('overview');
  else if(flight && (key==='['||key===']'))adjacent(key==='['?-1:1);
  else if(flight && /^[0-9]$/.test(key))explore(destination(starts.find(s=>s.key===key)));
  else if(flight && !['L','N','H','B','O','Y'].includes(key))return false;
  else if(/^[0-9]$/.test(key))begin(starts.find(s=>s.key===key));
  else if(tours.some(t=>t.key===key))command('tour',key);
  else if(['L','N','H','B'].includes(key))updateLight(key);
  else if(!playing)return false;
  else if(key==='Enter' && !$('turnaround').hidden)command('turnaround');
  else if(key==='C')command('view');
  else if(key==='U')setCamera(stats.drone?camera:3);
  else if(key==='O')command('photo');
  else if(key==='Y')command('video');
  else if(key==='P')command('pilot');
  else if(key==='Delete')command(e.shiftKey?'reset':'recover');
  else if(key==='Backspace')command(e.shiftKey?'reset':'previous');
  else if(key==='['||key===']')changeDistrict(key==='['?-1:1);
  else return false;
  return true;
}

document.addEventListener('click',e=>{
  const button=e.target.closest('[data-op]');
  if(button)command(button.dataset.op,button.dataset.value);
  else if(e.target===layer)close();
});
document.addEventListener('fullscreenchange',toolbar);
document.addEventListener('pointermove',e=>{
  if(active() && !hud.hidden && !e.buttons && (flight || e.clientY<92))peek();
});
document.addEventListener('pointerdown',e=>{
  if(active() && hud.hidden && e.target===canvas) {
    toggleControls();
    e.stopPropagation();
  }
},true);
document.addEventListener('visibilitychange',()=>{if(document.hidden && active())open('pause');});
window.addEventListener('blur',()=>{if(active())open('pause');});
window.addEventListener('pagehide',()=>capture.stop());
// Optional, read-only diagnostics for the browser regression tests.
if(query.has('inspect')) Object.defineProperty(window,'pearl',{get:()=>({
  exploring:!!flight,area:flight?.place.title,focus:flight?{...flight.at}:null,orbit:flight?.turning,
  ...stats,playing,modal,stage,device,frames:engine.renderer?.frameNo,ready:engine.ready,
  gpuMs:engine.renderer?.feedback?.ms,water:engine.renderer?.waterVisible,moving:engine.renderer?.motionCount,
  quality:engine.lastQuality,triangles:engine.renderer?.triangles,meshes:engine.renderer?.meshCount,
  size:[canvas.width,canvas.height],fps:engine.fps,muted,recording:!!capture.recording
})});
boot(query.get('renderer')==='webgl');
