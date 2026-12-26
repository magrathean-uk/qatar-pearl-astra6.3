import test from 'node:test';
import assert from 'node:assert/strict';
import {groundField} from '../fields.mjs';

test('ground light keeps decks and holes separate, blends small grades and preserves coverage',()=>{
  const pack=b=>[...groundField(new Uint8Array(b),2,2)];
  assert.deepEqual(pack([100,97,200,97,200,97,100,97]),[150,97]);
  assert.deepEqual(pack([10,50,200,97,200,97,10,50]),[200,97]);
  assert.deepEqual(pack([10,50,20,52,200,97,30,51]),[20,51]);
  assert.deepEqual(pack([200,0,30,96,40,97,10,98]),[27,97]);
  assert.deepEqual(pack([16,0,20,0,65,0,22,0]),[255,0]);
  assert.deepEqual(pack([16,0,20,0,65,0,22,1]),[22,1]);
});
