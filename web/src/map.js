import { unpack } from './textures.js';
import { starts, pad } from './locations.js';
import { icon } from './icons.js';
import { streetsOf, nearRoad, face, gazetteer, locationOf, search, canReversePin } from './atlas.js';

let data;
async function loadChart() {
  const chart=JSON.parse(new TextDecoder().decode(await unpack('map')));
  const paths={};
  for(const [key,lines] of Object.entries(chart.shapes)) {
    const path=paths[key]=new Path2D();
    for(const line of lines) {
      path.moveTo(line[0],line[1]);
      for(let j=2;j<line.length;j+=2) path.lineTo(line[j],line[j+1]);
      if(!['road','service'].includes(key)) path.closePath();
    }
  }
  const roads=streetsOf(chart);
  return {paths,roads,catalog:gazetteer(roads,chart.places)};
}
const clamp=(n,a,b)=>Math.max(a,Math.min(n,b));

export async function islandMap(parent,{chosen,car,choose,drive,explore,focus,trail=[]}) {
  let current=chosen;
  parent.innerHTML=`
    <div class="map-area">
      <canvas id="chart"></canvas>
      <div class="north">N<svg viewBox="0 0 20 20"><path fill="currentColor" d="M10 0 18 19 10 15 2 19Z"/></svg></div>
      <div class="lookup">
        <label>${icon('search')}<input type="search" maxlength="70" placeholder="Search streets & places" autocomplete="off"></label>
        <div class="results" hidden></div>
      </div>
      <div class="map-tools">
        <button class="round" data-zoom="1.6" title="Zoom in">${icon('plus')}</button>
        <button class="round" data-zoom="0.625" title="Zoom out">${icon('minus')}</button>
        <button class="round" data-zoom="0" title="Fit island">${icon('fullscreen')}</button>
        ${car?`<button class="round" data-zoom="car" title="Find car">${icon('focus')}</button>`:''}
      </div>
      <div class="scale-line"></div>
      <div class="cartography">© OpenStreetMap contributors</div>
    </div>
    <div class="map-bottom">
      <div class="selection"><small></small><strong></strong></div>
      <button class="round" data-flip title="Face the other direction" hidden>${icon('flip')}</button>
      <button class="glass" data-go>${icon('wheel')} Drive</button>
      <button class="primary" data-fly>Explore ${icon('arrow')}</button>
    </div>`;
  const {paths,roads,catalog}=await (data??=loadChart());
  if(!parent.isConnected) return;
  const canvas=parent.querySelector('#chart');
  const swap=parent.querySelector('[data-flip]');
  const field=parent.querySelector('input');
  const results=parent.querySelector('.results');
  const ctx=canvas.getContext('2d');
  let cx=350,cz=160,scale=0,w,h,base,ratio;
  const contacts=new Map();
  let origin,dragged=false,span=0;
  let markers=[];
  const toPixel=(x,z)=>({x:(x-cx)*scale+w/2,y:(z-cz)*scale+h/2});
  function draw() {
    if(!canvas.isConnected) return;
    cx=clamp(cx,-3300,3500);
    cz=clamp(cz,-2500,2200);
    ctx.setTransform(ratio,0,0,ratio,0,0);
    ctx.fillStyle='#0e3441';ctx.fillRect(0,0,w,h);
    const grad=ctx.createRadialGradient(w*.48,h*.48,0,w*.5,h*.5,w*.65);
    grad.addColorStop(0,'#236470');grad.addColorStop(1,'#0c2937');
    ctx.fillStyle=grad;ctx.fillRect(0,0,w,h);
    ctx.save();ctx.translate(w/2,h/2);ctx.scale(scale,scale);ctx.translate(-cx,-cz);
    ctx.lineJoin='round';ctx.lineCap='round';
    const line=(id,color,px)=>{ctx.strokeStyle=color;ctx.lineWidth=px/scale;ctx.stroke(paths[id]);};
    const fill=(id,color)=>{ctx.fillStyle=color;ctx.fill(paths[id],'evenodd');};
    line('land','#61c0bc19',20);line('land','#7bc8c947',5);
    fill('land','#708784');line('land','#d7d4b7',1);
    fill('water','#194e5a');fill('beach','#c0b996');
    fill('building','#4c6868');
    line('service','#aab6a6',Math.max(.42,scale*4));
    line('road','#385559',Math.max(2,scale*12));
    line('road','#f2e5c4',Math.max(1.25,scale*9));
    if(trail.length>1) {
      ctx.beginPath();ctx.moveTo(trail[0].x,trail[0].z);
      for(const p of trail)ctx.lineTo(p.x,p.z);
      ctx.lineWidth=5/scale;ctx.strokeStyle='#0a273cbb';ctx.stroke();
      ctx.lineWidth=2.6/scale;ctx.strokeStyle='#5aebf2';ctx.stroke();
    }
    ctx.restore();
    const label=(text,px,py)=>{
      ctx.fillStyle='#e1f1eeae';ctx.font='500 11px Manrope,sans-serif';ctx.textAlign='center';
      ctx.fillText(text,px,py);
    };
    for(const [s,x,z] of [['A R A B I A N   G U L F',1800,-1140],['I S O L A   D A N A',2510,1700]]) {
      const p=toPixel(x,z);label(s,p.x,p.y);
    }
    // Text stays in screen space. Screen-space boxes keep the names
    // clear of one another at every zoom and after a phone rotates.
    if(scale>.23) {
      const boxes=[];
      for(const m of [...starts,current,...(car?[car]:[])]) {
        const {x,y}=toPixel(m.x,m.z);boxes.push([x,y,25,25]);
      }
      ctx.save();ctx.textAlign='center';ctx.textBaseline='middle';
      ctx.lineJoin='round';ctx.lineWidth=3;
      for(const p of catalog) {
        const street=p.kind==='road';
        if(!street && (p.kind==='start'||scale<.85))continue;
        if(street && p.length*scale<75)continue;
        const {x,y}=toPixel(p.x,p.z);
        if(x<16||y<22||x>w-16||y>h-32)continue;
        ctx.font=street?'750 11px Manrope,sans-serif':'650 10px Manrope,sans-serif';
        const hw=ctx.measureText(p.name).width/2+9;
        if(x<hw||x>w-hw||boxes.some(([bx,by,r,t])=>Math.abs(x-bx)<hw+r && Math.abs(y-by)<12+t))continue;
        boxes.push([x,y,hw,12]);
        ctx.strokeStyle=street?'#11323aeb':'#19353dec';ctx.fillStyle=street?'#fff1ce':'#daf4f1';
        ctx.strokeText(p.name,x,y);ctx.fillText(p.name,x,y);
      }
      ctx.restore();
    }
    markers=[];
    function marker(place,selected) {
      const {x,y}=toPixel(place.focusX??place.x,place.focusZ??place.z);
      if(x<-25||x>w+25||y<-25||y>h+25) return;
      const radius=selected?16:12;
      let px=x,py=y;
      // A small nudge separates nearby numbered pins when zoomed out. The
      // hairline always terminates at the selected map coordinates.
      for(let j=0;j<20;j++) {
        const other=markers.find(p=>Math.hypot(p.x-px,p.y-py)<radius+p.radius+4);
        if(!other) break;
        const a=Math.atan2(py-other.y,px-other.x);
        px=other.x+Math.cos(a)*(other.radius+radius+5);
        py=other.y+Math.sin(a)*(other.radius+radius+5);
      }
      markers.push({x:px,y:py,radius,place});
      ctx.save();ctx.translate(px,py);
      ctx.lineWidth=1.2;ctx.strokeStyle='#fff8e3';
      ctx.beginPath();ctx.moveTo(x-px,y-py);ctx.lineTo(0,0);ctx.stroke();
      ctx.shadowColor='#0b191d88';ctx.shadowBlur=8;
      ctx.beginPath();ctx.arc(0,0,radius,0,Math.PI*2);
      ctx.fillStyle=selected?'#ffda96':'#123440';ctx.fill();ctx.stroke();
      ctx.shadowBlur=0;
      ctx.fillStyle=selected?'#18343e':'#fff4d9';ctx.textAlign='center';ctx.textBaseline='middle';
      if(place.i<0){
        ctx.rotate(place.yaw);
        ctx.beginPath();ctx.moveTo(0,-10);ctx.lineTo(7,8);ctx.lineTo(0,4);ctx.lineTo(-7,8);ctx.closePath();ctx.fill();
      } else {
        ctx.font='750 11px Manrope, sans-serif';ctx.fillText(pad(place.i+1),0,.5);
      }
      ctx.restore();
    }
    for(const p of starts) if(p.i!==current.i) marker(p,false);
    marker(current,true);
    if(car) {
      const {x,y}=toPixel(car.x,car.z);
      ctx.save();ctx.translate(x,y);ctx.rotate(car.yaw);
      ctx.fillStyle='#55deed';ctx.strokeStyle='#fff';ctx.lineWidth=1.6;
      ctx.beginPath();ctx.moveTo(0,-8);ctx.lineTo(6,7);ctx.lineTo(0,4);ctx.lineTo(-6,7);ctx.closePath();ctx.fill();ctx.stroke();ctx.restore();
    }
    const length=[5,10,25,50,100,200,500,1000,2000].filter(n=>scale*n<104).pop()||5;
    const bar=parent.querySelector('.scale-line');
    bar.style.width=(length*scale)+'px';bar.textContent=length+' m';
    swap.hidden=!canReversePin(current);
    parent.querySelector('.selection small').textContent=current.tag;
    parent.querySelector('.selection strong').textContent=current.title;
  }
  const resize=()=>{
    w=canvas.clientWidth;h=canvas.clientHeight;
    ratio=Math.min(2,devicePixelRatio);
    canvas.width=Math.round(w*ratio);canvas.height=Math.round(h*ratio);
    const zoom=scale?scale/base:1;
    base=Math.min(w/6050,h/3450);
    scale=base*zoom;
    draw();
  };
  const observer=new ResizeObserver(resize);
  observer.observe(canvas);
  resize();
  if(focus) {
    cx=focus.x;cz=focus.z;
    scale=clamp(w/Math.max(210,focus.r*2.9),base,base*30);
    draw();
  }
  function zoom(f,x=w/2,y=h/2) {
    const previous=scale;
    scale=clamp(scale*f,base*.82,base*44);
    cx+=(x-w/2)*(1/previous-1/scale);
    cz+=(y-h/2)*(1/previous-1/scale);
    draw();
  }
  function point(e) {
    const rect=canvas.getBoundingClientRect();
    return {x:e.clientX-rect.left,y:e.clientY-rect.top};
  }
  canvas.onwheel=e=>{e.preventDefault();const p=point(e);zoom(Math.exp(-e.deltaY*.00175),p.x,p.y);};
  canvas.onpointerdown=e=>{
    results.hidden=true;field.blur();
    canvas.setPointerCapture(e.pointerId);
    origin=point(e);contacts.set(e.pointerId,origin);dragged=contacts.size>1;
  };
  canvas.onpointermove=e=>{
    const prev=contacts.get(e.pointerId);
    if(!prev)return;
    const p=point(e);contacts.set(e.pointerId,p);
    if(contacts.size===2) {
      const [a,b]=contacts.values();
      const dist=Math.hypot(a.x-b.x,a.y-b.y);
      if(span>0)zoom(dist/span,(a.x+b.x)/2,(a.y+b.y)/2);
      span=dist;
      return;
    }
    if(!dragged && Math.hypot(p.x-origin.x,p.y-origin.y)<4) return;
    dragged=true;cx-=(p.x-prev.x)/scale;cz-=(p.y-prev.y)/scale;draw();
  };
  canvas.onpointercancel=e=>{contacts.delete(e.pointerId);span=0;dragged=true;};
  canvas.onpointerup=e=>{
    contacts.delete(e.pointerId);span=0;
    if(dragged)return;
    const p=point(e);
    const pin=markers.find(m=>Math.hypot(p.x-m.x,p.y-m.y)<=m.radius+6);
    if(pin) current=pin.place;
    else {
      const x=(p.x-w/2)/scale+cx,z=(p.y-h/2)/scale+cz;
      if(x< -2700||x>3550||z< -1640||z>1700)return;
      const {found,distance}=nearRoad(roads,x,z,car?.yaw);
      if(!found)return;
      current=distance*scale>20?{...found,focusX:x,focusZ:z,title:'Map location',tag:'Aerial view'}:found;
    }
    field.value='';
    if(!car) choose(current);
    draw();
  };
  swap.onclick=()=>{
    current=face(current,current.yaw+Math.PI);
    if(!car)choose(current);
    draw();
  };
  function showResults() {
    results.replaceChildren();
    results.hidden=!field.value.trim();
    if(results.hidden)return;
    for(const p of search(catalog,field.value,12)) {
      const location=locationOf(p,roads,car?.yaw);
      if(!location)continue;
      const b=document.createElement('button');
      b.innerHTML=icon(p.kind==='road'?'route':p.start?'wheel':'pin');
      const text=document.createElement('span');
      text.textContent=p.name;
      b.append(text);
      b.onclick=()=>{
        current=location;
        results.hidden=true;
        field.value=p.name;
        field.blur();
        cx=current.focusX??current.x;cz=current.focusZ??current.z;
        scale=Math.max(base*7,Math.min(1.45,base*24));
        if(!car)choose(current);
        draw();
      };
      results.appendChild(b);
      if(results.children.length===6)break;
    }
    if(!results.children.length) {
      const text=document.createElement('div');
      text.textContent='No nearby roads or places';
      results.append(text);
    }
  }
  field.oninput=field.onfocus=showResults;
  field.onkeydown=e=>{
    if(e.key==='Enter' && !results.hidden) {
      e.preventDefault();results.querySelector('button')?.click();
    } else if(e.key==='Escape') {
      e.preventDefault();e.stopPropagation();
      results.hidden=true;field.blur();
    }
  };
  parent.querySelector('[data-go]').onclick=()=>drive(current);
  parent.querySelector('[data-fly]').onclick=()=>explore(current);
  parent.querySelectorAll('[data-zoom]').forEach(b=>b.onclick=()=>{
    const v=b.dataset.zoom;
    if(v==='car') {cx=car.x;cz=car.z;scale=base*5;draw();}
    else if(v==='0') {cx=350;cz=160;scale=base;draw();}
    else zoom(Number(v));
  });
  return ()=>observer.disconnect();
}
