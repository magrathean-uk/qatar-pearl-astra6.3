import test from 'node:test';
import assert from 'node:assert/strict';
import {aerialCamera,destination,districts,Flight} from '../src/island.js';
import {starts} from '../src/locations.js';

const near=(actual,expected)=>assert.ok(Math.abs(actual-expected)<1e-6,actual+' vs '+expected);

test('the full island, named places and map pins share a consistent focus plane',()=>{
  assert.equal(districts.length,17);
  assert.equal(new Set(districts.map(d=>d.art)).size,districts.length);
  for(const start of starts) assert.equal(destination(start).street,start);
  const pin={i:-1,title:'Island map',x:-320,z:-199,focusX:-324,focusZ:-180};
  const spot=destination(pin);
  assert.equal(spot.focus.x,pin.focusX);
  assert.equal(spot.focus.z,pin.focusZ);
  for(const place of [...districts,spot]) {
    for(const [w,h] of [[1600,900],[390,844]]) {
      const flight=new Flight(place);
      const eye=aerialCamera(place.focus,w/h);
      assert.ok(eye.every(Number.isFinite) && eye[1]>0 && eye[4]<0);
      flight.focus(w/2,h/2,w,h);
      near(flight.goal.x,place.focus.x);
      near(flight.goal.z,place.focus.z);
      assert.ok(flight.goal.r<place.focus.r);
      assert.deepEqual(flight.at,place.focus);
    }
  }
});

test('fly from Gewan to the outer islands and allow manual control mid-flight',()=>{
  const flight=new Flight(districts[7]);
  const target=districts[11];
  flight.travel(target);
  for(let i=1;i<=80;i++)flight.frame(50*i,16/9);
  assert.equal(flight.motion,null);
  for(const k in target.focus)near(flight.at[k],target.focus[k]);
  flight.travel(districts[0]);
  flight.frame(4100,1);
  flight.frame(4350,1);
  const current={...flight.at};
  flight.turning=true;
  flight.zoom(.66);
  assert.ok(!flight.turning && !flight.motion);
  near(flight.goal.x,current.x);
  near(flight.goal.r,current.r*.66);
  flight.pan(100000,100000);
  flight.orient(20,100000);
  flight.zoom(.0000001);
  assert.ok(flight.goal.x<=3550 && flight.goal.z>=-1640);
  assert.equal(flight.goal.r,9);
  assert.ok(flight.goal.tilt<Math.PI/2);
});

test('touch pinch zooms, cancellation clears pointers and a pause cannot cause a jump',()=>{
  const flight=new Flight(districts[1]);
  const canvas={clientWidth:720,clientHeight:405,setPointerCapture(){}};
  const send=(type,pointerId,clientX)=>flight.pointer({type,pointerId,clientX,clientY:160},canvas);
  send('pointerdown',1,300);
  send('pointerdown',2,400);
  send('pointermove',2,500);
  near(flight.goal.r,flight.at.r/2);
  send('pointercancel',1,300);
  send('pointercancel',2,500);
  assert.equal(flight.pointers.size,0);
  flight.keys.add('KeyW');
  flight.frame(1,1);
  flight.clear();
  const before=flight.frame(60001,1);
  assert.deepEqual(before,aerialCamera(districts[1].focus,1));
  assert.equal(flight.keys.size,0);
});
