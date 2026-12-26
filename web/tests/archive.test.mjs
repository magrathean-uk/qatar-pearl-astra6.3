import test from 'node:test';
import assert from 'node:assert/strict';
import {mountWorld,packWorld} from '../src/archive.js';

test('world archive preserves the binary slices across mixed file sizes',()=>{
  const files=[new Uint8Array([8,0,82]),new Uint8Array([111]),new Uint8Array([0,255,128,1])];
  const bytes=packWorld(files), writes=[];
  const wasm={FS:{mkdirTree(){},writeFile:(name,data)=>writes.push([name,data])}};
  assert.equal(mountWorld(wasm,bytes.buffer),wasm);
  assert.deepEqual(writes.map(w=>w[1]),files);
  assert.equal(writes[2][0],'assets/ambient/recess.pao');
  for(const end of [1,16,bytes.length-1])
    assert.throws(()=>mountWorld(wasm,bytes.buffer.slice(0,end)),/Pearl package/);
  bytes[0]=0;
  assert.throws(()=>mountWorld(wasm,bytes.buffer),/Pearl package/);
  assert.equal(writes.length,3);
});
