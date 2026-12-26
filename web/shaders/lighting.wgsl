@group(1) @binding(0) var filtered:sampler;
@group(1) @binding(1) var spherical:sampler;
@group(1) @binding(2) var pcf:sampler_comparison;
@group(1) @binding(3) var sky:texture_2d<f32>;
@group(1) @binding(4) var twilight:texture_2d<f32>;
@group(1) @binding(5) var streets:texture_2d<f32>;
@group(1) @binding(6) var ground:texture_2d<f32>;
@group(1) @binding(7) var shore:texture_2d<f32>;
@group(1) @binding(8) var probes:texture_2d<f32>;
@group(2) @binding(0) var depthMap:texture_depth_2d;
@group(2) @binding(1) var colourMap:texture_2d<f32>;
@group(2) @binding(2) var normalMap:texture_2d<f32>;
@group(2) @binding(3) var shadows:texture_depth_2d_array;
@group(2) @binding(4) var reflection:texture_2d<f32>;
@group(2) @binding(5) var mirrorDepth:texture_depth_2d;

// Blue-sky camera exposure from Pearl.metal. Five taps over the camera's
// ten metre neighbourhood, evaluated at the three full-screen vertices.
// Flat interpolation keeps a constant exposure across the windscreen.
struct MeteredVertex {
    @builtin(position) position:vec4f,
    @location(0) @interpolate(flat) exposure:vec2f,
}
fn streetExposure()->vec2f {
    if(scene.mode.z<.5 || scene.mode.y>.5 || night() || scene.sun.y<=.19) {return vec2f(0.);}
    let extent=vec2f(7837.5,5706.25);
    let local=scene.cam.eye.xz+vec2f(4200,3400);
    let edge=min(local,extent-local);
    let noon=smoothstep(.19,.36,scene.sun.y)*smoothstep(0.,5.,min(edge.x,edge.y));
    let uv=local/extent;
    let a=vec2f(5.)/extent;
    let b=vec2f(a.x,-a.y);
    let room=textureSampleLevel(streets,filtered,uv,0.)*.36+.16*(
        textureSampleLevel(streets,filtered,uv+a,0.)+textureSampleLevel(streets,filtered,uv-a,0.)
       +textureSampleLevel(streets,filtered,uv+b,0.)+textureSampleLevel(streets,filtered,uv-b,0.));
    let height=room.b*510.;
    let belowRoof=1.-smoothstep(height*.38,max(height,3.),scene.cam.eye.y);
    let enclosed=1.-smoothstep(8.,28.,room.a*32.);
    return vec2f(noon,noon*belowRoof*enclosed*(1.-smoothstep(.51,.92,room.r)));
}
@vertex fn meteredScreen(@builtin(vertex_index) i:u32)->MeteredVertex {
    let uv=vec2f(f32((i<<1u)&2u),f32(i&2u));
    return MeteredVertex(vec4f(uv*2.-1.,0.,1.),streetExposure());
}

// Marine haze, including the lower-density dawn setting. See Haze.metal.h.
fn marineDust()->f32 {
    return scene.mode.y*.69*mix(.52,1.,smoothstep(.04,.33,scene.sun.y));
}
fn skyLight(r:vec3f)->vec3f {
    let sun=scene.sun.xyz;
    let alt=max(0.,r.y);
    let h=exp(-alt*8.);
    if(night()) {return mix(vec3f(.002,.006,.022),vec3f(.054,.052,.079),h);}
    let az=atan2(r.z,r.x)-atan2(sun.z,sun.x);
    let elev=asin(saturate(alt));
    let angle=asin(sun.y);
    let mu=max(0.,dot(sun,r));
    var air:vec3f;
    if(sun.y<.3) {
        let a=select(.1308+(elev-angle)*1.44/(1.571-angle),elev*.1308/angle,elev<angle);
        let photo=textureSampleLevel(twilight,spherical,vec2f(.5+(az+1.286)/6.28318,1.-a/1.5708),0.).rgb;
        let glow=mix(vec3f(1.12,.66,.41),vec3f(2.35,1.07,.52),pow(mu,8.));
        air=mix(min(vec3f(1.),photo)*vec3f(6.55,5.17,4.27),glow,.60*h);
    } else {
        let a=select(.713+(elev-angle)*.858/(1.571-angle),elev*.713/angle,elev<angle);
        let hdr=textureSampleLevel(sky,spherical,vec2f(.5+(az+.6305)/6.28318,.5-a/PI),0.).rgb;
        var blue=vec3f(.046,.144,.408)+min(hdr*vec3f(5.4,6.8,10.7),vec3f(1.48));
        if(scene.mode.z<.5) {
            // Separate cloud cover from illumination in the CC0 cirrus panorama.
            let coord=vec2f(az*.15915494+.56047023,1.-elev*.63662);
            let wisps=textureSampleLevel(twilight,spherical,coord,.0).rgb;
            let ratio=mix(.645,wisps.r/max(.0001,wisps.b),smoothstep(.012,.09,coord.y));
            let lobe=pow(mu,7.);
            let layer=pow(smoothstep(.42+.15*lobe,1.01+.21*lobe,ratio),1.44);
            let cloud=blue*vec3f(.58,.69,.72)+layer*vec3f(.92,.97,1.05);
            blue=mix(blue,cloud,.79*smoothstep(.015,.255,alt));
        } else {blue=vec3f(.038,.22,.58)+vec3f(.14,.18,.15)*(1.-alt);}
        air=mix(blue,vec3f(1.74,1.67,1.78),exp(-alt*10.));
    }
    air+=vec3f(1.,.82,.51)*(.028/(1.014-mu)+10.*smoothstep(.99991,.99998,mu));
    if(scene.mode.y>.5) {
        let warm=1.-smoothstep(.05,.32,sun.y);
        let veil=mix(vec3f(2.05,1.96,1.78),vec3f(1.38,.8,.51),warm)*mix(.66,1.,exp(-alt*1.9));
        air=mix(air,veil,marineDust());
    }
    return air;
}
fn atmosphere(light:vec3f,distanceToEye:f32,r:vec3f)->vec3f {
    // The dense marine layer stays close to the water. A steep ray from
    // above it only traverses the layer on its final approach to the ground.
    let height=scene.cam.eye.y;
    let downward=smoothstep(.025,.35,-r.y);
    let path=mix(1.,.19,smoothstep(120.,1550.,height)*downward);
    if(night()) {
        return mix(light,vec3f(.035,.04,.07),1.-exp(-max(distanceToEye-12.,0.)*.00057*path));
    }
    let d=distanceToEye;
    let dust=marineDust();
    let low=1.-smoothstep(.05,.32,scene.sun.y);
    let halo=pow(saturate(dot(r,scene.sun.xyz)),8.);
    let clearDay=(1.-step(.001,dust))*smoothstep(.19,.36,scene.sun.y);
    var density=(.000285+.000262*exp(-abs(r.y)*8.))*mix(1.,.55,smoothstep(25.,220.,height));
    density*=mix(1.,mix(.284,.95,smoothstep(510.,1800.,d)),clearDay);
    density*=(1.+1.15*dust)*(1.+low*(.46+1.51*halo));
    density*=mix(path,1.,dust*.55);
    let depth=density*max(d-9.,0.)*smoothstep(1.,118.,d);
    // The compressed panorama has a soft horizon. Use its mean radiance
    // in the near field and sample the true azimuth at the seaward rim.
    var air=(vec3f(.37,.407,.476)+.082*halo)*mix(1.,.69,smoothstep(80.,330.,height));
    air=mix(air,vec3f(.703,.666,.58),dust*.53);
    air=mix(air,mix(vec3f(.401,.309,.252),vec3f(1.7,.883,.36),halo),low);
    if(d>4300.) {air=mix(air,skyLight(normalize(vec3f(r.x,.0001,r.z))),.95*smoothstep(4300.,15700.,d));}
    return mix(light,air,1.-exp(-depth));
}
fn sampleMap(j:u32,p:vec3f,n:vec3f,nl:f32)->f32 {
    let map=scene.cached[j];
    let resolution=f32(textureDimensions(shadows).x);
    let metres=max(map.size.y,map.size.z)*2048./resolution;
    let bias=n*(.38+1.04*(1.-nl))*metres;
    let q=sunProjection(p+scene.offsets[j].xyz+bias,map);
    if(max(abs(q.x),abs(q.y))>.998 || q.z<=0. || q.z>=1.) {return 1.;}
    let st=.5+vec2f(.5,-.5)*q.xy;
    let d=q.z-(.18+.6*(1.-nl))*metres/map.size.w;
    if(j==2 || scene.mode.w==0.){return textureSampleCompareLevel(shadows,pcf,st,j,d);}
    let delta=vec2f(.86,.36)/resolution;
    let perpendicular=vec2f(-delta.y,delta.x);
    var total=textureSampleCompareLevel(shadows,pcf,st+delta,j,d);
    total+=textureSampleCompareLevel(shadows,pcf,st-delta,j,d);
    total+=textureSampleCompareLevel(shadows,pcf,st+perpendicular,j,d);
    total+=textureSampleCompareLevel(shadows,pcf,st-perpendicular,j,d);
    return total*.25;
}
fn sunlight(p:vec3f,n:vec3f,nl:f32,z:f32)->f32 {
    let count=u32(scene.settings.x);
    let j=select(select(2u,1u,z<scene.cached[1].size.x),0u,z<scene.cached[0].size.x);
    if(j>=count){return 1.;}
    var shade=sampleMap(j,p,n,nl);
    let fade=smoothstep(.86,1.,z/scene.cached[j].size.x);
    if(fade>0.) {
        var next=1.;
        if(j+1<count){next=sampleMap(j+1,p,n,nl);}
        shade=mix(shade,next,fade);
    }
    return shade;
}
// Estimate how far inside the lit crown the receiver lies. The shadow
// texture includes the same wind and alpha cutouts as the visible leaves.
// Average extinction (not the occluder positions) across small sky gaps.
fn canopyTransmission(p:vec3f,z:f32,shade:f32)->f32 {
    if(scene.mode.w==0. || z>90.) {return .18+.82*shade;}
    let j=select(1u,0u,z<scene.cached[0].size.x);
    let map=scene.cached[j];
    let q=sunProjection(p+scene.offsets[j].xyz,map);
    if(max(abs(q.x),abs(q.y))>.995 || q.z<=0. || q.z>=1.) {return shade;}
    let size=vec2f(textureDimensions(shadows));
    let st=(.5+vec2f(.5,-.5)*q.xy)*size-.5;
    let b=vec2i(floor(st));
    let d=vec4f(textureLoad(shadows,b,j,0),textureLoad(shadows,b+vec2i(1,0),j,0),
                textureLoad(shadows,b+vec2i(0,1),j,0),textureLoad(shadows,b+vec2i(1),j,0));
    let delta=max(vec4f(0.),(vec4f(q.z)-d)*map.size.w-.028);
    let light=exp2(-1.85*min(delta,vec4f(5.)));
    let f=fract(st);
    let through=mix(mix(light.x,light.y,f.x),mix(light.z,light.w,f.x),f.y);
    return mix(through,.18+.82*shade,smoothstep(56.,90.,z));
}
fn eyeDepth(pixel:vec2i)->f32 {
    return scene.cam.forward.w/max(textureLoad(depthMap,pixel,0),1.e-7);
}
fn visibility(p:vec3f,n:vec3f,z:f32,uv:vec2f)->vec2f {
    if(z>120. || z<.26){return vec2f(1.);}
    let radius=clamp(.41+z*.025,.41,1.55);
    let pixels=clamp(scene.viewport.y*radius/(2.*scene.cam.up.w*z),3.,104.);
    let angle=hash(floor(uv*scene.viewport.xy))*6.2831+scene.settings.w*2.39;
    var axis=vec2f(cos(angle),sin(angle));
    var sum=0.;
    let taps=select(select(13,9,scene.mode.w==1.),5,scene.mode.w==0.);
    for(var i=0;i<taps;i++) {
        axis=mat2x2f(-.7374,.6755,-.6755,-.7374)*axis;
        let f=(.55+f32(i))/f32(taps);
        let loc=uv+round(axis*(1.5+pixels*f*f))*scene.viewport.zw;
        let d=eyeDepth(vec2i(loc*scene.viewport.xy));
        let diff=rayAt(loc)*d-p;
        let len=length(diff);
        let cosine=max(0.,dot(diff,n)/max(.0001,len)-.11);
        sum+=cosine*(1.-smoothstep(.04,radius,len))*smoothstep(.003,.019,len);
    }
    let ao=1.-min(.76,2.7*sum/f32(taps))*(1.-smoothstep(54.,120.,z));
    // Short, depth-aware secondary trace for railings, drain edges and foliage.
    var contact=1.;
    if(scene.mode.w>0. && z<36. && !night() && dot(n,scene.sun.xyz)>.02) {
        let stepSize=max(.033,z*.0026);
        for(var i=1;i<=6;i++) {
            let samplePoint=p+n*stepSize*.63+scene.sun.xyz*(f32(i)*stepSize);
            let screenPos=project(samplePoint,scene.cam,scene.jitter.xy);
            let diff=screenPos.z-eyeDepth(vec2i(screenPos.xy*scene.viewport.xy));
            if(diff>.012 && diff<stepSize*1.64){contact=.32+.68*smoothstep(14.,36.,z);break;}
        }
    }
    return vec2f(ao,contact);
}
fn tyres(p:vec3f)->f32 {
    var shade=1.;
    for(var i=0u;i<u32(scene.counts.x);i++) {
        let car=scene.cars[i];
        let v=p-car.position.xyz;
        if(dot(v,v)>17.){continue;}
        let x=abs(dot(v.xz,car.basis.xy));
        let z=dot(v.xz,vec2f(-car.basis.y,car.basis.x));
        let height=abs(v.y+z*car.basis.w);
        if(height>.29){continue;}
        let edge=abs(vec2f(x,z))-vec2f(car.position.w,car.basis.z);
        let dist=length(max(edge,vec2f(0)))+min(max(edge.x,edge.y),0.);
        let body=smoothstep(-.52,.46,dist);
        let radial=vec2f(x-car.axles.x,min(abs(z-car.axles.y),abs(z-car.axles.z)));
        let tyre=smoothstep(.09,.39,length(radial*vec2f(1.14,.92)));
        shade=min(shade,mix(max(.055,tyre*(.14+.86*body)),1.,smoothstep(.09,.29,height)));
    }
    return shade;
}
fn ambient(p:vec3f,n:vec3f,m:u32)->vec3f {
    let w=p+scene.cam.eye.xyz;
    let st=(w.xz+vec2f(4200,3400))/vec2f(7837.5,5706.25);
    let field=textureSampleLevel(streets,filtered,st,0.);
    let ceiling=field.b*510.;
    let weight=(1.-smoothstep(.65*ceiling,max(ceiling,2.),w.y))*smoothstep(0.,.5,n.y)*step(.01,ceiling);
    let street=vec3f(field.r*mix(.92,1.,smoothstep(.0,.25,field.a)))+vec3f(.78,.67,.55)*field.g;
    var visible=mix(vec3f(1),street,weight);
    if(m<=Tile || m==RoadMark) {
        let g=textureSampleLevel(ground,filtered,(w.xz+vec2f(2700,1640))/vec2f(6250,3340),0.).rg;
        let grade=-12.+(255.*g.y-1.)*.125;
        let coverage=smoothstep(.35,.8,n.y)*(1.-smoothstep(.35,1.1,abs(w.y-grade)))*step(.004,g.y);
        visible*=mix(1.,g.r,.84*coverage);
    }
    return visible;
}
// Intersect the reflected ray with a finite street volume. Rays leave
// a bonnet and a shop window at different positions inside the same room.
// As the hit approaches the proxy wall ease back to the uncorrected ray.
fn roomRay(ray:vec3f,p:vec3f,probe:vec4f,span:f32,height:f32)->vec3f {
    let pos=p-probe.xyz;
    let side=max(abs(pos.x),abs(pos.z));
    let valid=(1.-smoothstep(span*.64,span,side))*(1.-smoothstep(18.,38.,probe.w))
              *(1.-smoothstep(height*.75,height,pos.y))*smoothstep(-1.85,-1.22,pos.y);
    if(valid<=0.) {return ray;}
    let wall=select(vec3f(-span,-1.65,-span),vec3f(span,height,span),ray>vec3f(0.));
    let t=abs(wall-pos)/max(vec3f(.0001),abs(ray));
    let hit=pos+ray*min(t.x,min(t.y,t.z));
    return normalize(mix(ray,normalize(hit),.9*valid));
}
fn environment(r:vec3f,p:vec3f,rough:f32)->vec3f {
    var env=vec3f(.136,.11,.097);
    if(r.y>-.14){env=mix(env,skyLight(r)*.74,smoothstep(-.14,.10,r.y));}
    if(night()){return env*.27;}
    let fade=1.-smoothstep(12.,38.,length(p));
    if(fade<=0. || scene.sun.x<.80 || scene.sun.y<.31){return env;}
    var correction=vec3f(0);
    let room=textureSampleLevel(streets,filtered,(scene.cam.eye.xz+vec2f(4200,3400))/vec2f(7837.5,5706.25),0.);
    let span=clamp(room.a*38.+3.,11.,38.);
    let height=clamp(room.b*510.,12.,85.);
    let size=vec2f(textureDimensions(probes));
    for(var i=0;i<4;i++) {
        let tile=scene.probes[i];
        if(tile.z<=0.){continue;}
        var d=r;
        if(scene.mode.w>0.) {d=roomRay(r,p,scene.probeOrigins[i],span,height);}
        let at=vec2f(fract(atan2(d.z,d.x)/6.283185+.5),acos(clamp(d.y,-1.,1.))/PI);
        let uv=tile.xy+at*vec2f(128.,64.);
        var col=textureSampleLevel(probes,filtered,uv/size,0.);
        if(rough>.12 && scene.mode.w==2.) {
            // Stay within this probe's one-pixel guard ring.
            let spread=min(1.,rough*3.2);
            let a=vec2f(spread,0.);
            let b=vec2f(0.,spread);
            let near=tile.xy-.5;
            let far=tile.xy+vec2f(128.5,64.5);
            let blurred=textureSampleLevel(probes,filtered,clamp(uv+a,near,far)/size,0.)
                       +textureSampleLevel(probes,filtered,clamp(uv-a,near,far)/size,0.)
                       +textureSampleLevel(probes,filtered,clamp(uv+b,near,far)/size,0.)
                       +textureSampleLevel(probes,filtered,clamp(uv-b,near,far)/size,0.);
            col=mix(col,blurred*.25,spread*.67);
        }
        correction+=(col.rgb*4.-env*col.a)*tile.z;
    }
    return max(vec3f(0.),env+correction*fade*(1.-.4*rough));
}
// WaterOptics.metal.h, adapted for deferred shading. Shadow updates
// and temporal jitter have no influence on the phase of the waves.
// Filter each mode by the projected pixel footprint, including at grazing angles.
fn band(p:vec2f, dx:vec2f, dy:vec2f, t:f32, kx:vec4f, kz:vec4f, phase:vec4f, steep:vec4f)->vec2f {
    let k=sqrt(kx*kx+kz*kz);
    let omega=sqrt(k*(9.81+.000073*k*k));
    let angle=kx*p.x+kz*p.y-omega*t+phase;
    let span=max(abs(kx*dx.x+kz*dx.y),abs(kx*dy.x+kz*dy.y));
    let low=1.-smoothstep(vec4f(.65),vec4f(3.1),span);
    let slope=(steep/k)*low*cos(angle);
    return vec2f(dot(slope,kx),dot(slope,kz));
}
fn waveNormal(st:vec2f,eyeRay:vec3f,z:f32,shelter:f32)->vec3f {
    let wind=vec2f(-.6603,.751);
    let across=vec2f(-wind.y,wind.x);
    let basis=transpose(mat2x2f(wind,across));
    let p=basis*st;
    let t=scene.cam.eye.w;
    let r=eyeRay.xz/min(-.018,eyeRay.y);
    let x=scene.cam.right; let y=scene.cam.up;
    let dx=basis*(x.xz-r*x.y)*(2.*z*x.w*scene.viewport.z);
    let dy=basis*(y.xz-r*y.y)*(2.*z*y.w*scene.viewport.w);
    let gust=vec2f(noise(p*.0093-vec2f(.007,.001)*t),noise(p.yx*.0051+t*.002))-.5;
    let group=vec2f(noise(p.yx*.0317-t*.006), noise(p*.0581+t*.004))-.5;
    let breeze=saturate(.53+1.65*gust.x+.82*group.x);
    let chop=saturate(.42+1.7*group.y+1.15*gust.y);
    let bend=gust.x*vec4f(3.1,-2.7,4.3,1.7)+gust.y*vec4f(-1.5,2.7,2.3,-3.4)+vec4f(.2,3.1,1.4,5.2);
    var curl=group.x*vec4f(3.4,6.7,-4.6,-5.3)+bend.wxyz;
    let low=band(p,dx,dy,t,vec4f(1.56,2.75,-1.32,4.37),vec4f(.55,-1.21,3.91,.73),bend,vec4f(2.1,2.4,1.7,1.9));
    var slope=low*(.81+.39*breeze);
    if(z<520. && scene.mode.w>.5) {
        let mid=band(p,dx,dy,t,vec4f(6.91,9.47,4.26,14.67),vec4f(-2.8,3.2,-10.21,-.71),curl,vec4f(2.3,2.1,1.8,1.96));
        slope+=mid*(.57+.91*breeze);
        if(z<127.) {
            curl+=group.y*vec4f(1.7,-1.3,2.1,-2.6);
            let short=band(p,dx,dy,t,vec4f(19.8,25.2,36.8,48.7),vec4f(6.4,-13.6,2.8,21.1),bend.yzwx+curl,vec4f(1.62,1.71,1.33,1.19));
            let cap=band(p,dx,dy,t,vec4f(66.1,91.3,127.5,187.1),vec4f(-12.3,36.5,-43.4,13.4),curl.zwxy-bend,vec4f(1.,.78,.65,.39));
            slope+=(short+cap*(.31+1.25*chop))*(.25+breeze+chop)*mix(1.25,.58,shelter);
        }
    }
    slope*=mix(.0051,.00152,shelter);
    let tilt=slope.x*wind+slope.y*across;
    return normalize(vec3f(tilt.x,1.,tilt.y));
}
// Exact unpolarised air/water Fresnel.
fn waterFresnel(c:f32)->f32 {
    let g=sqrt(1.333*1.333-1.+c*c);
    let rs=(c-g)/(c+g);
    let rp=(1.333*1.333*c-g)/(1.333*1.333*c+g);
    return .5*(rs*rs+rp*rp);
}
fn mirrorDepthRatio(st:vec2f,z:f32)->f32 {
    let size=vec2i(textureDimensions(mirrorDepth));
    let ix=clamp(vec2i(st*vec2f(size)),vec2i(0),size-1);
    return z*textureLoad(mirrorDepth,ix,0)/scene.cam.forward.w;
}
fn waterLight(p:vec3f,ray:vec3f,z:f32,uv:vec2f)->vec3f {
    let st=p.xz+scene.cam.eye.xz;
    let extent=vec2f(7864.32,5734.4);
    let coast=(st+vec2f(4220,3420))/extent;
    let distance=length(max(max(-coast,coast-1.),vec2f(0.))*extent);
    let guide=textureSampleLevel(shore,filtered,coast,0.).rg*(1.-smoothstep(0.,800.,distance));
    let shelter=guide.g;
    let n=waveNormal(st,ray,z,shelter);
    let r=reflect(ray,n);
    let nv=saturate(abs(dot(n,ray)));
    let fresnel=waterFresnel(nv);
    var reflected=skyLight(r);
    if(scene.settings.y>.5) {
        // The reflected frustum has a 12% guard band. Use the inverse depth
        // of the reflecting geometry to pin the reflection at the waterline.
        let flat=.5+(uv-.5)/1.12;
        let tilted=.5+(project(r*vec3f(1,-1,1),scene.cam,vec2f(0)).xy-.5)/1.12;
        let anchor=saturate(mirrorDepthRatio(flat,z));
        let at=mix(tilted,flat,anchor);
        let s=textureSampleLevel(reflection,filtered,at,0.);
        let rejected=smoothstep(1.002,1.04,mirrorDepthRatio(at,z));
        let valid=(1.-rejected)*s.a;
        let fade=1.-smoothstep(384.,546.,z);
        let result=pow(s.rgb/max(.11,s.a),vec3f(2.12));
        reflected=mix(reflected,result,valid*fade);
    }
    let sun=scene.sun.xyz;
    var light=1.;
    if(!night()){light=sunlight(p,vec3f(0,1,0),max(.0,sun.y),z);}
    let grain=noise(st*.015);
    let plume=noise(st*vec2f(.003,.005)+grain*.08);
    let shelf=saturate(guide.r+(plume-.5)*.22+(grain-.5)*.065);
    var sea=mix(vec3f(.0035,.102,.176),vec3f(.006,.162,.182),smoothstep(0.,.36,shelf));
    sea=mix(sea,vec3f(.020,.280,.236),smoothstep(.30,.72,shelf));
    sea=mix(sea,vec3f(.110,.394,.343),smoothstep(.7,1.,shelf));
    sea=mix(sea,vec3f(.008,.167,.165),shelter);
    let direct=smoothstep(.04,.72,sun.y);
    sea*=(.83+.25*grain+.09*noise(st*.093))*mix(.46+.31*direct,1.,light);
    sea*=select(.35+direct*.84,.047,night());
    let aerial=smoothstep(40.,530.,scene.cam.eye.y);
    sea*=mix(vec3f(1.),vec3f(.68,.66,.74),aerial);
    let base=mix(sea,reflected,fresnel);
    if(night()) {return base;}
    let h=normalize(sun-ray);
    let slope=max(.001,pow(saturate(dot(n,h)),2.));
    let footprint=2.*scene.cam.up.w*z*scene.viewport.w/max(.018,-ray.y);
    let variance=.000013+mix(.000136,.000039,shelter)*smoothstep(.006,.34,footprint);
    let d=exp((slope-1.)/(variance*slope))/(variance*slope*slope);
    let nl=saturate(dot(n,sun));
    let guard=nl*sqrt(nv*nv*(1.-variance)+variance)+nv*sqrt(nl*nl*(1.-variance)+variance);
    let spec=waterFresnel(saturate(-dot(ray,h)))*(.5*d/max(.0001,guard));
    let glint=spec/(1.+spec/mix(48.,4.5,aerial));
    let warmth=1.-smoothstep(.1,.32,sun.y);
    return base+mix(vec3f(1.,.92,.83),vec3f(1.,.65,.27),warmth)*glint*light;
}
// NightTypes.h and indexNightLights share this packed layout with WebGL.
// Each 12 m cell lists every lamp whose influence disc touches that cell.
struct CityLights {
    origin:vec4f,
    extent:vec2u, lampCount:u32, indices:u32,
    data:array<u32>
}
@group(2) @binding(6) var<storage, read> city:CityLights;
fn packets(at:u32)->vec4f {
    return bitcast<vec4f>(vec4u(city.data[at],city.data[at+1],city.data[at+2],city.data[at+3]));
}
fn nightShadow(p:vec3f,n:vec3f,d:vec3f)->f32 {
    if(scene.mode.w<.5 || n.y<.40 || dot(p,p)>4200.){return 1.;}
    let run=length(d.xz);
    if(run<.42 || d.y<.08){return 1.;}
    let m=scene.cached[0];
    let start=sunProjection(p+scene.offsets[0].xyz+n*.045,m);
    let slope=vec3f(dot(m.u.xyz,d),dot(m.v.xyz,d),dot(m.z.xyz,d));
    let span=min(.77,min(5.6,run-.42)/run);
    var blocked=0.;
    for(var i=1;i<=9;i++){
        let at=start+slope*(span*f32(i*i)/81.);
        if(any(abs(at.xy)>vec2f(.989))){break;}
        let v=textureSampleCompareLevel(shadows,pcf,.5+vec2f(.5,-.5)*at.xy,0,at.z-.0012);
        blocked=max(blocked,1.-v);
    }
    return 1.-.68*blocked*(1.-smoothstep(.72,.985,max(abs(start.x),abs(start.y))));
}
struct Pool { diffuse:vec3f, specular:vec3f }
fn streetLights(p:vec3f,n:vec3f,m:u32,rough:f32)->Pool {
    let world=p+scene.cam.eye.xyz;
    let cell=floor((world.xz-city.origin.xy)*city.origin.z);
    var light=Pool(vec3f(0),vec3f(0));
    if(any(cell<vec2f(0)) || any(cell>=vec2f(city.extent)) || world.y>64.){return light;}
    let index=(u32(cell.y)*city.extent.x+u32(cell.x))*2u;
    let ranges=city.extent.x*city.extent.y*2u;
    let start=city.data[index]+ranges;
    let count=city.data[index+1];
    let viewDir=-normalize(p);
    var best=.0;var total=.0001;
    var key=vec3f(0);
    let glossy=m==Paint||m==Glass||m==Chrome;
    let power=select(22.,110.,glossy);
    let shine=select(select(.019,.0022,rough>.58),.132,glossy);
    for(var i=0u;i<count;i++) {
        let lamp=ranges+city.indices+city.data[start+i]*8u;
        let head=packets(lamp);
        let d=head.xyz-world;
        let r2=dot(d.xz,d.xz);
        if(r2>=head.w*head.w){continue;}
        let energy=packets(lamp+4);
        let h=energy.w;
        let fade=1.-r2/(head.w*head.w);
        let down=smoothstep(-.81*h,.21*h,d.y);
        let falloff=fade*fade*(.075+.925*down)/(dot(d,d)+.145*h*h);
        let rand=hash(floor(head.xz*2.));
        let tint=select(vec3f(1.,.84,.64),vec3f(.76,1.,1.81),h>5.6 && rand<.19);
        let strength=energy.rgb*tint*((1.36+.32*fract(23.*rand))*falloff);
        let dir=d*inverseSqrt(max(.0001,dot(d,d)));
        let facing=saturate(dot(n,dir));
        let delta=strength*facing;
        light.diffuse+=delta;
        if(facing>.01 && scene.mode.w>0.) {
            let highlight=pow(saturate(dot(n,normalize(dir+viewDir))),power);
            light.specular+=strength*(shine*highlight);
        }
        total+=delta.r;
        if(delta.r>best){best=delta.r;key=d;}
    }
    let shade=mix(1.,nightShadow(p,n,key),best/total);
    return Pool(light.diffuse*shade,light.specular*shade);
}
fn nightLight(base:vec3f,p:vec3f,n:vec3f,m:u32,code:u32,ao:f32,rough:f32)->vec3f {
    let w=p+scene.cam.eye.xyz;
    let pool=streetLights(p,n,m,rough);
    let room=(code&64u)!=0u;
    var ambientLight=vec3f(.039,.052,.089)*(.68+.32*n.y)+vec3f(.033,.023,.014)*(.73-.44*n.y);
    if(m==RoadMark){ambientLight+=vec3f(.082,.085,.092);}
    if(m==Asphalt){ambientLight+=vec3f(.023,.028,.041);}
    if(m==Interior){ambientLight*=.61;}
    if(m==Sign){ambientLight+=vec3f(.37,.382,.4);}
    if(m<=Tile || m==RoadMark){ambientLight*=mix(vec3f(1),ambient(p,n,m),.71);}
    var strength=1.;
    if(m==Stucco||m==Concrete||m==Stone||m==Pavers){strength=.67;}
    if(m==Facade||m==Glass){strength=.31;}
    if(m==Interior){strength=.065;}
    var glow=ambientLight+pool.diffuse*strength;
    for(var i=0u;i<u32(scene.prior.w);i++){
        let car=scene.beam[i];
        let d=w-car.head.xyz;
        let along=dot(d,car.forward.xyz);
        if(along>.04 && along<76.) {
            let x=dot(d,car.right.xyz);
            let y=dot(d,car.up.xyz);
            let spread=.95+.32*along;
            let beam=exp(-x*x/(spread*spread))*(1.-smoothstep(-.03,.05,y/(along+.5)));
            glow+=vec3f(1.,.945,.86)*beam*(3./(1.+.0035*along*along))*car.right.w*car.forward.w;
        }
        let tail=w-car.tail.xyz;
        if(dot(tail,car.forward.xyz)<0.) {
            glow+=vec3f(.36,.009,.001)*car.up.w/(1.+dot(tail,tail));
        }
    }
    var albedo=base;
    if(m==Chrome){albedo*=.075;}
    if(m==Metal){albedo*=.42;}
    if(m==Paint){albedo*=.61;}
    if(m==Glass||m==Facade){albedo*=.33;}
    var l=albedo*glow*ao+pool.specular*mix(.32,1.,ao);
    if(m==Lamp){l+=base*4.45;}
    if(room){l+=base*2.;}

    let court=w.xz-vec2f(-599.,82.);
    let inside=(1.-smoothstep(4.,32.,length(court)))*smoothstep(9.,12.,w.y)*(1.-smoothstep(17.,27.,w.y));
    let pillars=.54+.46*smoothstep(.08,.52,abs(sin(court.y*.68)));
    l+=inside*base*vec3f(1.02,.69,.35)*ao*ao*pillars;
    return l;
}
@fragment fn rearSky(@builtin(position) pixel:vec4f)->@location(0) vec4f {
    return vec4f(skyLight(normalize(rayAt(pixel.xy*scene.viewport.zw))),1.);
}
@fragment fn illuminate(screen:MeteredVertex)->@location(0) vec4f {
    let pixel=screen.position;
    let exposure=screen.exposure;
    let gain=1.+1.38*exposure.y;
    let ix=vec2i(pixel.xy);
    let uv=pixel.xy*scene.viewport.zw;
    let depth=textureLoad(depthMap,ix,0);
    let ray=rayAt(uv);
    let r=normalize(ray);
    if(depth<=0.) {return vec4f(skyLight(r)*gain,0.);}
    let z=scene.cam.forward.w/depth;
    let p=ray*z;
    let colour=textureLoad(colourMap,ix,0);
    let s=textureLoad(normalMap,ix,0);
    let code=u32(colour.a*255.+.5);
    let m=code&31;
    if(m==Water){return vec4f(atmosphere(waterLight(p,r,z,uv),length(p),r)*gain,0.);}
    let n=normalize(s.xyz*2.-1.);
    var base=select(colour.rgb/12.92,pow((colour.rgb+.055)/1.055,vec3f(2.4)),colour.rgb>vec3f(.04045));
    if(m==RearImage){return vec4f(2.*base,0.);}
    let iron=m==Metal && s.a>.86;
    let carGlass=m==Glass && (code&128)!=0;
    var f0=vec3f(.034);
    if(m==Chrome){f0=vec3f(.276)+.47*base;}
    if(m==Metal){f0=select(vec3f(.0165)+.70*base,vec3f(.025),iron);}
    if(m==Paint||m==Glass||m==Facade){f0=vec3f(.048);}
    if(m==Tyre||m==Interior||m==Cloth){f0=vec3f(.017);}
    let sun=scene.sun.xyz;
    let rough=s.a;
    let nv=saturate(-dot(n,r));
    var nl=saturate(dot(n,sun));
    let vis=visibility(p,n,z,uv);
    var ao=vis.x;
    let leaf=m==Leaves;
    let pane=m==Glass||m==Facade;
    let backlit=leaf && dot(n,sun)<0.;
    var shade=1.;
    if(!night()){shade=min(vis.y,sunlight(p,select(n,-n,backlit),select(nl,-dot(n,sun),backlit),z));}
    let pavement=m==Asphalt||m==Pavers||m==Concrete||m==Stone||m==RoadMark||m==Tile;
    var contact=1.;
    if(pavement && n.y>.55 && z<65.) {contact=tyres(p);}
    var light:vec3f;
    if(night()) {light=nightLight(base,p,n,m,code,ao,rough);}
    else {
        let amber=sun.y<.3;
        var indirect=mix(vec3f(.28,.238,.194),vec3f(.47,.548,.659),n.y*.5+.5);
        if(m!=Interior && m!=Facade && m!=Lamp){indirect*=ambient(p,n,m);}
        var solar=select(vec3f(3.39,2.97,2.38),vec3f(3.54,1.86,.86),amber);
        if(amber){indirect*=vec3f(.67,.69,.81);}
        let ownColour=m==Interior || m==Cloth || m==Tyre || m==Sign || m==Lamp;
        if(scene.mode.y>.5){
            let dust=marineDust();
            let sunlightTint=mix(vec3f(1.),vec3f(.78,.71,.655),dust);
            let diffuseTint=mix(vec3f(1.),vec3f(1.42,1.388,1.255),dust);
            solar*=select(sunlightTint,vec3f(luma(sunlightTint)),ownColour);
            indirect*=select(diffuseTint,vec3f(luma(diffuseTint)),ownColour);
        }
        if(m==Stucco||m==Concrete||m==Stone||m==Pavers){solar*=.55;}
        if(m==Asphalt && n.y>.6) {
            solar*=select(.716,.92,amber);
            indirect+=vec3f(.375,.357,.323)+vec3f(.27,.312,.318)*pow5(1.-nv);
            base*=vec3f(1.09,1.023,.968);
        }
        if(m==Grass) {
            base=mix(base,vec3f(luma(base)),.14);
            base*=mix(vec3f(.54,.53,.67),vec3f(.85,.81,.93),smoothstep(.07,.51,nv));
            if(scene.mode.y>.5){base*=vec3f(1.37,1.26,1.06);}
        }
        if(m==Metal){base*=select(.275,.90,iron);}
        if(m==Chrome){base*=.063;}
        if(m==Glass && !carGlass){solar*=.40;}
        if(m==Pavers){base=mix(base,vec3f(luma(base)),.18);}
        if(m==RoadMark){base*=vec3f(.81,.796,.737);}
        if(m==Interior){solar*=.365;indirect*=.79;}
        if(m==Paint){
            // The pearlescent undercoat takes its colour from the
            // grazing angle. The dielectric coat is evaluated below.
            let pearl=smoothstep(.32,.95,luma(base));
            let facing=smoothstep(.18,.75,nv);
            let tint=mix(vec3f(.89,.957,1.06),vec3f(.996,.983,.965),facing);
            base*=mix(vec3f(.64),.488*tint,pearl);
        }
        if(m==Facade){solar*=.26;}
        if(leaf) {
            let transmission=canopyTransmission(p,z,shade);
            let forward=pow(saturate(dot(r,sun)),3.);
            let back=max(0.,-dot(n,sun))*(.38+.62*forward);
            let fill=mix(vec3f(.125,.17,.106),vec3f(.67,.67,.314),sqrt(transmission));
            indirect+=fill+vec3f(.94,.73,.19)*back*transmission;
            solar*=mix(vec3f(1.08,1.02,.93),vec3f(1.38,1.23,.84),transmission);
            base=mix(base,vec3f(luma(base)),.16);
            base*=mix(vec3f(1.),vec3f(1.48,1.30,1.09),marineDust());
            nl+=back*.73;
        }
        var direct=solar*(nl*mix(.019,1.,shade));
        if(exposure.x>0. && !ownColour && !iron) {
            let wall=1.-smoothstep(.21,.91,abs(n.y));
            indirect*=1.-.34*exposure.x*(1.-exposure.y)*wall;
            if(leaf||m==Grass||m==Bark){indirect*=1.-.32*exposure.x;}
            if(m==Asphalt){indirect*=1.+.17*exposure.x;}
            let open=exposure.x*(1.-exposure.y)*smoothstep(.59,.96,n.y);
            let warm=open*smoothstep(.26,.425,sun.y)*(1.-smoothstep(.425,.59,sun.y));
            if(m==Asphalt){
                let road=warm*(1.+.19*smoothstep(.09,.35,nv));
                direct*=1.+road*vec3f(1.3,1.10,1.09);
                indirect*=1.+road*vec3f(.49,.38,.40);
            } else if(m==Grass) {
                direct*=1.+warm*vec3f(.78,.65,.68);
                indirect*=1.+warm*vec3f(1.65,1.49,1.46);
            }
        }
        light=base*(indirect*ao+direct*mix(.47,1.,ao));
        if(m==Interior && (code&32)!=0 && z<2.8) {
            // A broad return of the windscreen and side windows in
            // semi-matte leather. The reflected direction is in cabin
            // space so the lobe follows the brow while looking around.
            let reflected=reflect(r,n);
            let front=max(0.,-dot(reflected,scene.pane.z.xyz));
            let side=abs(dot(reflected,scene.pane.x.xyz));
            let up=dot(reflected,scene.pane.y.xyz);
            let window=smoothstep(-.16,.56,up+.49*front+.25*side);
            let sheen=.0048+.041*pow5(1.-nv)+.0085*max(0.,n.y);
            let source=mix(vec3f(.73,.66,.58),vec3f(.71,.834,1.),window);
            light+=source*ao*sheen*(.28+.72*window)*clamp(1.92-1.8*rough,.45,1.2);
        }
        if(m==Lamp){light+=base*.65;}
        // GGX highlights, Smith visibility and dielectric Fresnel.
        if(nl>.0 && rough<.84) {
            let halfway=normalize(sun-r);
            let nh=saturate(dot(n,halfway));
            let vh=saturate(dot(-r,halfway));
            let a=max(.022,rough*rough);
            let den=nh*nh*(a*a-1.)+1.;
            let distribution=a*a/(PI*den*den);
            let smith=.5/max(.001,mix(2.*nl*nv,nl+nv,a));
            let fresnel=mix(f0,vec3f(1.),pow5(1.-vh));
            let guard=select(select(.90,.14,leaf||m==Asphalt),.53,pavement && m!=Asphalt);
            light+=solar*shade*nl*guard*min(vec3f(4.),distribution*smith*fresnel);
        }
    }
    var coat=0.;
    if(pane || m==Chrome || m==Paint || (m==Metal&&rough<.6)) {
        let env=environment(reflect(r,n),p,rough);
        let grazing=pow5(1.-nv);
        var f=mix(f0,vec3f(1.-rough*.62),grazing);
        if(m==Paint){f=2.*f/(1.+f);}
        if(m==Glass){f*=select(.91,.73,carGlass);}
        if(m==Facade){f*=.73;}
        if(m==Metal){f*=.79;}
        coat=luma(f);
        light=mix(light,env*ao,f);
    }
    if((m==Asphalt||m==Concrete) && rough<.49 && !night()){
        let weight=1.-smoothstep(.16,.49,rough);
        coat=.76*weight*waterFresnel(nv);
        let skyFilm=min(skyLight(reflect(r,n)),vec3f(1.18));
        light=mix(light,.73*skyFilm,coat);
    }
    return vec4f(atmosphere(light*contact,length(p),r)*gain,coat);
}
