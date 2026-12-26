// Material masks and frequencies from Breeze.metal.h. The cascades, the
// water reflection and the driver all sample one absolute simulation clock.
fn breezeWave(phase:f32)->f32 { return sin(6.2831853*fract(phase)); }
fn breeze(rel:vec3f,anchor:vec3f,uv:vec2f)->vec3f {
    let dist2=dot(rel,rel);
    if(dist2>=40000.){return vec3f(0.);}
    let p=rel+scene.cam.eye.xyz;
    let time=scene.cam.eye.w;
    var tip=0.;
    var lateral=0.;
    if(uv.x>=2. && uv.x<=3. && uv.y>=0. && uv.y<=1.) {
        let right=uv.x>=2.5;
        let lower=uv.y>=.5;
        let along=saturate((select(.494,.994,lower)-uv.y)/.488);
        lateral=saturate(abs(uv.x-select(2.25,2.75,right))/.244);
        let scale=select(select(1.,.8,lower),select(.8,.35,lower),right);
        tip=scale*along*sqrt(along);
    } else if(all(uv>=vec2f(0)) && all(uv<=vec2f(1))) {
        tip=.6*uv.y*uv.y*smoothstep(3.,6.,p.y);
    }
    let h=saturate((p.y-.2)/7.);
    let w=tip*sqrt(h*sqrt(h))*(1.-smoothstep(130.,200.,sqrt(dist2)));
    if(w<=0.){return vec3f(0.);}
    let wind=vec2f(-.6603,.7510);
    let side=vec2f(-wind.y,wind.x);
    let along=dot(p.xz,wind);
    let across=dot(p.xz,side);
    let gust=saturate(.5+.25*breezeWave(.01671*along-.05348*time+.0955*breezeWave(.004934*across))
        +.17*breezeWave(.00748*along-.00350*across-.02393*time+.207)
        +.08*breezeWave(.01114*across+.0334*time));
    let o=anchor+scene.cam.eye.xyz;
    let ph=fract(.1031*o.x+.0787*o.z)+fract(.0557*(along+1.3*across));
    let sway=breezeWave(.45*time+ph)*(.35+.65*gust);
    let drift=breezeWave(.336*time+1.7*ph+.175);
    let fp=fract(.302*(p.x*.83+p.z*.56)+.366*p.y)+ph;
    let flutter=(.5*breezeWave(1.9*time+fp)+.5*breezeWave(3.1*time+1.37*fp+.318))
        *(.3+.7*sqrt(gust))*(.4+.6*lateral);
    let planar=wind*(.032*gust+.022*sway)+side*(.012*drift+.0045*flutter);
    let d=w*vec3f(planar.x,.009*flutter,planar.y);
    return d*(.08/max(.08,length(d)));
}
// Leaves have filtered coverage in alpha. Store premultiplied colour in
// the mip chain so a translucent boundary does not inherit a black fringe.
fn leafLight(uv:vec2f,leaf:vec4f,span:f32,dist:f32)->vec3f {
    let ficus=uv.x>=2.5;
    let rgb=clamp(leaf.rgb/max(.001,leaf.a),vec3f(0),vec3f(1));
    let coverage=clamp(1.+.36*(leaf.a-.68),.74,1.2);
    if(ficus==(uv.y>=.5) || night()){
        return rgb*sqrt(coverage);
    }
    let weight=(1.-smoothstep(.010,.030,span))*(1.-smoothstep(32.,90.,dist))*smoothstep(.02,.24,scene.sun.y);
    let intensity=dot(linearColour(rgb),vec3f(.24,.68,.08));
    let tip=select(.304,.164,ficus);
    let blade=smoothstep(select(.149,.050,ficus),tip,intensity);
    let gain=weight*mix(select(-.36,-.4,ficus),select(.5,.76,ficus),blade)/(1.+6.*max(intensity-tip,0.));
    return rgb*sqrt(coverage*(vec3f(1.+gain)+max(gain,0.)*vec3f(.18,0.,-.40)));
}

// Clipped hedge bodies use the real 68 cm leaf tile. Project it onto
// whichever planes contribute to the face and blend two differently
// oriented layers by height. The relief is in the alpha mip chain.
fn hedgePlane(axis:u32,p:vec3f)->vec2f {
    if(axis==0u){return vec2f(p.z,-p.y);}
    if(axis==1u){return mat2x2f(.866,.5,-.5,.866)*p.xz;}
    return vec2f(p.x,-p.y);
}
fn hedgeWorld(axis:u32,q:vec2f)->vec3f {
    if(axis==0u){return vec3f(0.,-q.y,q.x);}
    if(axis==1u){return vec3f(.866*q.x+.5*q.y,0.,-.5*q.x+.866*q.y);}
    return vec3f(q.x,-q.y,0.);
}
struct HedgeTap { albedo:vec4f, slope:vec2f }
fn hedgeTap(uv:vec2f,x:vec2f,y:vec2f,relief:bool)->HedgeTap {
    let tile=textureSampleGrad(sheets,tileSampler,uv,1,x,y);
    var slope=vec2f(0.);
    if(relief) {
        slope=vec2f(textureSampleGrad(sheets,tileSampler,uv,1,x,y,vec2i(1,0)).a,
                    textureSampleGrad(sheets,tileSampler,uv,1,x,y,vec2i(0,1)).a)-tile.a;
    }
    return HedgeTap(vec4f(linearColour(tile.rgb),tile.a),slope);
}
fn hedgeSurface(p:vec3f,n:vec3f,tint:vec3f,dist:f32,dx:vec3f,dy:vec3f,simple:bool)->Finish {
    let mean=vec3f(scene.means[0].w,scene.means[1].w,scene.means[2].w);
    let v=abs(n*n*n);
    let weights=v*v/max(dot(v,v),.00001);
    let dominant=select(select(2u,0u,v.x>v.z),1u,v.y>=max(v.x,v.z));
    let plane=hedgePlane(dominant,p);
    let field=noise(plane*vec2f(.31,.43)+vec2f(.13,.29));
    let relief=select(3.1*(1.-smoothstep(18.,55.,dist)),0.,simple);
    var slope=vec3f(0.);
    var colour=vec4f(0.);
    var total=0.;
    for(var axis=0u;axis<3u;axis++) {
        let w=weights[axis];
        if(w<.04 || (simple && axis!=dominant)){continue;}
        let uv=hedgePlane(axis,p)/.68;
        let x=hedgePlane(axis,dx)/.68;
        let y=hedgePlane(axis,dy)/.68;
        let a=hedgeTap(uv+vec2f(.31,.17)*f32(axis),x,y,relief>0.);
        var c=a.albedo;
        var delta=a.slope;
        if(!simple) {
            let turn=mat2x2f(.755,.656,-.656,.755)*(1./1.29);
            let b=hedgeTap(turn*uv+vec2f(.61,.43),turn*x,turn*y,relief>0.);
            let pick=smoothstep(-.12,.12,(b.albedo.a-c.a)*.6+(field-.5)*2.2);
            c=mix(c,b.albedo,pick);
            delta=mix(delta,b.slope*turn,pick);
        }
        colour+=w*c;
        slope+=w*hedgeWorld(axis,delta);
        total+=w;
    }
    colour/=max(total,1.e-6);
    slope/=max(total,1.e-6);
    let lum=vec3f(.3,.57,.13);
    var r=mix(vec3f(dot(colour.rgb,lum)/dot(mean,lum)),colour.rgb/mean,.36);
    r=r*sqrt(max(r,vec3f(.04)))*.82+.18*r;
    let ratio=vec3f(.988,.56,.65)*clamp(1.+(r-1.)*1.59,vec3f(.085),vec3f(2.7));
    let clump=noise(plane*vec2f(1.63,2.21)+vec2f(.37,.71))-.5;
    let gap=mix(.74,1.1,colour.a);
    let albedo=linearColour(tint)*ratio*gap*(1.+.3*clump);
    let tangent=slope-n*dot(n,slope);
    return Finish(encodeColour(albedo),normalize(n-tangent*relief),.70+.2*(1.-colour.a));
}

// Phoenix leaf scars. The tag on a taper encodes the number of stubs per
// revolution and the offset of the spiral (DateTrunk.metal.h). Keeping the
// hash and the cylinder seam identical matters across all three palm LODs.
fn trunkHash(i:i32,j:i32,k:u32)->u32 {
    var h=(u32(i)*0x8da6b343u)^(u32(j)*0xd8163841u)^((k+1u)*0xcb1ab31fu);
    h^=h>>15u; h*=0x2c1b3c6du; h^=h>>12u; h*=0x297a2d39u; h^=h>>15u;
    return h;
}
fn trunkRand(h:u32,seed:u32)->f32 {
    var x=(h^(seed*0x9e3779b9u))*0x85ebca6bu;
    x^=x>>13u; x*=0xc2b2ae35u; x^=x>>16u;
    return f32(x>>8u)/16777216.;
}
fn phoenix(uv:vec2f,span:vec2f,dist:f32,n:vec3f,colour:vec3f,grain:vec3f,coarse:bool)->Finish {
    let slot=u32(clamp(floor((uv.x-63.75)*.25),0.,15.));
    let a=.5*(uv.x-64.-4.*f32(slot));
    let height=uv.y;
    let count=f32(8u+(slot&7u));
    let variant=slot>>3u;
    let size=vec2f(.15,.104);
    let tau=6.2831853;
    let fw=clamp(max(span.x*.5*count,span.y/size.x),.0001,4.);
    let blur=smoothstep(.1,.42,fw);
    let foot=1.-smoothstep(.3,2.6,height);
    let keep=(1.-blur)*(1.-smoothstep(70.,120.,dist));
    var shade=.868;
    var warm=.455;
    var rough=.905+.045*foot+.025*blur;
    var slope=vec2f(0.);
    if(keep>0. && !coarse) {
        let x=fract(a)*count;
        let y=height/size.y+.16*sin(2.*tau*a+1.7*f32(variant))+.09*sin(3.*tau*a+.6+count);
        let amp=.034*mix(.5,1.,smoothstep(.4,3.2,height));
        var best=-1.;
        var next=-1.;
        var seed=0u;
        var coord=vec2f(0.);
        var rim=0.;
        // Sawn, staggered bases overlap. Select the exposed surface and
        // remember the runner-up for the fibre fade at a shared edge.
        for(var row=-1;row<=1;row++) {
            let j=i32(floor(y))+row;
            let sx=x+.5*f32(j)+.42*(trunkRand(trunkHash(9973,j,variant),1u)-.5);
            for(var col=-1;col<=1;col++) {
                let i=floor(sx)+f32(col);
                let h=trunkHash(i32(i-count*floor(i/count)),j,slot);
                let delta=vec2f(sx-i-.5,y-f32(j)-.42)
                    -vec2f(.3,.28)*(vec2f(trunkRand(h,1u),trunkRand(h,2u))-.5);
                let scale=vec2f(.44+.16*trunkRand(h,3u),
                    select(.44+.12*trunkRand(h,4u),.78+.26*trunkRand(h,4u),delta.y>=0.));
                let q=delta/scale;
                let depth=amp*(.72+.5*trunkRand(h,5u));
                let phase=tau*trunkRand(h,11u);
                let wobble=1.+.24*sin(q.x*4.1+phase)*cos(q.y*3.3-phase);
                let dome=depth*(1.-dot(q,q)*wobble);
                let saw=depth*(.6+.34*trunkRand(h,6u));
                let h0=min(dome,saw);
                if(h0>best) {
                    next=best; best=h0;
                    seed=h; coord=delta*size;
                    slope=select(-2.*depth*wobble*q/scale,vec2f(0.,-.18*depth),dome>=saw);
                    rim=(dome-saw)/depth;
                } else {next=max(next,h0);}
            }
        }
        let openness=smoothstep(-.02,.50,max(0.,best)/amp);
        let hue=trunkRand(seed,8u);
        let fibre=1.-smoothstep(.022,.07,fw);
        slope=select(vec2f(0.),.62*keep*slope/size,best>0.);
        var strands=0.;
        if(fibre>0.) {
            let phi=tau*trunkRand(seed,10u);
            let direction=.25+.5*trunkRand(seed,9u);
            let waves=1.3*sin(coord.y*61.+phi)+.8*sin(coord.x*47.-2.*phi);
            let pitch=.011+.007*hue;
            let d1=vec2f(cos(direction),sin(direction))/pitch;
            let d2=vec2f(cos(-.75*direction-.35),sin(-.75*direction-.35))/(pitch*1.31);
            let phase=tau*vec2f(dot(coord,d1),dot(coord,d2))+vec2f(waves+phi,-waves);
            let own=smoothstep(0.,.0025,best-next);
            strands=own*fibre*dot(sin(phase),vec2f(.58,.42));
            slope+=keep*own*fibre*.0011*mix(1.,.2,openness)*tau
                *(.58*cos(phase.x)*d1+.42*cos(phase.y)*d2);
        }
        let bw=min(fw*1.6,.12);
        let faceMask=smoothstep(-.02,.02,best/amp);
        let lip=smoothstep(-.09-bw,0.,rim)*(1.-smoothstep(0.,.05+bw,rim))*faceMask;
        let face=smoothstep(-.03-bw,0.,rim)*faceMask;
        var tone=.97*mix(.28,1.,openness)*(.88+.24*trunkRand(seed,7u));
        tone*=1.+.06*face+.14*lip*.14/(.14+2.*bw);
        tone*=1.+.10*strands*mix(1.,.25,openness);
        tone*=1.+.06*(1.-smoothstep(.3,1.8,height));
        shade=mix(shade,tone,keep);
        warm=mix(warm,saturate((1.-openness)*.8+.25*hue-.3*(face+lip)+.3),keep);
        rough=mix(rough,mix(.965,.87,openness)-.07*lip+.035*foot,keep);
    }
    let around=cross(vec3f(0,1,0),n);
    let t=around/max(.2,length(around));
    let bumped=normalize(n-slope.x*t-slope.y*cross(n,t));
    let albedo=linearColour(colour);
    let chroma=1.-smoothstep(.45,.8,luma(albedo));
    let tint=mix(vec3f(.985,.995,1.02),vec3f(1.075,.978,.838),warm);
    let cut=mix(1.,shade,.6+.4*chroma)*mix(vec3f(1.),tint,chroma);
    let fibre=mix(vec3f(1.),clamp(grain*grain,vec3f(.35),vec3f(2.)),.30);
    return Finish(encodeColour(albedo*cut*fibre),bumped,min(.975,rough));
}
