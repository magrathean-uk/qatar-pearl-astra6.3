// Simple little-endian table of byte lengths. None of the documents are
// decoded to JS strings, and the C++ engine keeps its original asset paths.
const magic=0x31425750; // PWB1
export const engineInputs=['assets/pearl.map','assets/spawns.txt','web/engine/recess.pao'];
const destinations=['assets/pearl.map','assets/spawns.txt','assets/ambient/recess.pao'];
const header=4*(1+destinations.length);

export function packWorld(files) {
  if(files.length!==destinations.length) throw Error('Missing world input');
  const data=new Uint8Array(header+files.reduce((n,f)=>n+f.byteLength,0));
  const table=new DataView(data.buffer);
  table.setUint32(0,magic,true);
  let offset=header;
  files.forEach((file,i)=>{
    table.setUint32(4+i*4,file.byteLength,true);
    data.set(file,offset);
    offset+=file.byteLength;
  });
  return data;
}

export function mountWorld(wasm,data) {
  const table=new DataView(data);
  if(data.byteLength<header||table.getUint32(0,true)!==magic) throw Error('Invalid Pearl package');
  const lengths=destinations.map((_,i)=>table.getUint32(4+i*4,true));
  if(lengths.includes(0)||lengths.reduce((s,l)=>s+l,header)!==data.byteLength)
    throw Error('Incomplete Pearl package');
  wasm.FS.mkdirTree('assets/ambient');
  let offset=header;
  destinations.forEach((name,i)=>{
    wasm.FS.writeFile(name,new Uint8Array(data,offset,lengths[i]),{canOwn:true});
    offset+=lengths[i];
  });
  return wasm;
}
