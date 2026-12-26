// Driver optics, in the car's local metres (src/Windscreen.metal.h).
// Solve a raked parabola whose crown increases towards the header.
fn windscreenDistance(eye:vec3f,ray:vec3f)->f32 {
    let height=eye.y-1.20;
    let bow=.195+.27*height;
    let a=bow*ray.x*ray.x;
    let b=.805*ray.y-ray.z+2.*bow*eye.x*ray.x;
    let gap=eye.z+1.02-.805*height-bow*eye.x*eye.x;
    let t=min(2.6,2.*gap/max(.01,b+sqrt(max(0.,b*b+4.*a*gap))));
    let p=eye+ray*t;
    let h=p.y-1.20;
    let bend=.195+.27*h;
    let gradient=vec3f(2.*bend*p.x,.805+.27*p.x*p.x,-1.);
    let error=p.z+1.02-.805*h-bend*p.x*p.x;
    return t+error/max(.10,dot(gradient,ray));
}

// Only meter the leather. Checking all four samples keeps the light bonnet
// immediately behind the dashboard from leaving a streak in the reflection.
fn leatherSample(at:vec2i,z:f32)->f32 {
    let kind=u32(textureLoad(colour,at,0).a*255.+.5)&31u;
    let actual=scene.cam.forward.w/max(textureLoad(depth,at,0),1.e-8);
    let visibility=1.-smoothstep(.045,.14,abs(actual-z));
    let y=textureLoad(image,at,0).g;
    return select(0.,visibility*y/(.042+y),kind==Interior);
}
fn dashboardLeather(x:f32)->f32 {
    let pane=scene.pane;
    let q=x*x/(.95*.95);
    let d=(x+.45)/.30;
    let brow=.046*saturate(1.-d*d*d*d);
    let local=vec3f(x,1.286+.05*q+brow,-.71+.10*q)-pane.eye.xyz;
    let delta=pane.x.xyz*local.x+pane.y.xyz*local.y+pane.z.xyz*local.z;
    let screenPos=project(delta,scene.cam,scene.jitter.xy);
    let uv=screenPos.xy;
    let edge=min(uv,1.-uv);
    let inside=smoothstep(.002,.046,min(edge.x,edge.y));
    if(screenPos.z<=scene.cam.forward.w || inside<=0.){return 0.;}
    let st=uv*scene.viewport.xy-.5;
    let pixel=vec2i(floor(st));
    let w=fract(st);
    let z=screenPos.z;
    let a=mix(leatherSample(pixel,z),leatherSample(pixel+vec2i(1,0),z),w.x);
    let b=mix(leatherSample(pixel+vec2i(0,1),z),leatherSample(pixel+vec2i(1),z),w.x);
    return inside*mix(a,b,w.y);
}

fn windscreenDashboard(p:vec3f,ray:vec3f,n:vec3f)->f32 {
    let reflected=reflect(ray,n);
    if(reflected.y>=-.18){return 0.;}
    let hit=p+reflected*((1.29-p.y)/reflected.y);
    let q=hit.x*hit.x/(.95*.95);
    let foot=-1.02+.32*q;
    let crest=-.66+.10*q;
    let t=(hit.z-foot)/max(.1,crest-foot);
    let brow=1.-smoothstep(.20,.32,abs(hit.x+.45));
    let shape=smoothstep(1.29,1.36,p.y)*smoothstep(.06,.38,t)*(1.-smoothstep(.74,1.16,t))
        *(1.-smoothstep(.68,.91,abs(hit.x)));
    if(shape<=0.){return 0.;}
    let sector=(hit.x+.45)/.22;
    let x=floor(sector)*.22-.45;
    return shape*(.72+.28*brow)*mix(dashboardLeather(x),dashboardLeather(x+.22),smoothstep(0.,1.,fract(sector)));
}

fn skyVisible(uv:vec2f)->f32 {
    return select(0.,1.,textureLoad(depth,vec2i(uv*scene.viewport.xy),0)<1.e-7);
}
fn windscreenSolar(ray:vec3f,sun:vec3f,n:vec3f)->f32 {
    let delta=ray-sun;
    let d2=dot(delta,delta);
    if(d2>=.068){return 0.;}
    let centre=project(scene.sun.xyz,scene.cam,scene.jitter.xy);
    let edge=min(centre.xy,1.-centre.xy);
    if(centre.z<=0. || any(edge<=vec2f(0.))){return 0.;}
    let d=.0012/(vec2f(scene.cam.right.w,scene.cam.up.w)*centre.z);
    let alt=d*vec2f(1.,-1.);
    let open=.25*(skyVisible(centre.xy+d)+skyVisible(centre.xy-d)+skyVisible(centre.xy+alt)+skyVisible(centre.xy-alt));
    let nd=dot(n,delta);
    let lobe=1./(1.+96.*d2+360.*nd*nd);
    return open*smoothstep(0.,.048,min(edge.x,edge.y))*(1.-smoothstep(.034,.068,d2))*lobe*lobe;
}
fn throughWindscreen(source:vec3f,uv:vec2f,raw:f32)->vec3f {
    let pane=scene.pane;
    let near=scene.cam.forward.w;
    if(night() || pane.eye.w<=0. || raw>=near/3.){return source;}
    let world=normalize(rayAt(uv));
    let ray=world*mat3x3f(pane.x.xyz,pane.y.xyz,pane.z.xyz);
    if(ray.z>=0.){return source;}
    let t=windscreenDistance(pane.eye.xyz,ray);
    if(t<=0. || t>=2.6){return source;}
    let p=pane.eye.xyz+ray*t;
    let foot=1.20+.15*p.x*p.x/(.95*.95);
    let height=p.y-foot;
    let roof=1.945-.020*p.x*p.x/(.82*.82)-p.y;
    let side=.95-.13*saturate((p.y-1.335)/.58)-abs(p.x);
    let margin=min(height,min(roof,side));
    if(margin<=.044){return source;}
    let n=normalize(vec3f(2.*(.195+.27*(p.y-1.20))*p.x,.805+.27*p.x*p.x,-1.));
    let width=max(.085,5.*scene.cam.up.w*scene.viewport.w);
    let coverage=smoothstep(.044,.044+width,margin)*pane.eye.w*
        (1.-smoothstep(near/3.6,near/3.,raw))*smoothstep(.01,.09,scene.sun.y);
    let x=min(abs(p.x+.27),abs(p.x-.51));
    let h=1.29*height+.062;
    let unswept=smoothstep(.64,1.,x*x+h*h);
    let grazing=1.-saturate(dot(n,ray));
    let film=.68*unswept+.80*grazing*grazing;
    var result=source*(1.-vec3f(.026,.009,.013)*film);
    let sun=vec3f(pane.x.w,pane.y.w,pane.z.w);
    let incident=smoothstep(.02,.5,dot(n,sun));
    if(incident>0.) {
        let ghost=windscreenDashboard(p,ray,n);
        let glint=windscreenSolar(ray,sun,n);
        if(ghost+glint>0.) {
            let map=scene.cached[0];
            let q=sunProjection(world*t+scene.offsets[0].xyz,map);
            let st=.5+vec2f(.5,-.5)*q.xy;
            let open=textureSampleCompareLevel(paneShadow,paneSampler,st,0,q.z-.10/map.size.w);
            let scatter=(.27+unswept+.65*grazing)*glint;
            let energy=incident*open*(1.-.64*scene.mode.y);
            let reflected=vec3f(1.,.98,.95)*(.0065+.014*pow5(grazing))*ghost;
            result+=energy*(reflected+scatter*min(.001+.065*source,vec3f(.086)));
        }
    }
    return mix(source,result,coverage);
}
