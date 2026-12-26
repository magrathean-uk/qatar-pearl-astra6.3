// World-space surfaces from ParkApron.metal.h and VergeWater.metal.h.
// The intersection belongs to way 771916794. Keep the station independent
// of the camera and road UVs, even as the mesh changes under the driver.
struct Finish { colour:vec3f, n:vec3f, rough:f32 }
fn boxFilter(x:f32,a:f32,b:f32,w:f32)->f32 {
    let h=.5*max(.0001,w);
    return saturate((min(x+h,b)-max(x-h,a))/(2.*h));
}
// Integral of a joint, converging to the true duty cycle when subpixel.
fn jointLine(x:f32,period:f32,width:f32,span:f32)->f32 {
    let d=abs(x-floor(x+.5))*period;
    let v=boxFilter(d,-.5*width,.5*width,span);
    return mix(v,width/period,smoothstep(.25,.60,span/period));
}
fn smoothJoin(a:f32,b:f32,run:f32)->f32 {
    let h=max(0.,run-abs(a-b));
    return max(a,b)+(.25/run)*h*h;
}
fn brickSeed(v:vec2f,k:u32)->f32 {
    let id=vec2u(vec2i(v));
    var h=(id.x*0x8da6b343u)^(id.y*0xd8163841u)^(k*0xcb1ab31fu);
    h^=h>>13u;h*=0x5bd1e995u;h^=h>>15u;
    return f32(h&0xffffffu)/16777216.;
}
fn scupper(q:vec2f,d:f32,road:bool,variation:f32)->vec2f {
    let u=q.x; let s=q.y;
    if(u<=1.85 || u>=7.75 || s<=-10.9 || s>=9.65){return vec2f(0);}
    let ends=smoothstep(-10.9,-9.68,s)*(1.-smoothstep(7.94,9.65,s))
        *(1.-smoothstep(select(4.83,6.30,s>0.),select(5.56,7.75,s>0.),u));
    if(!road){return vec2f(ends*(1.-smoothstep(.42,select(1.68,2.42,s>0.),abs(d)+variation)),0.);}
    if(d<-.065){return vec2f(0);}
    if(s>0.){return vec2f(ends*(1.-smoothstep(.11,.52,d+variation)),0.);}
    let lobes=1.-smoothstep(0.,1.52,min(abs(s+5.32),abs(s+8.17)));
    let ribbon=.095+.107*lobes+.072*smoothstep(3.45,4.24,u)-d;
    let apron=.42+.59*lobes-d;
    let t=s+2.16;
    let left=3.68+.365*t+.082*t*t;
    let right=5.25-.173*t*t;
    let wedge=min(min(u-left,right-u),-.94-s-.49*(u-4.62)*(u-4.62));
    let edge=max(ribbon,wedge)+variation;
    let fringe=max(apron,wedge+.45)+1.45*variation;
    return ends*vec2f(1.-smoothstep(-.05,.26,-fringe),smoothstep(-.052,.067,edge));
}
fn parkMouth(w:vec3f,m:u32,finish:Finish,along:f32,deltaX:vec3f,deltaY:vec3f,dist:f32)->Finish {
    var f=finish;
    let axes=mat2x2f(.9738471,.2272042,.2272042,-.9738471);
    let q=axes*(w.xz+vec2f(383.49,773.20));
    let u=q.x; let s=q.y;
    let span=abs(axes*deltaX.xz)+abs(axes*deltaY.xz);
    let d=select(smoothJoin(3.10-u,max(s+2.91+.089*u,-9.55-.035*u-s),1.95),
                 smoothJoin(3.10+.042*s-u,2.91-.089*u-s,2.06),s>0.);
    let dust=noise(q*1.3);
    let pores=mix(noise(q*18.),.5,smoothstep(.025,.073,length(span)));
    let floorRoad=m==Asphalt && abs(w.y)<.001 && f.n.y>.98;
    if(floorRoad && abs(s+.089*u)<3.35 && d>=-.05 && u>=3.32 && u<=11.44) {
        let brick=boxFilter(u,3.86,10.90,span.x);
        let border=boxFilter(u,3.62,3.86,span.x)+boxFilter(u,10.9,11.14,span.x);
        let cover=saturate(brick+border)*(1.-smoothstep(110.,150.,dist));
        let row=(u-3.86)/.1;
        let col=s/.2+.5*floor(row);
        let id=floor(vec2f(row,col));
        let h=brickSeed(id,1u);
        var terracotta=select(vec3f(.30,.195,.17),vec3f(.35,.255,.225),h>=.82);
        if(h<.38){terracotta=select(vec3f(.33,.19,.145),vec3f(.25,.215,.20),h<.12);}
        let detail=1.-smoothstep(.30,.70,max(span.x/.10,span.y/.20));
        var rose=mix(vec3f(.3108,.2069,.1770),terracotta*(.90+.20*brickSeed(id,2u)),detail);
        rose=mix(rose,vec3f(.47,.40,.34),.28*smoothstep(.3,.8,dust))*(.93+.14*pores);
        let joint=1.-(1.-jointLine(row,.10,.006,span.x))*(1.-jointLine(col,.2,.006,span.y));
        rose=mix(rose,vec3f(.11,.095,.085),.80*joint);
        let stone=vec3f(.33,.32,.30)*(.92+.16*pores)*(1.-.7*jointLine(s/.50,.50,.006,span.y));
        let bevel=fract(vec2f(row,col));
        let chamfer=(1.-smoothstep(vec2f(.003),vec2f(.011),min(bevel,1.-bevel)*vec2f(.1,.2)));
        let tilt=axes*(sign(bevel-.5)*.30*chamfer)*detail*brick;
        f.colour=mix(f.colour,mix(rose,stone,border/max(.0001,brick+border))*1.23,cover);
        f.rough=mix(f.rough,mix(.72+.14*joint,.80,border),cover);
        f.n=normalize(mix(f.n,vec3f(tilt.x,1.,tilt.y),cover));
    }
    let road=floorRoad || (m==Concrete && abs(w.y-.005)<.001 && f.n.y>.98);
    let grass=m==Grass && w.y>.11 && w.y<.16 && f.n.y>.85;
    let stone=m==Stone && w.y>=-.001 && w.y<=.125;
    if(night() || dist>=54. || !(road||grass||stone)){return f;}
    let mottle=noise(q*6.14);
    let wet=scupper(q,d,road,.26*(mottle-.5)+.094*(pores-.5))*(1.-smoothstep(35.,54.,dist));
    if(wet.x<=0.){return f;}
    if(grass){f.colour*=1.-.19*wet.x;}
    else if(stone){
        f.colour*=1.-wet.x*mix(.44,.21,smoothstep(.018,.125,w.y));
        f.rough=mix(f.rough,.38,wet.x);
        if(abs(f.n.y)<.5) {
            let lip=1.-smoothstep(.098,.112,w.y);
            let seam=1.-smoothstep(.04,.32,abs(along-floor(along+.5)));
            let detail=1.-smoothstep(.006,.030,length(span));
            let comb=.5+.5*cos(along*47.+2.1*sin(along*9.3)+3.*(mottle-.5));
            let reach=.022+.05*(.5+.5*sin(along*5.1+1.3))+.04*seam+.02*(pores-.5);
            let run=mix(.4,1.-smoothstep(.55*reach,reach,.112-w.y),detail);
            let streak=min(.7,wet.x*lip*mix(.375,comb*comb,detail)*run*(.45+.55*seam)*1.6);
            f.colour*=mix(vec3f(1),vec3f(.86,.8,.62),wet.x*lip*(.78+.22*mottle));
            f.colour*=mix(vec3f(1),vec3f(.34,.4,.29),streak);
        }
    } else {
        f.colour*=1.-.25*wet.x-.16*wet.y;
        f.rough=mix(mix(f.rough,.56,wet.x),.145,wet.y);
        f.n=normalize(mix(f.n,vec3f(0,1,0),.94*wet.y));
    }
    return f;
}

// The film of aggregate only belongs to the dry carriageway. Alhambra
// fans, hotel paving and town-centre inlays can all use the Asphalt ID.
fn dryRoad(uv:vec2f,p:vec3f,tint:vec3f,initial:Finish,dx:vec2f,dy:vec2f)->Finish {
    if(night() || scene.mode.w<.5 || initial.n.y<.9 || dot(p,p)>=196.){return initial;}
    let world=p.xz+scene.cam.eye.xz;
    if(any(abs(4.*uv-world)>vec2f(.004)) || dot(initial.n,p)>=0.){return initial;}
    let pigment=linearColour(tint);
    if(pigment.r<=.94*pigment.g || pigment.r>=pigment.g || pigment.b<=pigment.g || pigment.b>=1.11*pigment.g){return initial;}
    let span=sqrt(dot(dx,dx)+dot(dy,dy));
    let size=sqrt(abs(dx.x*dy.y-dx.y*dy.x));
    let weight=(1.-smoothstep(.007,.019,size))*(1.-smoothstep(.024,.068,span))*(1.-smoothstep(7.,14.,length(p)));
    if(weight<=0.){return initial;}
    let a=vec2f(2.13,3.07);let b=vec2f(3.51,-1.83);
    let phase=vec2f(dot(a,world),dot(b,world));
    let du=vec2f(1,0)+.036*cos(phase.x)*a;
    let dv=vec2f(0,1)+.036*cos(phase.y)*b;
    let reduced=scene.cam.eye.xz-round(scene.cam.eye.xz/1.25)*1.25;
    let tc=(p.xz+reduced+.036*sin(phase))/1.25;
    let chip=textureSampleGrad(aggregate,tileSampler,tc,
        vec2f(dot(du,dx),dot(dv,dx))/1.25,vec2f(dot(du,dy),dot(dv,dy))/1.25);
    let slope=((chip.r-.5)*du+(chip.g-.5)*dv)*(.44*weight);
    let tone=.215*(chip.b-.228)+.29*(chip.a-.438);
    let change=.08*(.438-chip.a)+.003-.083*smoothstep(.82,.98,chip.a);
    return Finish(initial.colour*sqrt(1.+weight*tone),
        normalize(initial.n+vec3f(slope.x,0,slope.y)),max(.641,initial.rough+weight*change));
}

// Thermoplastic. The Jacobian removes perspective before classifying rim
// width, so draped strips keep the same weathering on either side of a hill.
fn markLoss(tint:vec3f,up:f32,p:vec2f,u:f32,x:vec2f,y:vec2f,du:vec2f)->f32 {
    if(night() || up<.9){return 0.;}
    let paint=linearColour(tint);
    let low=min(min(paint.r,paint.g),paint.b);
    let high=max(max(paint.r,paint.g),paint.b);
    let weight=smoothstep(.55,.72,low)*(1.-smoothstep(.08,.14,high-low))*(1.-.48*smoothstep(.86,.97,low));
    if(weight<=0.){return 0.;}
    let det=x.x*y.y-x.y*y.x;
    let g=vec2f(du.x*y.y-du.y*x.y,du.y*x.x-du.x*y.x);
    let grad=dot(g,g)/max(1.e-20,det*det);
    let ribbon=smoothstep(9.,25.,grad);
    let fw=max(length(x),length(y));
    let stain=noise(p*.44);
    let mottle=noise(p*3.39);
    let age=weight*mix(.57,mix(.39,1.,smoothstep(48.,65.,grad)),ribbon)*
        (1.+.95*(stain-.5)*(1.-smoothstep(.8,2.4,fw))+.94*(mottle-.5)*(1.-smoothstep(.14,.48,fw)));
    let margin=1.-smoothstep(0.,.18,min(u,1.-u));
    let edge=ribbon*mix(margin,.18,smoothstep(.055,.32,abs(du.x)+abs(du.y)));
    let pits=1.-smoothstep(.009,.038,fw);
    let chips=1.-smoothstep(.023,.096,fw);
    let detail=.5-noise(p*12.)+.56*(.5-noise(p*21.))+
        pits*(.65*(.5-noise(p*92.))+.27*(.5-noise(p*72.)));
    let broken=smoothstep(-.04,.20,detail+.17*edge);
    let exposed=mix(.31+.37*edge,broken,chips);
    let dust=(.5-noise(p*127.))*(1.-smoothstep(.003,.015,fw));
    return clamp(age*(.19+.67*exposed+.19*dust),0.,.88);
}

// Filter the repeating studs and slots across the full pixel footprint.
fn ironIntegral(t:f32,duty:f32)->f32 {return floor(t)*duty+min(fract(t),duty);}
fn ironPulse(t:f32,period:f32,width:f32,fw:f32)->f32 {
    let duty=width/period;
    let f=max(fw,.0015)/period;
    let c=t/period+.5*duty;
    let filtered=(ironIntegral(c+.5*f,duty)-ironIntegral(c-.5*f,duty))/f;
    return mix(filtered,duty,smoothstep(.8*period,2.2*period,fw));
}
fn ironIn(d:f32,w:f32)->f32 {return 1.-smoothstep(-w,w,d);}
// RoadIron.metal.h. The four channels are height, pigment, recess, wear.
fn casting(q:vec2f,kind:i32,fw:f32)->vec4f {
    let w=max(.75*fw,.0015);
    let x=abs(q.x);let y=abs(q.y);
    let fine=1.-smoothstep(.006,.0165,fw);
    let mid=1.-smoothstep(.018,.0495,fw);
    if(kind==1) {
        let d=max(x-.21,y-.45);
        let groove=ironIn(abs(d+.036)-.003,w)*fine;
        let inner=ironIn(d+.043,w);
        let span=(1.-ironIn(x-.037,w))*ironIn(x-.158,w)*(1.-ironIn(y-.036,w))*inner;
        let slot=span*ironPulse(q.y+.031,.062,.026,fw);
        let rib=(1.-span)*inner;
        return vec4f(-.028*slot-.004*groove+.002*rib*mid,
          mix(1.08,1.,inner)*(1.-.64*slot)*(1.-.36*groove)*(1.+.07*rib*mid),
          max(slot*.85,groove),(1.-inner)*.6+rib*.8*mid);
    }
    if(kind==2) {
        let r=length(q);
        let lid=ironIn(r-.279,w);
        let groove=ironIn(abs(r-.283)-.0035,w)*fine;
        let arms=ironIn(min(x,y)-.011,w)*ironIn(r-.262,w);
        let ring=ironIn(abs(r-.15)-.007,w);
        let stud=ironPulse((q.x+q.y)*.70711,.045,.022,fw)*ironPulse((q.x-q.y)*.70711,.045,.022,fw)
            *lid*(1.-max(arms,ring));
        let key=ironIn(max(abs(x-.2)-.025,y-.008),w)*fine;
        let rib=max(arms,ring)*lid;
        return vec4f(-.005*groove-.012*key+(.0025*rib+.0014*stud)*mid,
          (1.+.06*(1.-lid))*(1.-.34*groove)*(1.-.5*key)*(1.+.08*rib*mid+.05*stud),
          max(groove,key),max(rib*mid,stud*.7)+(1.-lid)*.4);
    }
    let d=max(x,y)-.30;
    let lid=ironIn(d+.03,w);
    let groove=ironIn(abs(d+.033)-.0028,w)*fine;
    let row=floor(q.y/.032+.5);
    let eye=ironIn(max(x-.02,abs(y-.225)-.007),w)*fine;
    let bar=ironPulse(q.y,.032,.012,fw)*ironPulse(q.x+.055*fract(row*.5),.11,.085,fw)
        *ironIn(d+.045,w)*(1.-eye);
    return vec4f(-.004*groove-.01*eye+.0016*bar*mid,
          (1.+.05*(1.-lid))*(1.-.3*groove)*(1.-.45*eye)*(1.+.06*bar),
          max(groove,eye)+.25*(1.-bar)*mid,bar*.8+(1.-lid)*.5);
}
fn roadIron(uv:vec2f,kind:i32,tint:vec3f,n:vec3f,p:vec3f,dx:vec2f,dy:vec2f,wx:vec3f,wy:vec3f)->Finish {
    let q=uv-vec2f(6144.,-6144.-8.*f32(kind));
    let span=abs(dx)+abs(dy);
    let fw=max(.00001,max(span.x,span.y));
    let relief=casting(q,kind,fw);
    let patina=vec3f(.0152,.0146,.0141);
    let worn=vec3f(.032,.0315,.031);
    let mottle=noise(q*6.3+vec2f(f32(kind))*.37+(p.xz+scene.cam.eye.xz)*.011)-.5;
    let strength=select(select(1.35,1.1,kind==2),1.,kind==1);
    let reference=select(select(.2346,.0243,kind==2),.0100,kind==1);
    let lift=strength*clamp(luma(linearColour(tint))/reference,.75,1.3);
    let dust=select(select(.30,.10,kind==2),.25,kind==1)*saturate(relief.z)*saturate(.55+mottle);
    let metal=mix(patina,worn,saturate(relief.w)*saturate(.45+mottle*1.2))*lift;
    let c=relief.y*mix(metal,vec3f(.15,.132,.11)*select(.26,.42,kind==3),dust);
    var normal=n;
    if(length(p)<32. && fw<.14) {
        let hx=casting(q+dx,kind,fw).x-relief.x;
        let hy=casting(q+dy,kind,fw).x-relief.x;
        let a=cross(wy,n);let b=cross(n,wx);
        let det=dot(wx,a);
        if(abs(det)>1.e-14) {
            let weight=.7*(1.-smoothstep(9.,32.,length(p)));
            normal=normalize(n-weight*(hx*a+hy*b)/det);
            if(dot(normal,n)<.6){normal=normalize(normal+n);}
        }
    }
    return Finish(encodeColour(c),normal,1.);
}
