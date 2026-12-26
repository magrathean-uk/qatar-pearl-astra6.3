// Project the same ODbL map as the engine. Keep paths at decimetre accuracy
// for picking between narrow, parallel lanes at maximum zoom.
export function buildChart(raw) {
  const shapes={}, streets=[], places=[];
  for(const way of raw.split('\nW ').slice(1)) {
    const [info,positions,...rest]=way.trim().split('\n');
    const tags=Object.fromEntries(rest.map(line=>line.split('\t')));
    let key=tags.pearl;
    const name=tags['name:en'] || tags.name || tags.ref || '';
    const location=['building','place','point','area','beach'].includes(key) && name && !tags.highway;
    if (!location && !['land','water','building','road','beach'].includes(key)) continue;
    const path=positions.slice(2).split(' ').map(Number).map(n=>Math.round(n*10)/10);
    const aliases=[...new Set([tags.name,tags['name:ar'],tags['alt_name:en'],tags.alt_name,tags.ref]
      .filter(n=>n && n!==name))];
    if(location) {
      let x=0,z=0;
      for(let i=0;i<path.length;i+=2) {x+=path[i];z+=path[i+1];}
      places.push({name,x:Math.round(x*2/path.length),z:Math.round(z*2/path.length),aliases,kind:key});
      if(key!=='building' && key!=='beach') continue;
    }
    if(info.split(' ')[1]==='1') path.push(path[0],path[1]);
    if(key==='road') {
      const service=tags.highway==='service';
      const access=tags.motor_vehicle || tags.vehicle || tags.access;
      const restricted=['private','no','customers','delivery'].includes(access);
      const one=['yes','1','true'].includes(tags.oneway) || (tags.oneway!=='no' &&
        (tags.junction==='roundabout'||tags.highway==='motorway'));
      if(service) key='service';
      streets.push({name,aliases,one,restricted,service,index:shapes[key]?.length??0});
    }
    (shapes[key]??=[]).push(path);
  }
  return {shapes,streets,places};
}
