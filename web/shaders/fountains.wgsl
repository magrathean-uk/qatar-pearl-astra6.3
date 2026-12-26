// MedinaSpray.metal.h stores emission time and a five-bit source index
// on Paint vertices. Test the original station before applying a wave.
// An arbitrary painted object with large UVs must stay rigid.
fn wetStation(p:vec3f,clock:f32)->bool {
    if(clock<3298.) {
        if(p.y<.26 || p.y>3.7){return false;}
        if(p.z>175.) {
            return p.y<1.55 && ((p.x>97. && p.x<104. && p.z>180. && p.z<197.) ||
                               (p.x>137. && p.x<143. && p.z>187. && p.z<204.));
        }
        let island=p.xz-vec2f(141.06,69.14);
        let court=p.xz-vec2f(139.24,87.36);
        let axis=vec2f(.9862536,.165238);
        let z=dot(court,vec2f(-axis.y,axis.x));
        return dot(island,island)<25. || dot(court,court)<1.12*1.12 ||
               (abs(dot(court,axis))<1.5 && z>3. && z<16.);
    }
    if(clock<3300.) {
        let d=p.xz-vec2f(120.836,190.857);
        return p.y>= -.03 && p.y<=3.70 && dot(d,d)<=9.;
    }
    if(clock>=3304.) {
        // Four slide lips and two spill curtains above the Drive 23 pool.
        let d=p.xz-vec2f(1068.82,-28.99);
        if(p.y<.04 || p.y>3.26 || dot(d,d)>169.){return false;}
        let uv=mat2x2f(.745476,-.6665325,.6665325,.745476)*d;
        let u=uv.x;let v=uv.y;
        if((u>=.03 && u<=.41 && v>=2.071 && v<=2.33 && p.y<=1.86) ||
           (u>=4.60 && u<=5.8 && v>=.671 && v<=1.0)) {return true;}
        if(p.y<=.12 && ((u>= -.18 && u<=.62 && v>=1.85 && v<=2.55) ||
            (u>=4.42 && u<=5.98 && v>=.45 && v<=1.2))){return true;}
        if(v>=2. && v<=7.02 && min(abs(u+1.3),abs(u+.45))<=.12) {
            let surface=select(select(.4-.125*(v-5.8),.9-.35714*(v-4.4),v<5.8),
                select(1.6-.4375*(v-2.8),2.-.5*(v-2.),v<2.8),v<4.4);
            if(p.y>=surface-.05 && p.y<=surface+.1){return true;}
        }
        if((u>=9.6 && u<=10.45 && v>=5.9 && v<=6.7 && p.y>=.29 && p.y<=.78) ||
           (u>= -9.15 && u<= -8.45 && v>=6.85 && v<=7.85 && p.y>=.23 && p.y<=.65)) {return true;}
        if(p.y>.34){return false;}
        let lips=array(vec2f(-1.3,7.5),vec2f(-.45,7.5),vec2f(10.68,6.975),vec2f(-8.3765,8.247));
        for(var j=0;j<4;j++){let off=uv-lips[j];if(dot(off,off)<=.49){return true;}}
        return false;
    }
    if(p.x>700.) {
        let q=mat2x2f(.80447932,-.59398066,.59398066,.80447932)*(p.xz-vec2f(723.945,-215.842));
        let cell=vec2i(floor((q+15.)/7.5));
        if(any(cell<vec2i(0)) || any(cell>vec2i(3)) || ((cell.x+cell.y)&1)!=0){return false;}
        let d=q-(vec2f(cell)-1.5)*7.5;
        return p.y>=.68 && p.y<=2. && dot(d,d)<=.75*.75;
    }
    if(p.x> -1250.) {
        let q=mat2x2f(.403074,-.915168,.915168,.403074)*(p.xz-vec2f(-1243.70,-157.20));
        let x=abs(q.x+.154);
        let d=vec2f(x,q.y)-select(vec2f(.849,-1.17),vec2f(2.525,-1.38),x>1.69);
        return p.y>=.74 && p.y<=1.96 && dot(d,d)<=.16;
    }
    let q=mat2x2f(.98162455,.19082252,-.19082252,.98162455)*(p.xz-vec2f(-1317.5,-154.));
    let x=abs(q.x);let back=x>19.2;
    let d=vec2f(abs(x-select(14.4,24.,back))-2.1,select(abs(q.y-1.175)-2.025,abs(q.y+10.15)-2.35,back));
    return p.y>=.23 && p.y<=3.30 && dot(d,d)<=1.;
}
struct WaterVertex { offset:vec3f, tilt:vec3f, colour:vec3f }
fn waterMotion(uv:vec2f,world:vec3f,origin:vec3f,bearing:vec2f,n:vec3f,c:vec3f)->WaterVertex {
    let key=-uv.y-3300.;
    let weight=2.*fract(key);
    let clock=select(select(3296.,3298.,uv.x>=3298.),select(3300.,3304.,uv.x>=3304.),uv.x>=3300.);
    let elapsed=uv.x-clock;
    let limit=select(1.5,2.25,clock==3300.);
    var result=WaterVertex(vec3f(0.),vec3f(0.),c);
    if(weight>1. || uv.x>=3309. || (clock!=3304. && elapsed>limit) || !wetStation(world,clock)){return result;}
    let phase=dot(origin.xz,vec2f(.317,.453))+dot(bearing,vec2f(.783,.531))+f32(u32(key)%32u)*.618034;
    let t=16.*fract(scene.cam.eye.w/16.)-elapsed;
    let a=2.*PI*fract(3.375*t+phase);
    let b=2.*PI*fract(5.6875*t+.73*phase);
    let crest=.5+.5*cos(a);let little=.5+.5*cos(b);
    let shine=crest*crest*(.47+.31*little)+.22*little*little*little;
    let kind=u32(key)/32u;
    var tilt=0.;
    if(kind<=1u) {
        let envelope=smoothstep(0.,.16,weight)*(1.-smoothstep(.87,1.,weight));
        let fall=smoothstep(.42,.74,weight);
        result.offset=envelope*vec3f(.0013*sin(b),-.009*sin(a)*fall,.0015*sin(a));
        if(kind==0u){result.offset+=n*(.0014*envelope*(shine-.28));}
        tilt=.024*envelope;
        result.colour=mix(c*(.82-.13*fall+.12*little),vec3f(1.),(.60+.28*fall)*shine);
    } else if(kind==2u) {
        tilt=.028;
        result.colour=mix(c*.86,vec3f(.94,.97,1.),.51*shine);
    } else if(kind==5u) {
        tilt=.018;
        result.colour=mix(c*.88,vec3f(.91,.96,1.),.50*shine);
    } else {
        result.offset.y-=weight*(1.-crest);
        result.colour=mix(c*(.80+.14*little),vec3f(1.),.62*shine);
    }
    result.tilt=tilt*vec3f(little-.5,crest-.5,.5-little);
    return result;
}
