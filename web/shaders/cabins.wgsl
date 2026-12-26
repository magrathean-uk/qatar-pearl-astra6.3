// Near vehicle glass. The same metres and UV channels as VehiclesGlass.inl,
// TrafficGlass.metal.h and PassengerGlass.metal.h. A pane is a window into
// the cabin, even from a grazing angle. No extra draw call per vehicle.
struct Cabin {
    belt:f32, roof:f32, width:f32, screen:f32,
    header:f32, tail:f32, sill:f32, pillarB:f32,
    pillarC:f32, frontSeat:f32, backSeat:f32, bench:f32,
    head:f32, van:f32, film:f32, taper:f32,
}
const cabins=array(
    Cabin(1.010,1.408,.853,-1.080,  -.312,.480,1.392,.216,   .480,.300,.930,-9.,  1.130,0,.60,.21), // 0 sedan
    Cabin(1.310,1.880,.946,-.870,   -.250,2.150,2.420,.272,  1.204,.390,1.420,-9., 1.580,0,.50,.21), // 1 LC300
    Cabin(1.127,1.785,.977,-1.935,  -1.511,2.571,2.639,-.650, 2.330,-.860,.260,1.240, 1.540,1,.30,.09), // 2 shuttle van
    Cabin(1.020,1.463,.829,-.945,   -.252,1.260,1.911,.252,  1.008,.330,1.080,-9., 1.160,0,.62,.21), // 3 compact
    Cabin(1.239,1.845,.926,-.858,   -.234,2.158,2.496,.312,  1.456,.410,1.300,-9., 1.540,0,.42,.21), // 4 full-size SUV
    Cabin(.980,1.441,.783,-.917,    -.292,1.404,1.853,.195,  .975,.270,1.040,-9.,  1.140,0,.62,.21), // 5 hatch
    Cabin(1.220,1.780,.923,-1.274,  -.650,.286,.364,-.156,   .234,-.320,.130,-9.,  1.480,0,.55,.21), // 6 pickup
    Cabin(1.030,1.419,.853,-1.054,  -.270,.539,1.446,.245,   .539,.330,.980,-9.,  1.140,0,.56,.21), // 7 luxury
);
struct CabinRay { origin:vec3f,dir:vec3f,blur:f32 }
struct Layer { depth:f32, alpha:f32, light:f32 }

// The far window depends on where the viewing ray leaves the tapered
// greenhouse. The side and rear glass slopes differ for each body style.
fn exitCabin(r:CabinRay,c:Cabin)->vec3f {
    let a=r.origin;
    let d=r.dir;
    let h=a.y-c.belt;
    let side=max(c.width-c.taper*h+vec2f(-a.x,a.x),vec2f(.002)) /
             max(c.taper*d.y+vec2f(d.x,-d.x),vec2f(.0001));
    let slopes=vec2f(c.header-c.screen,c.sill-c.tail)/(c.roof-c.belt);
    let ends=max(vec2f(a.z-c.screen,c.sill-a.z)-slopes*h,vec2f(.002)) /
             max(slopes*d.y+vec2f(-d.z,d.z),vec2f(.0001));
    let top=max(c.roof+.03-a.y,.002)/max(d.y,.0001);
    let bottom=max(h+.62,.002)/max(-d.y,.0001);
    return a+d*min(6.,min(min(side.x,side.y),min(min(ends.x,ends.y),min(top,bottom))));
}
fn farGlass(w:vec3f,r:CabinRay,c:Cabin)->f32 {
    let h=w.y-c.belt;
    let y=saturate(h/(c.roof-c.belt));
    let side=c.width-c.taper*h-abs(w.x);
    let ends=min(w.z-mix(c.screen,c.header,y),mix(c.sill,c.tail,y)-w.z);
    var gap=min(min(w.z-c.header-.03,c.tail-w.z-.02),abs(w.z-c.pillarB)-.055);
    if(c.pillarC<c.tail-.03) {gap=min(gap,abs(w.z-c.pillarC)-.056);}
    if(c.van>.5){gap=min(gap,min(abs(w.z-.42),abs(w.z-1.40))-.065);}
    let rim=min(h-.01,c.roof-.01-w.y);
    let clear=min(rim,select(min(.08,c.width-abs(w.x)),gap,side<ends));
    let penumbra=r.blur+.016;
    let transmission=smoothstep(-penumbra,penumbra,clear);
    let sky=(.112+.128*smoothstep(-.16,.16,r.dir.y)+.048*y)*
            (.80+.20*smoothstep(0.,.16,rim));
    let tint=mix(1.,c.film+.25,smoothstep(c.pillarC-.2,c.pillarC+.2,w.z));
    return mix(select(.020+.024*y,.064,w.y>c.roof-.005),sky*tint,transmission);
}

// A rounded cushion or a natural ellipsoid. Filter at the angular size of
// one pixel. Keep coverage premultiplied so seat edges occlude the driver.
fn upholstery(l:Layer,r:CabinRay,centre:vec3f,size:vec3f,albedo:f32,pad:bool)->Layer {
    let o=(r.origin-centre)/size;
    let v=r.dir/size;
    let inv=1./max(.000001,dot(v,v));
    let t=max(-dot(o,v)*inv,0.);
    var q=o+t*v;
    let q2=q*q;
    let f=mix(dot(q,q),dot(q2,q2),select(0.,.88,pad));
    let s=min(.8,r.blur*select(2.,3.4,pad)/min(size.x,min(size.y,size.z)));
    let a=1.-smoothstep(1.-s,1.+s,f);
    let dt=sqrt(saturate(1.-f)*inv);
    q-=v*dt;
    let value=albedo*max(0.,.74+.42*q.y-.12*q.z+.15*abs(q.x));
    let front=select(0.,1.,t-dt<l.depth);
    return Layer(select(l.depth,min(t-dt,l.depth),a>0.),l.alpha+a*(1.-l.alpha),
                 l.light*(1.-a*front)+value*a*(1.-l.alpha*(1.-front)));
}
fn cabinSeats(r:CabinRay,w:vec3f,c:Cabin,occupied:bool)->Layer {
    var l=Layer(9.,0.,0.);
    let low=min(w.z,r.origin.z);
    let high=max(w.z,r.origin.z);
    let x=.43*c.width;
    var tilted=r;
    tilted.origin.z-=.15*(r.origin.y-c.head);
    tilted.dir.z-=.15*r.dir.y;
    for(var row=0;row<3;row++) {
        let z=select(c.frontSeat,select(c.backSeat,c.bench,row==2),row>0);
        if(z< -8. || z<low-.30 || z>high+.30) {continue;}
        if(row>0){
            l=upholstery(l,tilted,vec3f(0.,c.head-.39,z),vec3f(.86*c.width,.23,.12),.058,true);
        }
        for(var i=-1;i<=1;i+=2){
            if(row==0) {
                l=upholstery(l,tilted,vec3f(x*f32(i),c.head-.36,z),vec3f(.245,.23,.11),.062,true);
            }
            let p=vec3f(select(x,.52*c.width,row>0)*f32(i),c.head-select(0.,.035,row>0),z+.012);
            l=upholstery(l,tilted,p,vec3f(.133,.097,.073),.071,true);
        }
    }
    if(occupied && low<c.frontSeat+.1 && high>c.frontSeat-.49 && min(w.x,r.origin.x)<-.035){
        let driver=vec3f(-x,c.head+.037,c.frontSeat-.15);
        l=upholstery(l,r,driver,vec3f(.085,.111,.096),.026,false);
        l=upholstery(l,r,driver-vec3f(0,.103,0),vec3f(.060,.085,.062),.023,false);
        l=upholstery(l,r,driver+vec3f(0,-.33,.069),vec3f(.215,.206,.116),.034,false);
    }
    if(low<c.screen+.75){
        l=upholstery(l,r,vec3f(0.,c.belt-.035,c.screen+.30),vec3f(c.width*.98,.13,.30),.040,true);
        l=upholstery(l,r,vec3f(-x,c.belt+.045,c.screen+.42),vec3f(.22,.065,.11),.022,true);
    }
    if(low<c.header+.20){
        l=upholstery(l,r,vec3f(.02,c.roof-.075,c.header+.10),vec3f(.115,.034,.028),.012,true);
    }
    return l;
}
fn cabinGlass(local:vec3f,eye:vec3f,uv:vec2f,occupied:bool,n:vec3f,p:vec3f)->vec3f {
    let lc=uv.x<1039.;
    let channel=clamp(floor((uv.x-select(1040.,1024.,lc)+.002)*.5),0.,31.);
    let slot=u32(channel);
    let style=select(slot>>2u,1u,lc);
    let pane=slot&3u;
    let c=cabins[style];
    let footprint=2.*dot(p,scene.cam.forward.xyz)*scene.cam.up.w*scene.viewport.w;
    let detail=1.-smoothstep(.58,.96,max(length(p)/select(110.,60.,occupied),footprint*11.));
    let y=saturate((local.y-c.belt)/(c.roof-c.belt));
    let base=mix(vec3f(.011,.018,.024),vec3f(.043,.052,.062),y);
    if(detail<=0. || scene.mode.w==0.){return base;}
    let r=CabinRay(local,normalize(local-eye),clamp(footprint*.675,.0035,.06));
    let wall=exitCabin(r,c);
    let l=cabinSeats(r,wall,c,occupied);
    let distant=farGlass(wall,r,c);
    let lit=vec3f(1.,.975,.93)*l.light+vec3f(.86,.958,.971)*(distant*(1.-l.alpha));
    let q=vec2f(uv.x-select(1040.,1024.,lc)-2.*channel,uv.y);
    let edge=nearestBorder(q);
    var film=select(select(c.film,.86,pane==1),1.,pane==0);
    if(lc && pane!=0){film=mix(.83,.40,smoothstep(.18,1.3,local.z));}
    let transmission=(.70+.30*smoothstep(.01,.35,q.y))*(.49+.51*smoothstep(0.,.07,edge));
    let facing=smoothstep(.035,.61,-dot(n,normalize(p)));
    let shade=1.-.55*saturate(dot(n,scene.sun.xyz));
    let colour=vec3f(.006,.010,.015)+lit*(film*transmission*facing);
    return mix(base,shade*colour,detail);
}
