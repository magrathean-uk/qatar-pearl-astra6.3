import {readFileSync} from 'node:fs';
import {Simulation,stages} from '../src/simulation.js';
import Pearl from '../engine/pearl.mjs';
import {engineInputs,mountWorld,packWorld} from '../src/archive.js';

export async function buildWorld(seed=0,upload) {
  const data=packWorld(engineInputs.map(name=>readFileSync(new URL('../../'+name,import.meta.url))));
  const wasm=mountWorld(await Pearl(),data.buffer);
  const sim=new Simulation(wasm,seed);
  for(const i of stages.keys()) {
    if(upload) upload(sim.build(i));
    else sim.w._buildLayer(i);
  }
  sim.w._releaseUpload();
  return sim;
}
