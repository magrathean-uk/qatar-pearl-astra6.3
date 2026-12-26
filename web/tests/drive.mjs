// Real control decisions at 120 Hz. Track positions are sampled at integer
// seconds to match the archived comparison. The second log records *all*
// changes of pilot path including connectors shorter than a second's travel.
export function drive(sim,seconds) {
  if(!Number.isInteger(seconds)||seconds<1) throw Error('Invalid duration');
  const w=sim.w;
  const cols='path,turn,s,length,error,deck,way,edge,lane,direction,layer,toWay,toEdge,toLane,toDirection,toLayer';
  const trace=['time,x,y,z,yaw,speed,distance,hits,onRoad,contacts,traffic,'+cols];
  const turns=['tick,x,y,z,distance,'+cols];
  const fixed=n=>Number.isFinite(n)?+n.toFixed(4):'';
  let held=0,longest=0,end=0,off=0,s,last=-1,maxDeviation=0,maxGrade=0;
  for(let i=1;i<=120*seconds;i++) {
    const p=w._tick(1,0,0,0,0,0,0,0,0,0,0,0,0)>>>2;
    const road=w._pilotPath();
    if(!road) throw Error('Lost pilot');
    const a=new Float64Array(w.HEAPU8.buffer,road,16);
    const t=w.HEAPF32;
    if(!Number.isFinite(t[p]+t[p+1]+t[p+2]+t[p+3]+t[p+5]+a[4]+a[5])) throw Error('Non-finite drive state');
    held=Math.abs(t[p+4])<.3?held+1:0;
    if(held>longest){longest=held;end=i;}
    if(!t[p+7]) off++;
    maxDeviation=Math.max(maxDeviation,a[4]);
    maxGrade=Math.max(maxGrade,Math.abs(t[p+1]-a[5]));
    if(last!==a[0]) {
      last=a[0];
      turns.push([i,fixed(t[p]),fixed(t[p+1]),fixed(t[p+2]),fixed(t[p+5]),...Array.from(a,fixed)].join(','));
    }
    if(i%120===0){
      s=t.subarray(p,p+24);
      trace.push([i/120,...Array.from(s.subarray(0,9),fixed),s[15],...Array.from(a,fixed)].join(','));
    }
  }
  const note={seconds,metres:fixed(s[5]),kmh:fixed(s[4]*3.6),hits:s[6],offTicks:off,
    stop:fixed(longest/120),ended:fixed(end/120),contacts:s[8],maxDeviation:fixed(maxDeviation),
    maxGrade:fixed(maxGrade),visits:turns.length-1};
  return {trace:trace.join('\n')+'\n',turns:turns.join('\n')+'\n',note};
}
