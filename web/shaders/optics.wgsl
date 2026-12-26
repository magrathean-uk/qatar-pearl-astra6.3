@group(1) @binding(0) var linearSampler:sampler;
@group(1) @binding(1) var image:texture_2d<f32>;
@group(1) @binding(2) var previous:texture_2d<f32>;
@group(1) @binding(3) var depth:texture_depth_2d;
@group(1) @binding(4) var colour:texture_2d<f32>;
@group(1) @binding(5) var normal:texture_2d<f32>;
@group(1) @binding(6) var vehicles:texture_2d<u32>;
@group(1) @binding(7) var paneShadow:texture_depth_2d_array;
@group(1) @binding(8) var paneSampler:sampler_comparison;
@group(1) @binding(9) var priorVehicles:texture_2d<u32>;

fn fetch(p:vec2i)->vec3f {
    return textureLoad(image,clamp(p,vec2i(0),vec2i(scene.viewport.xy)-1),0).rgb;
}
// Trace only the smooth clear coat. Leave disocclusions and the frame boundary
// to the precomputed local probes. The reflected ray starts in eye coordinates.
fn trace(at:vec3f,dir:vec3f,local:vec3f,coat:f32,roughness:f32)->vec3f {
    var t=.058;
    var result=local;
    for(var i=0;i<24;i++){
        let hit=at+dir*t;
        let q=project(hit,scene.cam,scene.jitter.xy);
        if(q.z<.06 || any(abs(q.xy-.5)>vec2f(.49))){break;}
        let pixel=vec2i(q.xy*scene.viewport.xy);
        let delta=q.z-scene.cam.forward.w/max(.000001,textureLoad(depth,pixel,0));
        if(delta>=0. && delta<.064+t*.14 && t>.19){
            let edge=.5-max(abs(q.x-.5),abs(q.y-.5));
            let sampleColour=textureSampleLevel(image,linearSampler,q.xy,0.).rgb;
            let weight=smoothstep(.01,.115,edge)*(1.-smoothstep(.21,.58,roughness));
            result=mix(result,sampleColour,clamp(coat*1.65,.05,.77)*weight);
            break;
        }
        t=t*1.25+.115;
    }
    return result;
}
@fragment fn resolve(@builtin(position) coord:vec4f)->@location(0) vec4f {
    let ix=vec2i(coord.xy);
    let uv=coord.xy*scene.viewport.zw;
    let pixel=textureLoad(image,ix,0);
    let raw=textureLoad(depth,ix,0);
    let z=scene.cam.forward.w/max(raw,1.e-8);
    let id=u32(textureLoad(colour,ix,0).a*255.+.5);
    let m=id&31;
    let pos=rayAt(uv)*z;
    var c=pixel.rgb;
    if(pixel.w>.02 && scene.mode.w>.5 && z<46.) {
        let material=textureLoad(normal,ix,0);
        var n=normalize(material.xyz*2.-1.);
        if(m==Asphalt || m==Concrete){
            let q=pos.xz+scene.cam.eye.xz+vec2f(379,772);
            let span=2.*scene.cam.up.w*z*scene.viewport.w/max(.018,-normalize(pos).y);
            var waves=cos(vec2f(dot(q,vec2f(19,31)),dot(q,vec2f(-55,24)))-scene.cam.eye.w*vec2f(6.2,10.8));
            waves*=1.-smoothstep(vec2f(.018,.011),vec2f(.115,.069),vec2f(span));
            let slope=waves.x*vec2f(.0017,.0028)+waves.y*vec2f(-.0021,.00092);
            n=normalize(vec3f(slope.x,1,slope.y));
        }
        c=trace(pos+n*.047,reflect(normalize(pos),n),c,pixel.w,material.w);
    }
    c=throughWindscreen(c,uv,raw);
    if(scene.settings.z<.5 || raw==0. || m==Water || m==Interior || m==Sign || m==RearImage){
        return vec4f(c,min(64000.,z));
    }
    let moving=(id&32u)!=0u;
    var point=pos+(scene.cam.eye.xyz-scene.old.eye.xyz);
    var slot=0u;
    if(moving) {
        slot=textureLoad(vehicles,ix,0).x;
        if(slot==0u || slot>192u) {return vec4f(c,z);}
        let transform=scene.motions[slot-1u];
        let p=vec4f(pos,1.);
        point=vec3f(dot(transform.x,p),dot(transform.y,p),dot(transform.z,p));
    }
    let old=project(point,scene.old,scene.prior.xy);
    if(any(abs(old.xy-.5)>=vec2f(.5)) || old.z<.06) {return vec4f(c,z);}
    if(textureLoad(priorVehicles,vec2i(old.xy*scene.viewport.xy),0).x!=slot) {return vec4f(c,z);}
    let prior=textureSampleLevel(previous,linearSampler,old.xy,0.);
    if(abs(old.z-prior.a)>.024*old.z+.018) {
        return vec4f(c,z);
    }
    var lo=c;var hi=c;
    for(var i=-1;i<=1;i++) {for(var j=-1;j<=1;j++) {
        let tap=fetch(ix+vec2i(i,j));
        lo=min(lo,tap);hi=max(hi,tap);
    }}
    let last=clamp(prior.rgb,lo-.008,hi+.008);
    let blend=select(select(.84,.64,m==Leaves),.61,moving)*(1.-.54*smoothstep(.03,.3,abs(luma(last)-luma(c))));
    return vec4f(mix(c,last,blend),z);
}
// Quarter-resolution, thresholded bloom. The chromatic balance of the light is
// retained all the way to the film curve.
@fragment fn diffusion(@builtin(position) coord:vec4f)->@location(0) vec4f {
    let uv=coord.xy/ceil(scene.viewport.xy*.25);
    var c=vec3f(0);
    for(var i=-1;i<=1;i++){
        for(var j=-1;j<=1;j++) {
            let v=textureSampleLevel(image,linearSampler,uv+vec2f(f32(i),f32(j))*scene.viewport.zw*1.55,0.).rgb;
            c+=v*smoothstep(select(1.12,.38,night()),2.13,max(v.r,max(v.g,v.b)));
        }
    }
    return vec4f(c/9.,1.);
}
fn develop(l:vec3f)->vec3f {
    let radiance=max(vec3f(0.),l);
    let film=radiance*(1.24+.17*radiance)/(1.+radiance*(.84+.154*radiance));
    let c=pow(saturate(film),vec3f(.46));
    return mix(vec3f(luma(c)),c,1.035);
}
// Find the silhouette direction in perceptual space. Downweight bright
// highlights before estimating coverage and sample the original HDR buffer
// along the estimated edge normal. The quarter-resolution light spill is
// added *after* this step so a bright window cannot erase its own mullions.
fn perception(c:vec3f)->f32 {
    let y=max(0.,luma(c));
    return sqrt(y/(1.+y));
}
fn alongEdge(origin:vec2f,stepUV:vec2f,average:f32,threshold:f32)->vec2f {
    var delta=0.;
    var dist=.0;
    for(var i=0;i<6;i++){
        dist+=select(1.,select(1.5,3.,i>=4),i>=2);
        delta=perception(textureSampleLevel(image,linearSampler,origin+stepUV*dist,0.).rgb)-average;
        if(abs(delta)>=threshold){break;}
    }
    return vec2f(dist,delta);
}
fn antiAlias(ix:vec2i,uv:vec2f)->vec3f {
    let c=fetch(ix);
    let l=fetch(ix-vec2i(1,0));let r=fetch(ix+vec2i(1,0));
    let t=fetch(ix-vec2i(0,1));let b=fetch(ix+vec2i(0,1));
    let m=perception(c);
    let v=vec4f(perception(l),perception(r),perception(t),perception(b));
    let low=min(m,min(min(v.x,v.y),min(v.z,v.w)));
    let high=max(m,max(max(v.x,v.y),max(v.z,v.w)));
    let contrast=high-low;
    let mean=(l+r+t+b)*.25;
    if(contrast<max(.026,.134*high)){
        return clamp(c+.124*(c-mean),min(c,min(min(l,r),min(t,b))),max(c,max(max(l,r),max(t,b))));
    }
    let tl=perception(fetch(ix+vec2i(-1,-1)));
    let tr=perception(fetch(ix+vec2i(1,-1)));
    let bl=perception(fetch(ix+vec2i(-1,1)));
    let br=perception(fetch(ix+vec2i(1,1)));
    let hx=abs(tl+bl-2.*v.x)+abs(tr+br-2.*v.y)+2.*abs(v.z+v.w-2.*m);
    let hy=abs(tl+tr-2.*v.z)+abs(bl+br-2.*v.w)+2.*abs(v.x+v.y-2.*m);
    let horizontal=hx>=hy;
    let across=select(v.xy,v.zw,horizontal);
    let negative=abs(across.x-m)>=abs(across.y-m);
    let grad=select(across.y,across.x,negative)-m;
    let unit=select(vec2f(1,0),vec2f(0,1),horizontal);
    let dir=unit*select(1.,-1.,negative)*scene.viewport.zw;
    let avg=(tl+tr+bl+br+2.*dot(v,vec4f(1.)))/12.;
    let residual=smoothstep(.07,.97,abs(avg-m)/max(.001,contrast));
    var offset=.37*residual*residual;
    if(scene.mode.w>0. && abs(grad)>.015) {
        let origin=uv+.5*dir;
        let stepUV=unit.yx*scene.viewport.zw;
        let reference=m+.5*grad;
        let a=alongEdge(origin,stepUV,reference,abs(grad)*.237);
        let z=alongEdge(origin,-stepUV,reference,abs(grad)*.237);
        let closer=select(a,z,z.x<a.x);
        if(closer.y*grad>0.){offset=max(offset,.5-closer.x/(a.x+z.x));}
    } else {offset=max(offset,.26*abs(grad)/contrast);}
    let filtered=textureSampleLevel(image,linearSampler,uv+dir*offset,0.).rgb;
    let crisp=select(1.,.84,scene.settings.z>.5);
    return mix(mix(c,filtered,crisp),mean,(.04+.115*residual)*crisp);
}
@fragment fn display(@builtin(position) coord:vec4f)->@location(0) vec4f {
    let uv=coord.xy*scene.viewport.zw;
    var c=antiAlias(vec2i(coord.xy),uv);
    var glow=vec3f(0);
    for(var i=0;i<10;i++){
        let arg=f32(i)*2.4;
        let tap=uv+vec2f(cos(arg),sin(arg))*scene.viewport.zw*(1.+f32(i)*1.45);
        glow+=textureSampleLevel(previous,linearSampler,tap,0.).rgb;
    }
    c+=glow*select(.0034,.029,night());
    let q=uv*2.-1.;
    let colourOut=develop(c)*(1.-.056*dot(q,q));
    return vec4f(colourOut+(hash(coord.xy)-.5)/255.,1.);
}
