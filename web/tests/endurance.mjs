// Replicate tools/measure/endurance.sh on the actual browser binary. No
// drawing. Each step includes the interactive controls, sound and collisions.
import {drive} from './drive.mjs';
import {buildWorld} from './world.mjs';
import {mkdirSync,writeFileSync} from 'node:fs';
const [seed='12345',duration='1660',keys='0123456789VGEFK',dir='build/browser-drives']=process.argv.slice(2);
if(!/^[0-9VGEFK]+$/.test(keys)||!Number.isInteger(+duration)||!(+duration>0)) throw Error('Invalid drive');
mkdirSync(dir,{recursive:true});
const sim=await buildWorld(+seed);
const header='seed density key seconds metres end_kmh impacts off_road_s longest_stop_s stop_ended_at_s contacts';
const rows=[header];
for(const key of keys) {
  sim.action('!');
  sim.action(key);
  if(!sim.tick(0).pilot)sim.action('P');
  const {trace,turns,note:a}=drive(sim,+duration);
  writeFileSync(dir+'/'+key+'-1-'+seed+'.csv',trace);
  writeFileSync(dir+'/'+key+'-paths-'+seed+'.csv',turns);
  const row=[seed,1,key,duration,a.metres.toFixed(1),a.kmh.toFixed(1),a.hits,(a.offTicks/120).toFixed(3),
    a.stop.toFixed(1),a.ended.toFixed(1),a.contacts].join(' ');
  console.log(row);rows.push(row);
  writeFileSync(dir+'/summary-'+seed+'.txt',rows.join('\n')+'\n');
}
