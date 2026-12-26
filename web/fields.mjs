// Pack the final CPU light fields into the web bundle. Run via web/Lighting.mk.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {gzipSync} from 'node:zlib';
import {resolve} from 'node:path';
import {fileURLToPath} from 'node:url';

// Visibility and receiver elevation are a pair. Averages across a bridge edge
// or a gap can otherwise create dark patches on a completely unrelated deck.
// Keep the most frequent deck, using the upper one to break a tie. Elevations
// within 25 cm are a single surface (slopes, paving and kerbs).
export function groundField(source,w,h) {
  if(w%2 || h%2 || source.length!==w*h*2) throw Error('Invalid ground field size');
  const result=new Uint8Array(w*h/2);
  const step=w*2, group=[0,2,step,step+2];
  let j=0;
  for(let y=0;y<h;y+=2) for(let x=0;x<w;x+=2) {
    const p=y*step+x*2;
    let g=source[p+1];
    if(g===source[p+3] && g===source[p+step+1] && g===source[p+step+3]) {
      result[j++]=g?(source[p]+source[p+2]+source[p+step]+source[p+step+2]+2)>>2:255;
      result[j++]=g;
      continue;
    }
    let count=0;
    for(const a of group) {
      const grade=source[p+a+1];
      if(!grade)continue;
      let n=0;
      for(const b of group) {
        const neighbour=source[p+b+1];
        if(neighbour && Math.abs(grade-neighbour)<=2)n++;
      }
      if(n>count || (n===count && grade>g)){g=grade;count=n;}
    }
    let visibility=0,height=0;
    for(const a of group) {
      const grade=source[p+a+1];
      if(grade && Math.abs(g-grade)<=2) {
        visibility+=source[p+a];
        height+=grade;
      }
    }
    result[j++]=count?Math.round(visibility/count):255;
    result[j++]=count?Math.round(height/count):0;
  }
  return result;
}

export function packageFields(source,destination) {
  mkdirSync(destination,{recursive:true});
  const ground=readFileSync(resolve(source,'groundlight.pgl'));
  const probes=readFileSync(resolve(source,'probes.prb'));
  const u32=(b,i)=>b.readUInt32LE(i);
  if(ground.toString('ascii',0,8)!=='PGRLIT01'||u32(ground,8)!==1 ||
     u32(ground,12)!==12500||u32(ground,16)!==6680||u32(ground,20)!==127||u32(ground,24)!==0)
    throw Error('Expected a complete, final seven-layer ground bake');
  const count=u32(probes,12), width=u32(probes,32),height=u32(probes,36);
  if(probes.toString('ascii',0,8)!=='PEARLPRB'||u32(probes,8)!==2||
     !count||count>3500||width!==4160||height!==Math.ceil(count/32)*66||
     u32(probes,56)!==127||u32(probes,60)!==0||probes.length!==64+count*12+width*height*4)
    throw Error('Expected a complete, full-resolution reflection atlas');
  const save=(name,bytes)=>{
    const data=gzipSync(bytes,{level:9});
    writeFileSync(resolve(destination,name+'.gz'),data);
    console.log(name,bytes.length,'bytes →',data.length,'compressed');
  };
  save('ground',groundField(ground.subarray(64),12500,6680));
  save('probes',probes);
}
if(process.argv[1] && resolve(process.argv[1])===fileURLToPath(import.meta.url)) {
  packageFields(process.argv[2],process.argv[3]);
}
