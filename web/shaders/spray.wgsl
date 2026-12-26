// Drive 01, Q_0869–0878. Measured turf positions and throws from
// LawnSpray.metal.h, including the slope under E. Each head draws one
// screen rectangle bounded by its swept volume. The opaque depth buffer
// clips the arcs against the kerb, trees, passing vehicles and the bonnet.
@group(2) @binding(0) var opaqueDepth:texture_depth_2d;
@group(2) @binding(1) var opaqueMaterial:texture_2d<f32>;
struct Site { tip:vec3f, phase:f32, spread:f32, flow:f32, north:f32, south:f32 }
const tips=array(
    Site(vec3f(-381.20,.170,-765.28),.4,.061,1.,-1.14,.95),
    Site(vec3f(-377.24,.172,-780.12),2.1,.096,.86,-1.51,1.25),
    Site(vec3f(-378.20,.172,-776.80),4.6,.110,1.,-2.15,.58),
    Site(vec3f(-376.84,.173,-774.48),1.35,.086,.65,-1.68,.41),
    Site(vec3f(-375.12,.167,-775.96),5.3,.079,.53,-1.69,.78));
struct Jet { delta:vec2f, level:f32, slope:f32, seconds:f32 }
const throws=array(
    Jet(vec2f(1.61,-.67),.149,.012,.190), Jet(vec2f(1.95,-.27),.152,0.,.224),
    Jet(vec2f(1.79,.16),.152,0.,.200),    Jet(vec2f(1.50,.46),.151,0.,.182),
    Jet(vec2f(1.80,-.96),.153,0.,.329),   Jet(vec2f(2.42,-.37),.152,0.,.372),
    Jet(vec2f(2.07,.31),.152,0.,.338),    Jet(vec2f(1.74,.72),.152,0.,.290),
    Jet(vec2f(1.23,-1.64),.143,.025,.390),Jet(vec2f(1.82,-1.28),.151,.023,.416),
    Jet(vec2f(2.27,-.58),.152,0.,.370),   Jet(vec2f(1.81,.04),.152,0.,.309),
    Jet(vec2f(1.24,-1.18),.150,-.047,.338),Jet(vec2f(1.57,-.89),.130,-.068,.354),
    Jet(vec2f(1.89,-.54),.110,-.046,.310),Jet(vec2f(1.51,-.10),.124,-.023,.278),
    Jet(vec2f(1.21,-1.19),.082,-.082,.315),Jet(vec2f(1.76,-.80),.046,-.068,.352),
    Jet(vec2f(1.87,-.17),.032,-.038,.327),Jet(vec2f(1.59,.27),.043,-.003,.295));
// Porto Arabia lagoon 151543355. XYZ in metres, W is crest height.
const plumes=array(vec4f(-1209.882,-.32,-167.700,6.4),
                   vec4f(-1195.491,-.32,-181.375,7.3),
                   vec4f(-1179.628,-.32,-195.591,6.8));

struct SprayPixel {
    @builtin(position) position:vec4f,
    @location(0) @interpolate(flat) index:u32,
    @location(1) @interpolate(flat) nozzle:vec3f,
    @location(2) @interpolate(flat) fade:f32,
}
fn bounds(v:u32,i:u32,origin:vec3f,lo:vec3f,hi:vec3f,fade:f32)->SprayPixel {
    var low=vec2f(1.);
    var high=vec2f(0.);
    let cam=scene.cam;
    // A vertex behind the near plane can make the true rectangle larger.
    // Project on the near plane and clamp to retain those visible slivers.
    var farZ=0.;
    for(var k=0u;k<8u;k++) {
        let p=origin+select(lo,hi,(vec3u(k)&vec3u(1,2,4))!=vec3u(0));
        let hit=project(p,cam,scene.jitter.xy);
        farZ=max(farZ,hit.z);
        low=min(low,hit.xy); high=max(high,hit.xy);
    }
    let pick=array(vec2f(0),vec2f(1,0),vec2f(0,1),vec2f(0,1),vec2f(1,0),vec2f(1));
    var uv=saturate(mix(low-scene.viewport.zw,high+scene.viewport.zw,pick[v]));
    if(farZ<=cam.forward.w || fade<=0.) {uv=vec2f(0.);}
    return SprayPixel(vec4f(vec2f(2.,-2.)*(uv-.5),0.,1.),i,origin,fade);
}
@vertex fn lawnBounds(@builtin(vertex_index) v:u32,@builtin(instance_index) i:u32)->SprayPixel {
    let site=tips[i];
    let origin=site.tip-scene.cam.eye.xyz;
    let lo=vec3f(-.12,select(-.09,-.22,i==4),site.north);
    let hi=vec3f(select(2.82,2.24,i==0),select(.49,.26,i==0),site.south);
    return bounds(v,i,origin,lo,hi,1.-smoothstep(37.,56.,length(origin)));
}
@vertex fn lagoonBounds(@builtin(vertex_index) v:u32,@builtin(instance_index) i:u32)->SprayPixel {
    let origin=plumes[i].xyz-scene.cam.eye.xyz;
    return bounds(v,i,origin,vec3f(-8.,-.3,-8.),vec3f(8.,plumes[i].w+1.6,8.),
                  1.-smoothstep(220.,300.,length(origin.xz)));
}
fn stir(seed:u32)->u32 {
    var x=seed;
    x^=x>>16u;x*=0x7feb352du;x^=x>>15u;x*=0x846ca68bu;x^=x>>16u;
    return x;
}
fn unit(x:u32)->f32 {return f32(x>>8u)/16777216.;}
fn fleck(p:vec3f)->f32 {
    let cell=vec3u(vec3i(floor(p)));
    let key=cell.x+277u*cell.y+11311u*cell.z;
    let f=smoothstep(vec3f(0.),vec3f(1.),fract(p));
    var row=vec4f(0.);
    for(var j=0u;j<4u;j++) {
        let k=key+277u*(j&1u)+11311u*(j>>1u);
        row[j]=mix(unit(stir(k)),unit(stir(k+1u)),f.x);
    }
    return mix(mix(row.x,row.y,f.y),mix(row.z,row.w,f.y),f.z);
}
fn across(p:vec3f,d:vec3f)->vec3f {return p-d*dot(p,d);}
// The curve parameter is linear perpendicular to the projected bow.
// A ray looking down the jet can see both sides of its turning point.
fn roots(base:vec3f,chord:vec3f,bow:vec3f,d:vec3f)->vec3f {
    let axis=cross(d,bow);
    let span=dot(chord,axis);
    let k=dot(bow,bow);
    if(k<.000001){return vec3f(-dot(base,chord)/max(dot(chord,chord),1.e-6),0.,0.);}
    if(span*span>.36*k*k){return vec3f(-dot(base,axis)/span,0.,0.);}
    let turn=.5+.5*dot(chord,bow)/k;
    let delta=sqrt(max(0.,turn*turn+dot(base,bow)/k));
    if(turn<=0. || turn>=1.) {return vec3f(select(turn-delta,turn+delta,turn<=0.),0.,0.);}
    return vec3f(turn-delta,turn+delta,turn);
}
fn closest(base:vec3f,chord:vec3f,bow:vec3f,root:vec3f,part:u32)->f32 {
    let lo=select(0.,max(0.,root.z-.08),part!=0);
    let hi=select(min(1.,root.z+.08),1.,part!=0 || root.z==0.);
    var u=clamp(root[part],lo,hi);
    for(var k=0;k<2;k++){
        let tangent=chord+bow*(1.-2.*u);
        let miss=base+(chord+(1.-u)*bow)*u;
        u=clamp(u-dot(miss,tangent)/max(dot(tangent,tangent),1.e-6),lo,hi);
    }
    return u;
}
fn fan(f:SprayPixel,d:vec3f,near:f32,far:f32,angle:f32)->vec3f {
    let site=tips[f.index];
    let time=scene.cam.eye.w;
    let a=.71*time+site.phase;
    let b=1.31*time+2.4*site.phase;
    let s=.052*sin(a)+.019*sin(b);
    let c=sqrt(1.-s*s);
    let rate=.052*.71*cos(a)+.019*1.31*cos(b);
    let base=across(f.nozzle,d);
    var sum=vec3f(0.);
    for(var j=0u;j<4u;j++) {
        let jet=throws[f.index*4u+j];
        let delta=mat2x2f(c,s,-s,c)*jet.delta;
        let path=vec3f(delta.x,jet.level+s*jet.slope-site.tip.y,delta.y);
        let shift=jet.seconds*rate;
        let curve=vec3f(-delta.y*shift,4.905*jet.seconds*jet.seconds,delta.x*shift);
        let chord=across(path,d); let bow=across(curve,d);
        let r=roots(base,chord,bow,d);
        for(var part=0u;part<select(1u,2u,r.z>0.);part++) {
            let u=closest(base,chord,bow,r,part);
            let blend=select(0.,smoothstep(r.z-.08,r.z+.08,u),r.z>0.);
            let weight=select(1.-blend,blend,part==1u);
            if(weight<=0. || u>=1.){continue;}
            let t=dot(f.nozzle+(path+(1.-u)*curve)*u,d);
            let clearance=min(t-near,far-t);
            if(clearance<=0.){continue;}
            let miss=base+(chord+(1.-u)*bow)*u;
            let q=dot(miss,miss);
            let pixel=angle*t;
            let blur2=.2*pixel*pixel;
            let width=.0023+.004*u;
            let mist=.006+site.spread*smoothstep(.025,.73,u);
            let radius2=mist*mist+blur2;
            if(q>7.*radius2){continue;}
            let emitted=time-u*jet.seconds;
            let phase=site.phase+f32(j)*2.39996;
            let p=vec3f(miss.y,dot(miss.xz,normalize(vec2f(-delta.y,delta.x))),emitted);
            let flecks=fleck(p*vec3f(83.,69.,27.)+phase);
            let grain=(flecks-.5)*(1.-smoothstep(.009,.036,pixel));
            let ripple=.5+.5*sin(43.*emitted+phase+1.4*flecks);
            let sigma=sqrt(width*width+blur2);
            let core=exp(-q/(sigma*sigma))*(width/sigma)*smoothstep(0.,sigma,clearance)
                *weight*(1.-smoothstep(.055,.42,u));
            let radius=sqrt(radius2);
            let spray=exp(-q/radius2)*(mist/radius)*smoothstep(0.,radius,clearance)
                *weight*smoothstep(.012,.24,u)*(1.-smoothstep(.52,1.,u));
            let wisps=fleck(p*vec3f(16,11,8)+phase);
            sum+=vec3f(core*(.185+.105*ripple+.13*grain),
                       spray*(.046+.038*(wisps-.5)+.035*grain),
                       (core*.49+spray*.12)*smoothstep(.14,.43,grain)*ripple);
        }
    }
    return sum*site.flow;
}
@fragment fn sprinkler(f:SprayPixel)->@location(0) vec4f {
    let ray=rayAt(f.position.xy*scene.viewport.zw);
    let scale=length(ray);
    let d=ray/scale;
    let near=scene.cam.forward.w*scale;
    let raw=textureLoad(opaqueDepth,vec2i(f.position.xy),0);
    let far=min(near/max(1.e-7,raw),80.*scale);
    if(far<length(f.nozzle)-4.){return vec4f(0.);}
    let angle=2.*scene.cam.up.w*scene.viewport.w/scale;
    let density=fan(f,d,near,far,angle)*f.fade;
    let sun=scene.sun.xyz;
    let dust=select(0.,1.,scene.mode.y>.5);
    let scatter=pow(saturate(dot(d,sun)),4.);
    let beam=vec3f(1.,.95,.85)*sqrt(max(0.,sun.y))*mix(vec3f(1.),vec3f(.78,.71,.655),dust);
    let sky=vec3f(.29,.346,.4)*mix(vec3f(1.),vec3f(1.42,1.388,1.255),dust);
    let veil=sky+beam*(.16+.37*scatter);
    let silver=sky+beam*(.46+.54*scatter);
    let opacity=smoothstep(0.,.16,sun.y)*(1.-exp(-density))*vec3f(.57,.82,.43);
    let mist=opacity.y*(1.-opacity.x);
    return vec4f(veil*mist+silver*opacity.x+beam*opacity.z,mist+opacity.x);
}

// LagoonSpray.metal.h. Keep noise attached to the travelling water.
// Resolve a narrow ballistic core, the widening strand and a falling veil
// separately. The visible surface clips each contribution, including sky.
fn plume(i:u32,b:vec3f,d:vec3f,far:f32,time:f32,pixel:f32)->vec3f {
    let crest=plumes[i].w;
    let base=across(b,d);
    let vertical=across(vec3f(0,1,0),d);
    let span=max(.0001,length(d.xz));
    let h=-dot(base,vertical)/span;
    let side=abs(dot(b.xz,vec2f(-d.z,d.x)))/span;
    let phase=1.71*f32(i);
    let width=.55+2.*smoothstep(.12,.9,(h+2.55*abs(d.y))/(crest*span));
    var sum=vec3f(0.);
    if(side<width && h> -2.55*abs(d.y)-.5 && h<crest*span+2.55*abs(d.y)+.9) {
        for(var j=0u;j<18u;j++) {
            let seed=stir(19u*i+j+1u);
            let u=unit(seed); let v=unit(stir(seed+230u));
            let height=crest*(.8+.24*v);
            let bearing=phase+2.399963*f32(j)+.27*u;
            let dir=vec2f(cos(bearing),sin(bearing));
            var r=dir*select(1.08+.63*u,.1+.23*u,j<3u);
            let up=vertical*height;
            var radial=across(vec3f(r.x,0.,r.y),d);
            let chord=radial+1.16*up;
            let c=dot(base,chord);
            let k=dot(radial+2.*up,chord);
            let denom=k+sqrt(max(0.,k*k+4.*c*dot(up,chord)));
            var a=saturate(-2.*c/max(denom,.00001));
            let flight=sqrt(2.*height/9.81);
            var emitted=time-flight*a;
            let sway=.085*sin(2.*PI*((1.3+.61*u)*emitted+v))+.041*sin(2.*PI*((3.7+v)*emitted+u));
            r+=a*vec2f(.13,.04)+sway*vec2f(-dir.y,dir.x);
            radial=across(vec3f(r.x,0.,r.y),d);
            let tangent=radial+2.*(1.-a)*up;
            var miss=base+a*(radial+(2.-a)*up);
            a=saturate(a-dot(miss,tangent)/max(dot(tangent,tangent),.001));
            miss=base+a*(radial+(2.-a)*up);
            let radius=.016+.006*a;
            let sigma=sqrt(radius*radius+pixel*pixel*.23);
            let spread=sigma+.19*a*a;
            let q=dot(miss,miss);
            if(q>7.*spread*spread || a>=.97){continue;}
            let t=dot(b,d)+a*(dot(r,d.xz)+(2.-a)*height*d.y);
            let clearance=min(t,far-t);
            if(clearance<= -spread){continue;}
            emitted=time-flight*a;
            let surge=.5+.5*sin(2.*PI*((3.4+u)*emitted+v));
            let bead=.5+.5*sin(2.*PI*((10.+3.2*v)*emitted+u)+surge);
            let breakup=smoothstep(.06,.45,a);
            let weight=exp(-q/(sigma*sigma))*(radius/sigma)*smoothstep(-sigma,sigma,clearance)
                *(1.-smoothstep(.46,.88,a));
            let grain=fleck(vec3f(miss.xz*32.+vec2f(u,v)*37.,emitted*27.));
            let drops=mix(.47,grain*grain*1.7,1.-smoothstep(.023,.09,pixel));
            sum.x+=weight*(.15-.15*breakup+.12*surge+.085*bead);
            sum.y+=weight*surge*bead*bead*smoothstep(0.,.17,a);
            sum.z+=.215*exp(-q/(spread*spread))*smoothstep(-spread,spread,clearance)*breakup*drops*
                (1.-smoothstep(.83,.97,a));
        }
    }
    // Detached parcels decelerate to 3.1 m/s during their descent.
    for(var j=0u;j<22u;j++) {
        let cycle=.5*time+f32(j)/22.+.37*f32(i);
        let age=2.*fract(cycle);
        let seed=stir((u32(i32(floor(cycle)))*2891336453u)^((j+1u)*747796405u)^((i+1u)*1181783497u));
        let u=unit(seed);let v=unit(stir(seed+1u));
        let top=crest*(.69+.32*u);
        let a=.34+age;
        let fall=a-sqrt(2.*top/9.81);
        var y=top-4.905*fall*fall;
        if(fall>0.){y=top-3.1*fall+3.1*3.1/9.81*(1.-exp(-9.81*fall/3.1));}
        let bearing=phase+2.399963*f32(j)+.8*v;
        let dir=vec2f(cos(bearing),sin(bearing));
        let x=dir*(.38+.64*v)*a+vec2f(.105,.04)*a*a;
        let centre=b+vec3f(x.x,y,x.y);
        let t=dot(centre,d);
        let offset=d*t-centre;
        let s=.245+.345*age;
        let q=dot(offset,offset)/(s*s);
        if(q>8. || t>far+1.6*s || t< -1.6*s){continue;}
        let clip=smoothstep(-1.6*s,1.6*s,min(t,far-t));
        let w=smoothstep(0.,.38,age)*(1.-smoothstep(1.05,2.,age));
        let p=offset+vec3f(u,v,v+u)*9.;
        let coarse=fleck(p*3.3);
        let streak=offset.y*dir*mix(-.17,.29,smoothstep(-.22,.29,fall));
        let fine=fleck((p+vec3f(streak.x,0.,streak.y))*vec3f(36,10,36));
        let texture=.25+1.25*coarse+(fine-.5)*1.33*(1.-smoothstep(.02,.08,pixel));
        sum.z+=.45*w*clip*exp(-q)*max(.02,texture);
    }
    return sum;
}
fn disturbance(p:vec2f,time:f32,i:u32,footprint:f32)->f32 {
    let rho=length(p);
    let phase=1.83*f32(i);
    let drift=rho-.92*time;
    let r=rho+.068*sin(dot(p,vec2f(2.1,3.7))+1.4*time+phase);
    let patches=mix(fleck(vec3f(p*4.5,.93*time+phase)),.5,smoothstep(.25,1.,footprint));
    let width=sqrt(.31*.31+.10*footprint*footprint);
    let rim=(r-1.64-.13*sin(4.*time+phase))/width;
    let foam=(.042+.16*patches)*(1.-smoothstep(1.1,2.13,r))+(.13+.14*patches)*exp(-rim*rim)*(.31/width);
    let wave=.5+.5*cos(5.4*drift+phase);
    let ripples=wave*wave+.35*(.5+.5*cos(11.7*(r-1.24*time)+phase));
    return (foam+.044*ripples/(1.+footprint*footprint*2.))*(1.-smoothstep(2.,7.8,rho));
}
@fragment fn aerator(f:SprayPixel)->@location(0) vec4f {
    let ray=rayAt(f.position.xy*scene.viewport.zw);
    let scale=length(ray);
    let d=ray/scale;
    let ix=vec2i(f.position.xy);
    let raw=textureLoad(opaqueDepth,ix,0);
    let far=scene.cam.forward.w*scale/max(1.e-7,raw);
    let angle=2.*scene.cam.up.w*scene.viewport.w/scale;
    let b=f.nozzle;
    let time=scene.cam.eye.w;
    let p=d*far-b;
    var foam=0.;
    if(abs(p.y)<.2 && dot(p.xz,p.xz)<64. && (u32(textureLoad(opaqueMaterial,ix,0).a*255.+.5)&31u)==Water) {
        foam=f.fade*disturbance(p.xz,time,f.index,angle*far/max(.025,abs(d.y)));
    }
    // Intersect the ray with a finite vertical cylinder before evaluating
    // the 18 strands and 22 mist parcels. Includes a vertical drone view.
    let reach=5.7;
    let a2=dot(d.xz,d.xz);
    let bh=dot(b.xz,d.xz);
    let edge=dot(b.xz,b.xz)-reach*reach;
    var lo=0.;
    var hi=far;
    if(a2>1.e-8) {
        let disc=bh*bh-a2*edge;
        let root=sqrt(max(0.,disc));
        lo=max(lo,(bh-root)/a2); hi=min(hi,(bh+root)/a2);
    } else if(edge>0.){hi=0.;}
    let ylo=b.y-.3;let yhi=b.y+plumes[f.index].w+1.6;
    if(abs(d.y)>1.e-5) {
        let ya=ylo/d.y;let yb=yhi/d.y;
        lo=max(lo,min(ya,yb));hi=min(hi,max(ya,yb));
    } else if(ylo>0. || yhi<0.){hi=0.;}
    var alpha=vec3f(0.);
    if(hi>lo) {
        let density=plume(f.index,b,d,far,time,angle*length(b));
        alpha=f.fade*(1.-exp(-vec3f(2.6,1.,1.75)*density));
    }
    if(alpha.x+alpha.z+foam<=1.e-5){return vec4f(0.);}
    let sun=scene.sun.xyz;
    let mu=dot(d,sun);
    let g=.62;
    let hg=(1.-g*g)/pow(max(1.+g*g-2.*g*mu,.001),1.5)*.0796;
    let day=select(smoothstep(-.04,.18,sun.y),0.,night());
    let sky=mix(vec3f(.092,.107,.13),vec3f(.32,.408,.51),day);
    let beam=vec3f(1.04,.98,.87)*day*sqrt(saturate(sun.y+.05));
    let mist=sky+beam*(.16+.58*hg);
    let water=sky+beam*(.28+.72*hg);
    let jets=.42*alpha.x;
    let veil=.58*alpha.z*(1.-jets);
    let drop=jets+(1.-jets-veil)*min(.22,foam);
    return vec4f(water*drop+mist*veil+beam*(.115+.10*hg)*alpha.y,drop+veil);
}
