const clamp=v=>Math.min(1,Math.max(-1,v));
const axis=(v,dead)=>Math.abs(v)<=dead?0:Math.sign(v)*clamp((Math.abs(v)-dead)/(1-dead));
const driving=['KeyW','KeyS','KeyA','KeyD','ArrowLeft','ArrowRight','ArrowUp','ArrowDown','Space','KeyR'];

export class Controls {
  constructor(canvas,hooks) {
    this.canvas=canvas;
    this.hooks=hooks;
    this.keys=new Set();
    this.touch=new Map();
    this.clear();
    addEventListener('keydown',this.keyDown);
    addEventListener('keyup',this.keyUp);
    addEventListener('blur',this.clear);
    canvas.addEventListener('pointerdown',this.down);
    canvas.addEventListener('pointerup',this.up);
    canvas.addEventListener('pointermove',this.move);
    canvas.addEventListener('pointercancel',this.up);
    canvas.addEventListener('contextmenu',this.centre);
    canvas.addEventListener('wheel',this.wheel,{passive:false});
    this.pedals=[...document.querySelectorAll('[data-hold]')];
    for(const button of this.pedals){
      button.onpointerdown=e=>{
        if(!hooks.active()) return;
        e.preventDefault();
        button.setPointerCapture(e.pointerId);
        this.touch.set(e.pointerId,button.dataset.hold);
        button.classList.add('pressed');
        hooks.takeOver();
        hooks.changed();
      };
      button.onlostpointercapture=button.onpointerup=button.onpointercancel=e=>{
        this.touch.delete(e.pointerId);
        button.classList.remove('pressed');
        hooks.changed();
      };
    }
  }
  detach() {
    removeEventListener('keydown',this.keyDown);
    removeEventListener('keyup',this.keyUp);
    removeEventListener('blur',this.clear);
  }
  clear=()=>{
    this.keys.clear();
    this.touch.clear();
    this.pointer=null;
    this.hooks.flight()?.clear();
    this.dx=this.dy=0;
    this.pedals?.forEach(b=>b.classList.remove('pressed'));
  };
  keyDown=e=>{
    if((e.metaKey||e.ctrlKey) && e.code!=='Slash' || e.altKey) return;
    const active=this.hooks.active();
    if(e.target.matches('input,select') && e.code!=='Escape') return;
    if(active && this.hooks.flight()) {
      if(driving.includes(e.code)||['KeyF','ShiftLeft','ShiftRight','Minus','Equal'].includes(e.code)) {
        if(e.code==='Space' && !e.repeat)this.hooks.orbit();
        else this.hooks.flight().keys.add(e.code);
        e.preventDefault();return;
      }
      if(!e.repeat && this.hooks.shortcut(e)) e.preventDefault();
      return;
    }
    if(active && (driving.includes(e.code)||e.code==='KeyX'||['ShiftLeft','ShiftRight','KeyF'].includes(e.code)&&this.hooks.drone())) {
      e.preventDefault();
      if(!e.repeat) {
        this.keys.add(e.code);
        if(e.code!=='KeyX' && !this.hooks.drone()) this.hooks.takeOver();
        this.hooks.changed();
      }
      return;
    }
    if(!e.repeat && this.hooks.shortcut(e)) e.preventDefault();
  };
  keyUp=e=>{
    this.hooks.flight()?.keys.delete(e.code);
    if(this.keys.delete(e.code)) this.hooks.changed();
  };
  wheel=e=>{
    if(!this.hooks.active() || !this.hooks.flight())return;
    e.preventDefault();
    const amount=e.deltaMode===1?e.deltaY*18:e.deltaY;
    this.hooks.flight().zoom(Math.exp(clamp(amount*.00168)));
  };
  down=e=>{
    if(this.hooks.active() && this.hooks.flight())return this.hooks.flight().pointer(e,this.canvas);
    if(!this.hooks.active() || e.button!==0 || this.pointer) return;
    this.canvas.setPointerCapture(e.pointerId);
    this.pointer={id:e.pointerId,x:e.clientX,y:e.clientY};
  };
  up=e=>{
    if(this.hooks.active() && this.hooks.flight())return this.hooks.flight().pointer(e,this.canvas);
    if(this.pointer?.id===e.pointerId) this.pointer=null;
  };
  move=e=>{
    if(this.hooks.active() && this.hooks.flight())return this.hooks.flight().pointer(e,this.canvas);
    if(this.pointer?.id!==e.pointerId) return;
    this.dx+=e.clientX-this.pointer.x;this.dy+=e.clientY-this.pointer.y;
    this.pointer.x=e.clientX;this.pointer.y=e.clientY;
  };
  centre=e=>{
    e.preventDefault();
    if(this.hooks.active() && !this.hooks.flight()) this.hooks.centre();
  };
  sample() {
    const keys=this.keys;
    const h=k=>keys.has(k)||[...this.touch.values()].includes(k);
    let gas=+(h('KeyW')||h('ArrowUp'));
    let brake=+(h('KeyS')||h('ArrowDown'));
    let turn=+(h('KeyD')||h('ArrowRight'))-+(h('KeyA')||h('ArrowLeft'));
    let hand=h('Space'),reverse=h('KeyR'),behind=h('KeyX'),pad=0,x=0,y=0;
    const gamepad=[...navigator.getGamepads?.()||[]].find(p=>p?.mapping==='standard');
    if(gamepad) {
      const {axes,buttons}=gamepad;
      if(turn===0) turn=axis(axes[0],.12);
      gas=Math.max(gas,axis(buttons[7].value,.06));
      pad=axis(buttons[6].value,.06);
      hand ||=buttons[0].pressed;
      reverse ||=buttons[1].pressed;
      behind ||=buttons[11]?.pressed;
      const len=Math.hypot(axes[2],axes[3])||1,f=axis(len,.18)/len;
      x=axes[2]*f;y=-axes[3]*f;
      const changed=buttons.map((b,i)=>b.pressed && !this.last?.[i]);
      this.last=buttons.map(b=>b.pressed);
      if(changed[9]) this.hooks.pause();
      else if(changed[3]) this.hooks.camera();
      else if(changed[4] || changed[5]) this.hooks.district(changed[4]?-1:1);
    } else this.last=null;
    const input={gas,brake,turn,hand:+hand,reverse:+reverse,behind:+behind,pad,x,y,dx:this.dx,dy:this.dy,
      fast:+(h('ShiftLeft')||h('ShiftRight')),lift:+h('KeyR')-+h('KeyF')};
    this.dx=this.dy=0;
    return input;
  }
}
