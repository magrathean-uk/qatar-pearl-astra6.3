import {strict as assert} from 'node:assert';
import test from 'node:test';
import {readFileSync} from 'node:fs';
import {buildChart} from '../chart.mjs';
import {streetsOf,nearRoad,face,gazetteer,locationOf,search,Trail,canReversePin} from '../src/atlas.js';

const chart=buildChart(readFileSync('assets/pearl.map','utf8'));
const roads=streetsOf(chart);
const catalog=gazetteer(roads,chart.places);

test('search the island offline by district, alias, Arabic numerals and landmark',()=>{
  assert.equal(roads.length,1866);
  assert.ok(catalog.filter(p=>locationOf(p,roads)).length>500);
  for(const s of ['Street 201','marina drive','شارع ٢٠١']){
    const result=search(catalog,s)[0];
    assert.equal(result.name,'Street 201');
    const street=locationOf(result,roads);
    assert.ok(canReversePin(street));
    assert.ok(!canReversePin({...street,one:true}));
  }
  assert.equal(search(catalog,'Qanat')[0].start.key,'1');
  assert.equal(search(catalog,'st regis')[0].name,'St. Regis');
  const tower=search(catalog,'Porto Arabia Tower 15')[0];
  const match=locationOf(tower,roads);
  assert.ok(!canReversePin(match));
  assert.equal(match.focusX,tower.x);
  assert.equal(match.focusZ,tower.z);
  assert.ok(Number.isFinite(match.x+match.z+match.yaw));
  assert.equal(match.title,'Porto Arabia Tower 15');
  assert.equal(search(catalog,'unknown street outside Qatar').length,0);
});
test('a one-way heading is fixed and a private ramp cannot swallow a pin',()=>{
  const rows=[{name:'Street',line:[0,0,0,20],one:true},{name:'Ramp',line:[4,0,4,20],restricted:true}];
  const {found,distance}=nearRoad(rows,4,5,0);
  assert.equal(distance,4);
  assert.equal(found.title,'Street');
  assert.equal(found.tag,'South · One way');
  rows[0].one=false;
  const start=nearRoad(rows,4,5,0).found;
  assert.equal(start.tag,'North');
  assert.equal(face(start,start.yaw+Math.PI).tag,'South');
});
test('the driven trace is distance sampled and never connects across resets',()=>{
  const trail=new Trail();
  for(let i=0;i<41;i++)trail.sample({x:10,z:i*.1,distance:i*.1});
  assert.equal(trail.points.length,3);
  trail.sample({x:1010,z:0,distance:0});
  assert.equal(trail.points.length,1);
});
