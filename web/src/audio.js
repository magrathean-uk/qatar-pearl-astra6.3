// Feed Web Audio from the same stereo sound model as native playback. A
// short scheduling buffer keeps the engine running between animation frames.
export class DrivingAudio {
  constructor(send) {this.send=send;this.epoch=0;this.volume=.67;}
  unlock() {
    if(!globalThis.AudioContext) return;
    if(!this.context) {
      this.context=new AudioContext({latencyHint:'interactive',sampleRate:48000});
      this.output=this.context.createGain();
      this.output.gain.value=0;
      this.output.connect(this.context.destination);
      this.capture=this.context.createMediaStreamDestination();
      this.output.connect(this.capture);
      this.until=this.context.currentTime;
    }
    if(this.context.state==='suspended') this.context.resume().catch(()=>{});
  }
  set(playing,volume=this.volume) {
    this.volume=volume;
    if(!this.context) return;
    const t=this.context.currentTime;
    this.output.gain.setTargetAtTime(playing?volume:0,t,.018);
    const active=playing && volume>0;
    if(this.active===active) return;
    this.active=active;
    clearInterval(this.interval);
    this.epoch++;
    this.pending=0;
    if(active) {
      this.schedule();
      this.interval=setInterval(()=>this.schedule(),32);
    }
  }
  schedule() {
    if(this.context.state!=='running') return;
    const end=this.context.currentTime+.17;
    while(Math.max(this.until,this.context.currentTime)+this.pending*4096/48000<end && this.pending<4) {
      this.pending++;
      this.send({type:'audio',n:4096,id:this.epoch});
    }
  }
  receive(pcm,id) {
    if(!this.active || id!==this.epoch) return;
    this.pending--;
    const n=pcm.length/2,ctx=this.context;
    const source=ctx.createBufferSource();
    const buffer=ctx.createBuffer(2,n,48000);
    buffer.copyToChannel(pcm.subarray(0,n),0);
    buffer.copyToChannel(pcm.subarray(n),1);
    source.buffer=buffer;
    source.connect(this.output);
    const start=Math.max(this.until,ctx.currentTime+.008);
    source.start(start);
    this.until=start+n/48000;
  }
}
