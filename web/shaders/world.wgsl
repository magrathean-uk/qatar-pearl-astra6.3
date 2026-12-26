@group(1) @binding(0) var tileSampler:sampler;
@group(1) @binding(1) var tiles:texture_2d_array<f32>;
@group(1) @binding(2) var normalTiles:texture_2d_array<f32>;
@group(1) @binding(3) var sheets:texture_2d_array<f32>;
@group(1) @binding(4) var signs:texture_2d<f32>;
@group(1) @binding(5) var atlasSampler:sampler;
@group(1) @binding(6) var aggregate:texture_2d<f32>;
@group(2) @binding(0) var cabinImages:texture_2d_array<f32>;
override cascade:u32=0u;

struct Vertex {
    @location(0) p:vec3f, @location(1) uv:vec2f, @location(2) info:vec4u,
    @location(3) rgbm:vec4u, @location(4) x:vec4f, @location(5) y:vec4f,
    @location(6) z:vec4f, @location(7) tint:vec4f,
}
struct Surface {
    @builtin(position) clip:vec4f,
    @location(0) p:vec3f, @location(1) n:vec3f, @location(2) uv:vec2f,
    @location(3) colour:vec4f, @location(4) @interpolate(flat) mat:u32,
    @location(5) @interpolate(flat) bank:u32,
    @location(6) @interpolate(flat) vehicle:u32,
    @location(7) @interpolate(flat) cabinEye:vec3f,
    @location(8) @interpolate(flat) address:u32,
}
struct AnimatedVertex {p:vec3f,n:vec3f,colour:vec3f}
fn animated(v:Vertex)->AnimatedVertex {
    var p=mat3x3f(v.x.xyz,v.y.xyz,v.z.xyz)*v.p+vec3f(v.x.w,v.y.w,v.z.w);
    var normal=vec3f(vec3i(v.info.xyz<<vec3u(24))>>vec3u(24))/127.;
    var rgb=vec3f(v.rgbm.xyz)/255.;
    if(v.rgbm.w==Leaves) {
        p+=breeze(p,vec3f(v.x.w,v.y.w,v.z.w),v.uv);
    } else if(v.rgbm.w==Paint && v.tint.w>=.5 && v.uv.x>=3296. && v.uv.y<= -3300. && v.uv.y> -3492.) {
        let eye=scene.cam.eye.xyz;
        let water=waterMotion(v.uv,p+eye,vec3f(v.x.w,v.y.w,v.z.w)+eye,v.x.xz,normal,rgb);
        p+=mat3x3f(v.x.xyz,v.y.xyz,v.z.xyz)*water.offset;
        normal+=water.tilt;
        rgb=water.colour;
    }
    return AnimatedVertex(p,normal,rgb);
}
fn worldVertex(v:Vertex, reflected:bool)->Surface {
    let m=v.rgbm.w;
    let point=animated(v);
    let p=point.p;
    let basis=mat3x3f(v.x.xyz,v.y.xyz,v.z.xyz);
    let scale2=vec3f(dot(v.x.xyz,v.x.xyz),dot(v.y.xyz,v.y.xyz),dot(v.z.xyz,v.z.xyz));
    let n=normalize(basis*(point.n/max(scale2,vec3f(1.e-12))));
    var col=vec4f(point.colour*v.tint.rgb,f32(v.info.w)/255.);
    var cabinEye=vec3f(0.);
    if(m==Glass && v.uv.x>=1024. && v.uv.x<=1104.) {
        // Reuse the colour interpolator for the true point on the pane.
        // Invert the orthogonal car transform once at the vertex.
        col=vec4f(v.p,col.a);
        cabinEye=(-vec3f(v.x.w,v.y.w,v.z.w)*basis)/max(scale2,vec3f(1.e-12));
    }
    var bank=u32(max(0.,v.tint.w));
    if(m==Facade && bank>=2 && v.uv.y>=.5 && v.uv.y<=1. && v.uv.x>=0. && v.uv.x<=1.) {
        let pair=bank-2;
        let right=select(v.uv.x>=.5,v.p.x>=0.,(pair&65536u)!=0);
        let index=(pair>>select(0u,4u,right))&15u;
        let seed=((pair>>8u)^select(0u,173u,right))&255u;
        let foot=vec2f(v.x.w,v.z.w)+scene.cam.eye.xz;
        bank=2+index+seed*16u+medinaBay(foot)*4096u;
    } else {bank=min(1u,bank);}
    let rel=select(p,vec3f(p.x,2.*scene.sun.w-p.y,p.z),reflected);
    let cam=scene.cam;
    let z=dot(rel,cam.forward.xyz)-select(0.,.003,m==RoadMark);
    let screenXY=vec2f(dot(rel,cam.right.xyz)/cam.right.w,dot(rel,cam.up.xyz)/cam.up.w);
    let xy=select(screenXY+scene.jitter.xy*z,screenXY/1.12,reflected);
    let address=paneAddress(p+cam.eye.xyz,n,v.uv,col.rgb,m,v.tint.w>=.5);
    // Object-space metres on curved trim. These parts have parametrised
    // UVs which can cover a whole door or just a single stitch.
    var uv=v.uv;
    if(bank==0 && (m==Interior || m==Cloth)) {
        uv=vec2f(v.p.x-.42*v.p.z,v.p.y+.89*v.p.z);
    } else if(bank==0 && m==Paint) {
        uv=vec2f(.78*v.p.x+.71*v.p.z,v.p.y);
    }
    return Surface(vec4f(xy,cam.forward.w,z),p,n,uv,col,m,bank,u32(max(0.,-v.tint.w)),cabinEye,address);
}
@vertex fn world(v:Vertex)->Surface {return worldVertex(v,false);}
@vertex fn mirror(v:Vertex)->Surface {return worldVertex(v,true);}

struct ShadowVertex {
    @builtin(position) clip:vec4f,
    @location(0) uv:vec2f, @location(1) @interpolate(flat) mat:u32,
}
@vertex fn shadow(v:Vertex)->ShadowVertex {
    return ShadowVertex(vec4f(sunProjection(animated(v).p,scene.sunMaps[cascade]),1.),v.uv,v.rgbm.w);
}
@fragment fn cutout(f:ShadowVertex) {
    let dx=dpdx(f.uv);let dy=dpdy(f.uv);
    if(f.mat==Leaves && f.uv.x>=2. && f.uv.x<=3.) {
        let a=textureSampleGrad(sheets,atlasSampler,f.uv-vec2f(2,0),0,dx,dy).a;
        if(a<.36){discard;}
    }
}
struct GBuffer {@location(0) paint:vec4f, @location(1) normal:vec4f,@location(2) vehicle:u32}
fn surface(f:Surface,reflected:bool,cut:bool)->GBuffer {
    var n=select(f.n,-f.n,dot(f.p,f.n)>0.);
    n=normalize(n);
    let uv=f.uv;
    let m=f.mat;
    let w=f.p+scene.cam.eye.xyz;
    let distanceToEye=length(f.p);
    let at=select(vec2f(select(w.x,w.z,abs(n.x)>abs(n.z)),w.y),w.xz,abs(n.y)>.68);
    let dx=dpdx(uv); let dy=dpdy(uv);
    let wx=dpdx(f.p); let wy=dpdy(f.p);
    let tx=dpdx(at); let ty=dpdy(at);
    var c=f.colour.rgb;
    var rough=.79;
    var shop=false;
    var carGlass=false;
    if(m<=Tile || m==Bark) {
        let layer=select(m,9u,m==Bark);
        let scale=select(1.,1.702128,m==Asphalt);
        let st=uv*scale;
        let tile=textureSampleGrad(tiles,tileSampler,st,layer,dx*scale,dy*scale).rgb;
        let ratio=tile/max(scene.means[layer].rgb,vec3f(.001));
        c*=mix(vec3f(1),clamp(ratio,vec3f(.42),vec3f(1.69)),select(.57,.72,m==Asphalt));
        if(distanceToEye<95. && !reflected) {
            let map=textureSampleGrad(normalTiles,tileSampler,st,layer,dx*scale,dy*scale).rgb*2.-1.;
            let a=cross(wy,n);let b=cross(n,wx);
            let tangent=a*dx.x+b*dy.x;
            let bitangent=a*dx.y+b*dy.y;
            let inv=inverseSqrt(max(1.e-15,max(dot(tangent,tangent),dot(bitangent,bitangent))));
            let strength=select(select(.42,.19,m==Stucco),.21,m==Asphalt);
            n=normalize(n+(tangent*map.x+bitangent*map.y)*inv*strength*(1.-smoothstep(32.,95.,distanceToEye)));
        }
        if(m==Asphalt || m==Pavers || m==Grass || m==Tile) {
            let mottling=noise(w.xz*.39)+.46*noise(w.xz*3.7)-.73;
            let span=length(abs(wx.xz)+abs(wy.xz));
            c*=1.+mottling*select(.16,.25,m==Grass);
            if(m==Grass) {
                let mowing=cos(dot(w.xz,vec2f(.92,2.63)));
                let blades=(noise(w.xz*vec2f(66.,24.))-.5)*(1.-smoothstep(.018,.08,span));
                let dry=smoothstep(.25,.86,noise(w.xz*.82)+.28*mottling+blades*.16);
                c*=mix(vec3f(.44,.526,.382),vec3f(.78,.64,.39),dry)*(1.+.046*mowing+.47*blades);
                // The short geometric clumps already have dark foot and
                // tip tints baked into their vertices. Avoid colouring
                // them twice with the albedo of the surrounding lawn.
                if(max(uv.x,uv.y)<.08 && min(uv.x,uv.y)>=0. && f.colour.g<.33){
                    c=mix(c,f.colour.rgb*vec3f(1.11,1.12,1.16),.90);
                }
                rough=.93;
            } else if(m==Asphalt) {
                let grain=hash(floor(w.xz*125.))-.5;
                let largeScale=noise(w.xz*.078);
                let roadPatch=noise(w.xz*.273+.19*largeScale);
                let repair=smoothstep(.658,.718,largeScale+.083*roadPatch+.038*mottling);
                let grit=grain*(1.-smoothstep(.004,.03,span));
                c*=vec3f(.856,.885,.905)*(1.+grit*.242+.14*(roadPatch-.5)-.113*repair);
                rough=clamp(.812+mottling*.143-.062*repair,.59,.95);
                if(f.bank!=0 && !reflected) {
                    let finish=dryRoad(uv,f.p,f.colour.rgb,Finish(c,n,rough),wx.xz,wy.xz);
                    n=finish.n;c=finish.colour;rough=finish.rough;
                }
            } else {
                let stone=m==Tile;
                let spacing=select(vec2f(.215,.108),vec2f(.39),stone);
                let width=select(.003,.0022,stone);
                let q=uv*select(2.,1.,stone);
                let stSize=(abs(dx)+abs(dy))*select(2.,1.,stone);
                var cell=q/spacing;
                if(!stone){cell.x+=fract(floor(cell.y)*.5);}
                let edge=max(jointLine(cell.x,spacing.x,width,stSize.x),jointLine(cell.y,spacing.y,width,stSize.y));
                let variation=(hash(floor(cell))-.5)*(1.-smoothstep(.064,.21,length(stSize)));
                c*=vec3f(.912,.935,.963)*(1.-.38*edge+.238*variation);
                rough=select(.74,.38,stone)+variation*.10+edge*.14;
            }
        }
        if(m==Sand) {
            // Windblown pale sand on the beaches, graded limestone fill on
            // undeveloped plots. Break up the repeating close-up texture
            // at the scale of a whole plot when seen from a high camera.
            let extent=length(abs(wx.xz)+abs(wy.xz));
            let dune=noise(w.xz*.039)+.36*noise(w.xz*.145)-.68;
            let coarse=noise(w.xz*.011)-.5;
            let fill=1.-smoothstep(.79,.90,f.colour.r);
            let granular=(noise(w.xz*.75)-.5)*(1.-smoothstep(.29,1.86,extent));
            let course=vec2f(dot(w.xz,vec2f(.832,-.555)),dot(w.xz,vec2f(.555,.832)));
            let grade=noise(course*vec2f(.036,.37)+coarse*.8)-.5;
            let dust=mix(.148*dune,.268*dune+.145*grade+.118*granular,fill);
            c*=mix(vec3f(.985,.953,.925),vec3f(.84,.86,.88),fill)*(1.+dust+coarse*.143);
            rough=.93;
        }
        if((m==Concrete || m==Stone || m==Stucco) && n.y>.94 && w.y>4. && f.bank!=0) {
            // Weathering and sealant joints on flat roofs. Use the slab's
            // own coordinates and filter the joints at the pixel footprint.
            let extent=abs(dx)+abs(dy);
            let panel=uv/vec2f(3.2,5.8);
            let seams=max(jointLine(panel.x,3.2,.039,extent.x),jointLine(panel.y,5.8,.045,extent.y));
            let age=(hash(floor(panel))-.5)*(1.-smoothstep(.62,4.6,length(extent)));
            let stain=noise(w.xz*.172)+.46*noise(w.xz*.59)-.73;
            c*=vec3f(.902,.905,.91)*(1.-.29*seams+.10*age+.146*stain);
            rough=clamp(rough+.12*age+.08*stain,.45,.94);
        }
        if(m==Concrete || m==Stucco){
            let dirt=1.-smoothstep(.02,.75,abs(w.y));
            c*=1.-dirt*(.043+.149*noise(at*1.7));
        }
        // Fine wear follows the original kerb courses. Fade it before subpixel shimmer.
        if(m==Stone && w.y<.6 && uv.y>=0. && uv.y<=.24) {
            let joint=min(fract(uv.x),1.-fract(uv.x));
            let chip=noise(w.xz*26.)*noise(w.xz*2.4);
            let edge=1.-smoothstep(.005,.024,joint);
            let wear=(.26*edge+.4*smoothstep(.35,.71,chip)+.14*noise(w.xz*5.))
                      *(1.-smoothstep(18.,52.,distanceToEye));
            c*=1.-wear;
            rough-=.16*wear;
        }
        if(abs(w.x+378.)<7. && abs(w.z+772.)<12. && f.bank!=0 && distanceToEye<150.) {
            let finish=parkMouth(w,m,Finish(c,n,rough),uv.x,wx,wy,distanceToEye);
            c=finish.colour;n=finish.n;rough=finish.rough;
        }
        if(w.y<-.85) { c*=mix(vec3f(.48,.58,.46),vec3f(1.),smoothstep(-1.46,-.9,w.y+.09*noise(at*2.))); }
        if(m==Bark && uv.x>=63.5 && uv.x<128.5 && uv.y> -4. && uv.y<96.) {
            let trunk=phoenix(uv,abs(dx)+abs(dy),distanceToEye,n,f.colour.rgb,ratio,reflected||scene.mode.w==0.);
            n=trunk.n; c=trunk.colour; rough=trunk.rough;
        }
    } else if(m==Leaves) {
        rough=.66;
        if(uv.x>=2. && uv.x<=3.) {
            let leaf=textureSampleGrad(sheets,atlasSampler,uv-vec2f(2,0),0,dx,dy);
            if(cut && leaf.a<.34){discard;}
            c*=leafLight(uv,leaf,max(length(dx),length(dy)),distanceToEye);
        } else if(uv.y< -65000. && uv.y> -66000. && uv.x>=0. && uv.x<=1.) {
            let finish=hedgeSurface(w,n,c,distanceToEye,wx,wy,reflected||scene.mode.w==0.);
            n=finish.n;c=finish.colour;rough=finish.rough;
        } else if(uv.y< -24000. && uv.y> -25000.) {
            c=mix(c,vec3f(.85,.11,.31),smoothstep(.4,.66,noise(at*21.)));
        }
        let warm=noise(w.xz*.35+w.y*.41);
        c*=mix(vec3f(.91,.99,.91),vec3f(1.24,1.11,.85),warm);
    } else if(m==Sign && uv.x>=2. && uv.x<=3.) {
        c*=textureSampleGrad(signs,atlasSampler,uv-vec2f(2,0),dx,dy).rgb;
    } else if(m==Glass || m==Facade) {
        rough=select(.17,.24,m==Facade);
        if(m==Facade && f.bank>=2) {
            let pane=(fract(uv*2.)-.012)/.976;
            let span=max(length(dx),length(dy))*2.;
            c*=shopWindow(f.bank-2,pane,roomSlope(f.p,n),span,distanceToEye);
            shop=true;
        } else if(m==Facade && all(uv>=vec2f(0)) && all(uv<=vec2f(1))) {
            c=residentialPane(c,uv,f.p,dx,dy,wx,wy);
            rough=.148;
        } else if(m==Glass && uv.x>1023.99 && uv.x<1104.01) {
            carGlass=true;
            c=encodeColour(cabinGlass(f.colour.rgb,f.cabinEye,uv,f.bank==0,n,f.p));
        } else if(m==Glass){
            let q=vestibuleLocal(w);
            if(abs(q.x)<4.27 && abs(q.z+3.161)<.016 && q.y>.14 && q.y<2.64) {
                c=vestibule(q,roomSlope(f.p,n),max(length(wx),length(wy))*.40);
                rough=.125;
                shop=true;
            } else {carGlass=c.g<.11; c*=vec3f(.58,.65,.73);}
        }
    } else if(m==Paint){
        rough=.19;
        if(f.bank==0 && !reflected && distanceToEye<32.) {
            // Dust sticks to the return of the sill and the bottoms of
            // doors. Keep the clear coat on the shoulder and bonnet.
            let grain=noise(uv*vec2f(34.,17.))-.5;
            let sill=1.-smoothstep(.23,.96,uv.y+.045*grain);
            let spray=sill*(.12+.10*noise(uv*vec2f(3.,7.))+.06*grain);
            c=mix(c,vec3f(.51,.455,.386),spray);
            rough=.163+spray*.65+.012*grain;
        }
    }
    else if(m==Metal) {
        rough=.36;
        let tag=(-6144.-uv.y)*.125;
        let kind=i32(round(tag));
        if(abs(uv.x-6144.)<1. && kind>=1 && kind<=3 && abs(tag-f32(kind))<.125) {
            let iron=roadIron(uv,kind,c,n,f.p,dx,dy,wx,wy);
            c=iron.colour;n=iron.n;rough=iron.rough;
        }
    } else if(m==Chrome){rough=.09;}
    else if(m==RoadMark){
        let wear=markLoss(c,n.y,w.xz,uv.x,wx.xz,wy.xz,vec2f(dx.x,dy.x));
        c*=sqrt(1.-wear);rough=.68+.13*wear;
    } else if(m==Interior || m==Cloth){
        rough=select(.64,.91,m==Cloth);
        if(f.bank==0 && !reflected && distanceToEye<3.) {
            // Anisotropic grain and a finer layer of pores, attenuated
            // independently as the footprint grows towards the glass.
            let span=max(length(wx),length(wy));
            let fine=1.-smoothstep(.00065,.0024,span);
            let broad=1.-smoothstep(.0018,.007,span);
            let st=uv*vec2f(193.,258.);
            let crease=(noise(st+.18*noise(st*.42))-.5)*broad;
            let pin=(noise(st*2.42)-.5)*fine;
            let rel=.67*crease+.46*pin;
            c*=1.+.14*rel;
            if(m==Interior) {
                let tangent=vec2f(rel,(noise(st+vec2f(4.2,3.9))-.5)*broad);
                let d=cross(wy,n)*dot(dx,tangent)+cross(n,wx)*dot(dy,tangent);
                let area=max(1.e-10,length(cross(wx,wy)));
                n=normalize(n+.24*d/area);
                rough=clamp(.589-.19*rel,.48,.68);
            }
        } else {
            c*=.94+.115*noise(uv*70.);
        }
    } else if(m==Tyre){rough=.93;}
    c*=mix(.56,1.,f.colour.w);
    // The lit bit means radiance/2 in the paint channels. Windows which
    // are off still reflect the sky and receive local lighting.
    var lit=false;
    if(night() && !carGlass && (shop || f.address!=0)) {
        var emission=vec3f(0.);
        if(shop || (m==Facade && uv.y>=.5 && uv.y<=1.)) {
            let raw=linearColour(c)*select(1.86,4.10,shop);
            emission=raw*vec3f(1.24,1.06,.84)/(1.+.54*raw)+vec3f(.013,.009,.006);
        } else {
            emission=roomRadiance(f.address,m==Facade,uv,abs(dx)+abs(dy),linearColour(c));
        }
        lit=any(emission>vec3f(.0001));
        if(lit){c=encodeColour(.5*emission);}
    }
    let code=m+select(0u,32u,f.bank==0)+select(0u,64u,lit)+select(0u,128u,carGlass);
    // Zero denotes static scenery. Untracked animated geometry must leave
    // a different value behind it when it reveals a stationary surface.
    let part=select(f.vehicle,255u,f.vehicle==0u && f.bank==0u);
    return GBuffer(vec4f(c,f32(code)/255.),vec4f(.5+.5*n,rough),part);
}
// UV tags on the three physical mirror faces, shared with VehiclesCockpit.
// Only the main camera reads the array. Rear draws cannot sample themselves.
fn driverSurface(f:Surface,cut:bool)->GBuffer {
    var s=surface(f,false,cut);
    let span=max(length(dpdx(f.p)),length(dpdy(f.p)));
    if((f.mat==Glass || f.mat==Lamp) && f.bank==0 && f.uv.x< -31. && f.uv.x> -37.) {
        let emission=driverDisplay(f.uv,f.p,span);
        s.paint=vec4f(encodeColour(.5*emission),f32(RearImage)/255.);
    }
    if(f.mat==Chrome && f.uv.x>=2048. && f.uv.x<=2053.) {
        let face=u32((f.uv.x-2048.)*.5);
        let uv=vec2f(1.-(f.uv.x-2048.-2.*f32(face)),f.uv.y);
        if((u32(scene.jitter.z)&(1u<<face))!=0 && all(abs(uv-.5)<=vec2f(.5))) {
            let image=textureSampleLevel(cabinImages,atlasSampler,uv,face,0.).rgb;
            s.paint=vec4f(encodeColour(.5*image),f32(RearImage)/255.);
        }
    }
    return s;
}
@fragment fn opaque(f:Surface)->GBuffer { return driverSurface(f,false); }
@fragment fn gbuffer(f:Surface)->GBuffer { return driverSurface(f,true); }
@fragment fn rearSurface(f:Surface)->@location(0) vec4f {
    let s=surface(f,true,true);
    let n=s.normal.xyz*2.-1.;
    let albedo=linearColour(s.paint.rgb);
    let distanceToEye=length(f.p);
    if(night()) {
        if((u32(s.paint.a*255.+.5)&64u)!=0){return vec4f(2.*albedo,1.);}
        let lamp=f.mat==Lamp;
        var indirect=vec3f(.075,.085,.14)*(.7+.3*n.y);
        if(lamp){indirect=vec3f(2.04,1.53,1.12);}
        let seen=mix(albedo*indirect,vec3f(.033,.032,.052),1.-exp(-.0023*distanceToEye));
        return vec4f(seen,1.);
    }
    let nl=dot(n,scene.sun.xyz);
    var light=vec3f(.57,.696,.872)*(.58+.42*n.y)+vec3f(.25,.21,.17);
    light+=vec3f(1.56,1.36,1.043)*saturate(nl);
    if(f.mat==Leaves){light+=vec3f(.2,.18,.08)*saturate(-nl);}
    if(f.mat==Lamp){light+=vec3f(1.);}
    if(f.mat==Water){light=vec3f(.45,.8,.85);}
    let fog=1.-exp(-(.00063+.0008*scene.mode.y)*max(0.,distanceToEye-9.));
    let seen=mix(light*albedo,vec3f(.77,.79,.84),fog);
    return vec4f(seen,1.);
}
@fragment fn mirrored(f:Surface)->@location(0) vec4f {
    let s=surface(f,true,true);
    if(f.p.y<scene.sun.w || f.mat==Water){discard;}
    let n=s.normal.xyz*2.-1.;
    var light=vec3f(.69,.74,.78)+saturate(dot(n,scene.sun.xyz))*vec3f(.61,.5,.41);
    if(night()) {
        if((u32(s.paint.a*255.+.5)&64u)!=0){return vec4f(2.*linearColour(s.paint.rgb),1.);}
        light=select(vec3f(.22,.25,.34),vec3f(1.45,1.04,.72),f.mat==Lamp);
    }
    return vec4f(s.paint.rgb*light,1.);
}
