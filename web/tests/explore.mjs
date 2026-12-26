// Feed map pins as JSON lines to reuse the same built island. Each pin resets
// the driver and traffic, exactly as selecting a road and pressing P in play.
import {createInterface} from 'node:readline';
import {mkdirSync,writeFileSync} from 'node:fs';
import {buildWorld} from './world.mjs';
import {drive} from './drive.mjs';
const [dir='build/explore',seed='12345']=process.argv.slice(2);
mkdirSync(dir,{recursive:true});
const sim=await buildWorld(+seed);
for await(const pin of createInterface({input:process.stdin})) {
  const {id,x,z,yaw,seconds}=JSON.parse(pin);
  if(!Number.isInteger(id)||![x,z,yaw].every(Number.isFinite)) throw Error('Invalid pin');
  sim.action('!');
  sim.w._placeCar(x,z,yaw);
  const start=sim.tick(0);
  if(!start.pilot) sim.action('P');
  const {trace,turns,note}=drive(sim,seconds);
  const terminal=sim.tick(0).endOfRoad;
  writeFileSync(dir+'/'+id+'.csv',trace);
  writeFileSync(dir+'/'+id+'-paths.csv',turns);
  console.log(JSON.stringify({id,x,z,yaw,startX:start.x,startZ:start.z,startYaw:start.yaw,...note,terminal}));
}
