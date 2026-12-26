// Match Renderer.mm's wraparound height filter. Author the channel before
// compression so browser mipmaps filter the leafy surface and its relief
// together. The source texture has no alpha.
export function hedgeRelief(pixels,side) {
  if(pixels.length!==side*side*4) throw Error('Unexpected hedge dimensions');
  const intensity=Float32Array.from({length:256},(_,i)=>{
    const v=i/255;
    return v<=.04045?v/12.92:((v+.055)/1.055)**2.4;
  });
  const count=side*side,light=new Float32Array(count),soft=new Float32Array(count);
  const mean=[0,0,0];
  for(let j=0;j<count;j++){
    const r=intensity[pixels[j*4]],g=intensity[pixels[j*4+1]],b=intensity[pixels[j*4+2]];
    light[j]=r*.30+g*.57+b*.13;
    mean[0]+=r;mean[1]+=g;mean[2]+=b;
  }
  for(let y=0;y<side;y++)for(let x=0;x<side;x++){
    let sum=0;
    for(let v=-1;v<=1;v++){
      const row=((y+v+side)%side)*side;
      const a=light[row+(x+side-1)%side],b=light[row+x],c=light[row+(x+1)%side];
      sum+=(a+2*b+c)*(v===0?2:1);
    }
    soft[y*side+x]=Math.sqrt(sum/16);
  }
  const sorted=soft.slice().sort();
  const k=Math.floor(count/50);
  const lo=sorted[k],hi=Math.max(lo+.0001,sorted[count-1-k]);
  for(let j=0;j<count;j++)
    pixels[j*4+3]=Math.max(1,Math.min(255,Math.round(255*(soft[j]-lo)/(hi-lo))));
  return mean.map(sum=>sum/count);
}
