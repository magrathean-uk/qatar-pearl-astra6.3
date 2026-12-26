in vec2 uv;
in vec3 p,n;
in vec4 tint;
flat in int material,bank;
uniform sampler2DArray sheets,tiles,normals;
uniform sampler2D signs;
uniform vec3 means[10];
layout(location=0) out vec4 albedo;
#ifndef REFLECTION
layout(location=1) out vec4 surface;
#endif

// Filter the sealant over one pixel, as in streets.wgsl.
float roofJoint(float x,float period,float width,float span) {
    float d=abs(x-floor(x+.5))*period;
    float h=.5*max(.0001,span);
    float coverage=clamp((min(d+h,.5*width)-max(d-h,-.5*width))/(2.*h),0.,1.);
    return mix(coverage,width/period,smoothstep(.25,.60,span/period));
}

// A stable address from the bay centre, including when the car drives past it.
vec3 shop(vec3 N) {
    vec2 pane=(fract(uv*2.)-.012)/.976;
    vec3 across=normalize(cross(vec3(0,1,0),N));
    vec2 slope=vec2(dot(across,p),dot(cross(across,N),p))/max(abs(dot(p,N)),length(p)*.25);
    int room=(bank-2)&15;
    vec2 q=pane+slope*vec2(.095,.082);
    float edge=min(min(q.x,q.y),min(1.-q.x,1.-q.y));
    vec2 cell=vec2(room&3,room>>2);
    vec3 farWall=texture(sheets,vec3((cell+clamp(q,.02,.98))*.25,3)).rgb;
    float light=night?1.0:.63;
    return farWall*light*mix(.32,1.,smoothstep(-.01,.09,edge));
}
vec3 mappedNormal(vec3 normal,vec2 tex,vec3 map,float strength) {
    vec3 a=dFdx(p), b=dFdy(p);
    vec2 u=dFdx(tex), v=dFdy(tex);
    vec3 c=cross(b,normal), d=cross(normal,a);
    vec3 T=c*u.x+d*v.x,B=c*u.y+d*v.y;
    float inv=inversesqrt(max(max(dot(T,T),dot(B,B)),1.e-15));
    return normalize(normal+(T*map.x+B*map.y)*inv*strength);
}
void main(){
#ifdef REFLECTION
    if(p.y<view[4].w || material==Water) discard;
#endif
    vec3 N=normalize(n);
    if(dot(N,p)>0.) N=-N;
    int m=material;
    vec3 c=tint.rgb;
    float rough=.79;
    float distanceToEye=length(p);
    vec3 world=p+eye;
    vec2 st=abs(N.y)>.68?world.xz:vec2(abs(N.x)>abs(N.z)?world.z:world.x,world.y);
    bool nearField=distanceToEye<90.;
    bool commercial=false;
    if(m<=Tile || m==Bark) {
        int layer=m==Bark?9:m;
        vec2 coords=uv;
        if(m==Asphalt) coords*=1.702128;
        if(m==Bark && uv.x>=64. && uv.x<=128.) coords.x=mod(uv.x,4.);
        vec3 sampleColour=texture(tiles,vec3(coords,layer)).rgb;
        vec3 ratio=sampleColour/max(means[layer],vec3(.01));
        c*=mix(vec3(1),clamp(ratio,.42,1.72),m==Asphalt?.67:.54);
        if(nearField) {
            vec3 map=texture(normals,vec3(coords,layer)).rgb*2.-1.;
            float bump=m==Stucco?.16:m==Asphalt?.23:m==Grass?.54:.4;
            N=mappedNormal(N,coords,map,bump*(1.-smoothstep(38.,90.,distanceToEye)));
        }
        if(m==Asphalt || m==Pavers || m==Grass) {
            float patches=noise2D(world.xz*.33)+.48*noise2D(world.xz*3.7)-.74;
            c*=1.+patches*(m==Grass?.30:.105);
            if(m==Grass) {
                c*=vec3(.57,.62,.46)*(1.+.042*cos(dot(world.xz,vec2(.92,2.63))));
            } else if(m==Asphalt) {
                float grain=hash12(floor(world.xz*120.))-.5;
                c*=vec3(.88,.9,.948)*(1.+grain*.19*(1.-smoothstep(2.,14.,distanceToEye)));
                rough=clamp(.77+patches*.25,.42,.95);
            } else c*=vec3(.9,.93,.97);
        }
        if(m==Sand) {
            float dune=noise2D(world.xz*.039)+.36*noise2D(world.xz*.145)-.68;
            float fill=1.-smoothstep(.79,.90,tint.r);
            float coarse=noise2D(world.xz*.011)-.5;
            c*=mix(vec3(.985,.953,.925),vec3(.84,.86,.88),fill)*(1.+dune*(.148+.12*fill)+coarse*.143);
            rough=.93;
        }
        if((m==Concrete || m==Stone || m==Stucco) && N.y>.94 && world.y>4. && bank!=0) {
            vec2 panel=uv/vec2(3.2,5.8);
            vec2 extent=fwidth(uv);
            float seams=max(roofJoint(panel.x,3.2,.039,extent.x),roofJoint(panel.y,5.8,.045,extent.y));
            float age=(hash12(floor(panel))-.5)*(1.-smoothstep(.62,4.6,length(extent)));
            float stain=noise2D(world.xz*.172)+.46*noise2D(world.xz*.59)-.73;
            c*=vec3(.902,.905,.91)*(1.-.29*seams+.10*age+.146*stain);
            rough=clamp(rough+.12*age+.08*stain,.45,.94);
        }
        if(m==Stone && world.y<.6 && uv.y>=0. && uv.y<=.24) {
            float joint=min(fract(uv.x),1.-fract(uv.x));
            float chip=noise2D(world.xz*26.)*noise2D(world.xz*2.4);
            float edge=1.-smoothstep(.005,.024,joint);
            c*=1.-(.22*edge+.34*smoothstep(.39,.71,chip)+.11*noise2D(world.xz*5.))
                  *(1.-smoothstep(18.,52.,distanceToEye));
        }
        if(world.y<-.85) c*=mix(vec3(.50,.59,.50),vec3(1.),smoothstep(-1.46,-.9,world.y+.09*noise2D(st*2.)));
        if(m==Bark && uv.x>=64.) {
            vec2 scars=vec2(coords.x*6.,world.y*9.);
            scars.y+=abs(fract(scars.x)-.5)*.55;
            c*=.76+.3*smoothstep(.0,.22,fract(scars.y));
        }
    } else if(m==Leaves) {
        if(uv.x>=2. && uv.x<=3.) {
            vec4 leaf=texture(sheets,vec3(uv-vec2(2,0),0));
            if(leaf.a<.34) discard;
            c*=leaf.rgb*mix(.80,1.07,leaf.a);
        } else if(uv.y< -65000.) {
            c*=clamp(texture(sheets,vec3(st*.63,1)).rgb*vec3(3.5,2.7,4.6),.52,1.45);
        } else if(uv.y< -24000. && uv.y> -25000.) {
            c=mix(c,vec3(.85,.11,.31),smoothstep(.4,.66,noise2D(st*21.)));
        }
        rough=.84;
    } else if(m==Sign && uv.x>=2. && uv.x<=3.) {
        c*=texture(signs,uv-vec2(2,0)).rgb;
    } else if(m==Glass || m==Facade) {
        rough=m==Glass?.17:.27;
        if(m==Facade && bank>=2) {c*=shop(N);commercial=true;}
        else if(m==Facade && all(greaterThanEqual(uv,vec2(0))) && all(lessThanEqual(uv,vec2(1)))) {
            vec2 local=fract(uv*2.);
            vec2 dx=dFdx(local),dy=dFdy(local);
            float det=dx.x*dy.y-dx.y*dy.x;
            vec2 off=.5-local;
            vec3 centre=world;
            if(abs(det)>1.e-9) centre+=(dFdx(p)*(off.x*dy.y-off.y*dy.x)+dFdy(p)*(dx.x*off.y-dx.y*off.x))/det;
            float blind=hash12(floor(vec2(centre.x+centre.z*2.,centre.y)*1.3));
            vec2 panel=uv;
            if(uv.y<.5) {
                panel.x=local.x*.49+.005+.5*step(.53,blind);
                float shade=smoothstep(.2,.65,blind)*.52;
                panel.y=mix(.015,.48,max(0.,(local.y-shade)/(1.-shade)));
                if(local.y<shade) c*=.72+sin(local.y*122.)*.06;
            }
            c*=texture(sheets,vec3(panel,2)).rgb*.63;
        } else if (m==Glass && uv.x>=1024.) {
            float seat=smoothstep(.16,.48,uv.y)*smoothstep(.08,.17,abs(fract(uv.x)-.5));
            c*=mix(vec3(.85,.89,.91),vec3(.30,.32,.36),seat);
        } else if(m==Glass) c*=vec3(.65,.72,.79);
    } else if(m==Paint) rough=.19;
    else if(m==Metal) {
        rough=.36;
        if(uv.x>6143. && uv.x<6145.) {
            vec2 iron=uv-vec2(6144.,-6144.);
            float slots=step(.34,fract(iron.y*24.))*.6+.4;
            c*=slots; rough=.94;
        } else c*=.68;
    } else if(m==Chrome) {c*=.24; rough=.09;}
    else if(m==RoadMark) {
        c*=.93+.10*noise2D(world.xz*41.)-.21*smoothstep(.46,.83,noise2D(world.xz*10.));
        rough=.68;
    } else if(m==Interior || m==Cloth) {
        c*=.94+.115*noise2D(uv*70.);
        rough=m==Interior?.64:.91;
    } else if(m==Tyre) rough=.93;
    c*=mix(.59,1.,tint.a);
#ifdef REFLECTION
    float sunlit=max(0.,dot(N,sun));
    vec3 light=night?vec3(.22,.25,.34):vec3(.70,.75,.79)+sunlit*vec3(.6,.5,.41);
    if(night && (m==Lamp||m==Facade)) light=vec3(1.45,1.04,.72);
    albedo=vec4(c*light,1.);
#else
    int code=m+(bank==0?32:0)+(commercial?64:0);
    albedo=vec4(clamp(c,0.,1.),float(code)/255.);
    surface=vec4(.5+.5*N,rough);
#endif
}
