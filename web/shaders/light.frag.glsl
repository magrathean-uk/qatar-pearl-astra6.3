in vec2 uv;
out vec4 frag;
uniform sampler2D colourMap,normalMap,depthMap;
uniform sampler2D sky, twilight, streets, ground, shore, probes, reflection;
uniform sampler2DArrayShadow shadows;
uniform int shadowCount;
uniform bool pond;
uniform vec3 probe[4];
uniform vec4 cars[35];
uniform int carCount;
uniform vec3 mapOrigin[3]; // Current eye relative to each cached sun map
uniform vec4 shadowView[12];

vec3 skyLight(vec3 r) {
    float alt=max(0.,r.y), h=exp(-alt*8.);
    if(night) return mix(vec3(.004,.009,.028),vec3(.068,.064,.089),h);
    float az=atan(r.z,r.x)-atan(sun.z,sun.x);
    float elev=asin(clamp(alt,.0,1.));
    float angle=asin(sun.y),mu=max(0.,dot(sun,r));
    vec3 air;
    if(sun.y<.3) {
        float a=elev<angle?elev*.1308/angle:.1308+(elev-angle)*1.44/(1.571-angle);
        vec3 photo=textureLod(twilight,vec2(.5+(az+1.286)/6.28318,1.-a/1.5708),0.).rgb;
        vec3 glow=mix(vec3(1.12,.66,.41),vec3(2.35,1.07,.52),pow(mu,8.));
        air=mix(min(vec3(1.),photo)*vec3(6.55,5.17,4.27),glow,.60*h);
    } else {
        float a=elev<angle?elev*.713/angle:.713+(elev-angle)*.858/(1.571-angle);
        vec3 hdr=textureLod(sky,vec2(.5+(az+.6305)/6.28318,.5-a/pi),0.).rgb;
        vec3 firmament=vec3(.082,.237,.53)+min(hdr*vec3(6.6,7.4,7.1),vec3(1.45));
        if(clearSky) firmament=vec3(.038,.238,.60)+vec3(.14,.18,.15)*(1.-alt);
        air=mix(firmament,vec3(1.73,1.78,1.83),exp(-alt*6.4));
    }
    air+=vec3(1.,.82,.51)*(.026/(1.014-mu)+6.*smoothstep(.99986,.99998,mu));
    if(haze) air=mix(air,vec3(1.18,1.13,1.05),.58);
    return air;
}
vec3 atmosphere(vec3 light,float distanceToEye,vec3 r) {
    float density=night?.00057:haze?.00147:.00034;
    density*=mix(1.,haze?.38:.08,smoothstep(90.,1450.,eye.y)*smoothstep(.025,.35,-r.y));
    float weight=1.-exp(-max(distanceToEye-12.,0.)*density);
    vec3 veil=night?vec3(.035,.040,.070):(sun.y<.3?vec3(.96,.62,.44):vec3(.94,1.04,1.14));
    veil*=1.+.41*pow(max(0.,dot(r,sun)),8.);
    return mix(light,veil,weight);
}
float sampleMap(int j,vec3 p,vec3 N,float nl) {
    int k=j*4;
    vec4 size=shadowView[k+3];
    float metres=max(size.y,size.z)*2048./float(textureSize(shadows,0).x);
    vec4 q=vec4(p+mapOrigin[j]+N*(.26+1.1*(1.-nl))*metres,1.);
    vec3 coord=vec3(dot(shadowView[k],q),dot(shadowView[k+1],q),dot(shadowView[k+2],q));
    if(max(abs(coord.x),abs(coord.y))>.998 || coord.z<=0. || coord.z>=1.) return 1.;
    vec2 st=.5+.5*coord.xy;
    float depth=coord.z-(.17+.65*(1.-nl))*metres/size.w;
    if(j==2 || quality==0) return texture(shadows,vec4(st,j,depth));
    float texel=1./float(textureSize(shadows,0).x);
    vec2 delta=vec2(.85,.35)*texel;
    float a=texture(shadows,vec4(st+delta,j,depth));
    a+=texture(shadows,vec4(st-delta,j,depth));
    a+=texture(shadows,vec4(st+vec2(-delta.y,delta.x),j,depth));
    a+=texture(shadows,vec4(st+vec2(delta.y,-delta.x),j,depth));
    return a*.25;
}
float sunlight(vec3 p,vec3 N,float nl,float z) {
    if (shadowCount==0) return 1.;
    int j=z<shadowView[3].x ? 0 : z<shadowView[7].x ? 1 : 2;
    if(j>=shadowCount) return 1.;
    float shadow=sampleMap(j,p,N,nl);
    float fade=smoothstep(.88,1.,z/shadowView[j*4+3].x);
    if(fade>0.) {
        float next=j+1<shadowCount?sampleMap(j+1,p,N,nl):1.;
        shadow=mix(shadow,next,fade);
    }
    return shadow;
}
float depthAt(vec2 coord) {return front.w/max(texture(depthMap,coord).r,1.e-7);}
float ambientOcclusion(vec3 p,vec3 N,float z) {
    if(z>120. || z<.34) return 1.;
    float radius=clamp(.38+z*.025,.38,1.55);
    float pixels=clamp(viewport.y*radius/(2.*vertical.w*z),3.,84.);
    float angle=hash12(floor(gl_FragCoord.xy))*6.2831;
    vec2 axis=vec2(cos(angle),sin(angle));
    float sum=0.;
    int taps=quality==0?5:quality==1?8:12;
    for(int i=0;i<12;i++) {
        if(i>=taps) break;
        axis=mat2(-.7374,.6755,-.6755,-.7374)*axis;
        float f=(.55+float(i))/float(taps);
        vec2 loc=uv+round(axis*(1.5+pixels*f*f))*viewport.zw;
        float d=depthAt(loc);
        vec3 diff=rayFor(loc)*d-p;
        float len=length(diff);
        float cosine=max(0.,dot(diff,N)/max(.0001,len)-.13);
        sum+=cosine*(1.-smoothstep(.04,radius,len))*smoothstep(.004,.019,len);
    }
    return 1.-min(.76,2.37*sum/float(taps))*(1.-smoothstep(60.,120.,z));
}
vec3 ambient(vec3 w,vec3 N,int m) {
    vec2 st=(w.xz+vec2(4200,3400))/vec2(7837.5,5706.25);
    vec4 field=texture(streets,st);
    float ceiling=field.b*510.;
    float weight=(1.-smoothstep(.65*ceiling,max(ceiling,2.),w.y))*smoothstep(0.,.5,N.y)*step(.01,ceiling);
    vec3 street=vec3(field.r*mix(.92,1.,smoothstep(.0,.25,field.a)))+vec3(.78,.67,.55)*field.g;
    vec3 visible=mix(vec3(1),street,weight);
    if(m<=Tile || m==RoadMark) {
        vec2 g=texture(ground,(w.xz+vec2(2700,1640))/vec2(6250,3340)).rg;
        float grade=-12.+(255.*g.y-1.)*.125;
        float coverage=smoothstep(.35,.8,N.y)*(1.-smoothstep(.35,1.1,abs(w.y-grade)))*step(.004,g.y);
        visible*=mix(1.,g.r,.79*coverage);
    }
    return visible;
}
vec3 environment(vec3 r,vec3 p,float rough) {
    vec3 env=r.y>0.?skyLight(r)*.78:vec3(.17,.151,.127);
    if(night) return env*.27;
    float fade=1.-smoothstep(12.,38.,length(p));
    if(fade<=0. || sun.x<.80 || sun.y<.31) return env;
    vec3 correction=vec3(0);
    for(int i=0;i<4;i++){
        vec2 tile=probe[i].xy;
        vec2 at=vec2(fract(atan(r.z,r.x)/6.283185+.5),acos(clamp(r.y,-1.,1.))/pi);
        vec4 col=textureLod(probes,(tile+at*vec2(128.,64.))/vec2(textureSize(probes,0)),0.);
        correction+=(col.rgb*4.-env*col.a)*probe[i].z;
    }
    return max(vec3(0.),env+correction*fade*(1.-.4*rough));
}
vec3 waterLight(vec3 p,vec3 ray,float z) {
    vec3 w=p+eye;
    vec2 guide=texture(shore,(w.xz+vec2(4220,3420))/vec2(7864.32,5734.4)).rg;
    float shelter=guide.g;
    vec2 st=w.xz;
    float anim=time*.71;
    float fade=1.-smoothstep(25.,195.,z);
    vec2 wave=vec2(sin(dot(st,vec2(1.3,.88))+anim)+sin(dot(st,vec2(.6,4.38))-anim),
                  cos(dot(st,vec2(.24,1.88))-anim)+sin(dot(st,vec2(-3.82,2.1))+anim*1.34));
    wave+=fade*3.3*(vec2(noise2D(st*4.7+anim),noise2D(st*7.3-anim*.71))-.5);
    wave*=mix(.039,.012,shelter)*(.31+.69*fade);
    vec3 N=normalize(vec3(wave.x,1,wave.y));
    vec3 r=reflect(ray,N);
    float nv=abs(dot(N,ray)),fresnel=.031+.95*pow5(1.-nv);
    vec3 reflected=skyLight(r);
    if(pond) {
        vec2 at=.5+(uv-.5)/1.12+wave*vec2(.16,.39);
        vec4 scene=texture(reflection,clamp(at,.002,.998));
        reflected=mix(reflected,scene.rgb*scene.rgb,scene.a);
    }
    float light=sunlight(p,N,max(.0,dot(N,sun)),z);
    vec3 sea=mix(vec3(.008,.175,.219),vec3(.068,.617,.548),guide.r);
    sea=mix(sea,vec3(.018,.177,.163),.74*shelter);
    sea*=mix(.31,1.,light)*(.85+.34*noise2D(st*.04));
    sea*=mix(vec3(1.),vec3(.63,.58,.67),smoothstep(40.,530.,eye.y));
    if(night) sea*=.059;
    else sea*=.57+sun.y;
    float streak=pow(max(0.,dot(sun,r)),410.);
    return mix(sea,reflected,max(.08,fresnel))+vec3(3.,2.6,2.1)*(night?0.:streak*light);
}
uniform highp usampler2D lightGrid;
uint word(uint i){return texelFetch(lightGrid,ivec2(i&1023u,i>>10u),0).r;}
vec4 row(uint i){return uintBitsToFloat(uvec4(word(i),word(i+1u),word(i+2u),word(i+3u)));}
vec3 localLights(vec3 w, vec3 n){
    vec4 origin=row(0u);
    vec2 cell=floor((w.xz-origin.xy)*origin.z);
    uvec2 size=uvec2(word(4u),word(5u));
    if(any(lessThan(cell,vec2(0.)))||any(greaterThanEqual(cell,vec2(size)))||w.y>64.)return vec3(0);
    uint index=8u+2u*(uint(cell.y)*size.x+uint(cell.x));
    uint ranges=8u+2u*size.x*size.y;
    uint first=word(index)+ranges, count=word(index+1u);
    vec3 light=vec3(0);
    for(uint i=0u;i<count;i++) {
        uint j=ranges+word(7u)+word(first+i)*8u;
        vec4 lamp=row(j);
        vec3 d=lamp.xyz-w;
        float r2=dot(d.xz,d.xz);
        if(r2>=lamp.w*lamp.w)continue;
        vec4 energy=row(j+4u);
        float h=energy.w,fade=1.-r2/(lamp.w*lamp.w);
        float down=smoothstep(-.81*h,.21*h,d.y);
        float power=fade*fade*(.075+.925*down)/(dot(d,d)+.145*h*h);
        float rand=hash12(floor(lamp.xz*2.));
        vec3 tint=h>5.6 && rand<.19?vec3(.76,1.,1.81):vec3(1.,.84,.64);
        light+=energy.rgb*tint*((1.36+.32*fract(23.*rand))*power)*sat(dot(n,normalize(d)));
    }
    return light;
}
vec3 nightLight(vec3 base,vec3 p,vec3 N,int m,bool shop,float ao) {
    vec3 w=p+eye;
    vec3 glow=vec3(.065,.085,.154)*(.7+.3*N.y);
    glow+=localLights(w,N);
    for(int i=0;i<7;i++){
        if(i>=carCount)break;
        int k=i*5;
        vec3 d=w-cars[k].xyz;
        float along=dot(d,cars[k+4].xyz);
        if(along>.04 && along<76.) {
            float x=dot(d,cars[k+2].xyz),y=dot(d,cars[k+3].xyz);
            float spread=.95+.32*along;
            float beam=exp(-x*x/(spread*spread))* (1.-smoothstep(-.03,.05,y/(along+.5)));
            glow+=vec3(1.,.945,.86)*beam*(3./(1.+.0035*along*along))*cars[k+2].w*cars[k+4].w;
        }
    }
    vec3 L=base*glow*ao;
    if(m==Lamp) L+=base*3.35;
    if(m==Glass||m==Facade) {
        float room=hash12(vec2(floor((w.x+w.z)/4.),floor(w.y/3.56)));
        float lights=shop?2.45:room>.68?1.8:room>.43?.36:.02;
        L+=base*vec3(1.85,1.36,.84)*lights;
    }
    if(m==Sign) L+=base*.31;
    // Portico lights at the St Regis. The roof and columns interrupt the pools.
    vec2 forecourt=w.xz-vec2(-599.,82.);
    float inside=(1.-smoothstep(4.,32.,length(forecourt)))*smoothstep(9.,12.,w.y)*(1.-smoothstep(17.,27.,w.y));
    L+=inside*base*vec3(1.65,1.05,.57)*ao*ao;
    return L;
}
vec3 develop(vec3 L) {
    L=max(vec3(0.),L);
    // Soft shoulder keeps detail in sun-facing ivory plaster and on vehicle paint.
    vec3 display=L*(1.22+.085*L)/(1.+L*(.88+.09*L));
    display=pow(clamp(display,0.,1.),vec3(.465));
    return mix(vec3(luminance(display)),display,1.045);
}
void main() {
    float depth=texture(depthMap,uv).r;
    vec3 ray=rayFor(uv), r=normalize(ray);
    if(depth<=0.) { frag=vec4(develop(skyLight(r)),1.);return; }
    float z=front.w/depth;
    vec3 p=ray*z;
    vec4 colour=texture(colourMap,uv), surface=texture(normalMap,uv);
    int code=int(colour.a*255.+.5), m=code&31;
    if(m==Water) {
        frag=vec4(develop(atmosphere(waterLight(p,r,z),length(p),r)),1.); return;
    }
    vec3 N=normalize(surface.xyz*2.-1.);
    vec3 base=colour.rgb*colour.rgb;
    float rough=surface.a, nv=sat(-dot(N,r)), nl=sat(dot(N,sun));
    float ao=ambientOcclusion(p,N,z);
    bool leaf=m==Leaves, pane=m==Glass||m==Facade;
    float shadow=night?0.:sunlight(p,N,nl,z);
    vec3 light;
    if(night) light=nightLight(base,p,N,m,(code&64)!=0,ao);
    else {
        bool dawn=sun.y<.3;
        vec3 indirect=mix(vec3(.37,.304,.253),vec3(.53,.64,.787),N.y*.5+.5);
        if(m!=Interior&&m!=Facade&&m!=Lamp) indirect*=ambient(p+eye,N,m);
        vec3 solar=dawn?vec3(3.12,1.64,.83):vec3(2.88,2.54,2.18);
        if(dawn) indirect*=vec3(.67,.69,.81);
        if(haze){solar*=.54;indirect=mix(indirect,vec3(.72,.74,.75),.44);}
        if(m==Stucco || m==Concrete || m==Stone || m==Pavers) solar*=.51;
        if(m==Asphalt) {solar*=.61;indirect+=vec3(.255,.29,.34)+.18*pow5(1.-nv);}
        if(m==Interior) {solar*=.23;indirect*=.60;}
        if(m==Paint) base*=.72;
        if(m==Facade) solar*=.29;
        if(leaf) {
            float scattering=max(0.,-dot(N,sun))*(.35+.65*pow(max(0.,dot(r,sun)),3.));
            indirect+=vec3(.43,.46,.26)*(.42+.58*shadow);
            base=mix(base,vec3(luminance(base)),.15);
            nl+=scattering*.81;
        }
        vec3 direct=solar*(nl*mix(.026,1.,shadow));
        light=base*(indirect*ao+direct*mix(.51,1.,ao));
        if(m==Lamp) light+=base*.7;
        if(nl>0. && rough<.7) {
            float nh=sat(dot(N,normalize(sun-r)));
            float a=max(.019,rough*rough);
            float den=nh*nh*(a*a-1.)+1.;
            float D=a*a/(pi*den*den);
            light+=solar*(shadow*nl*min(1.8,D*.015)*(.41+.59*nv));
        }
    }
    if(pane || m==Chrome || m==Paint || (m==Metal&&rough<.6)) {
        vec3 env=environment(reflect(r,N),p,rough);
        float f=m==Chrome?.68:pane?(m==Glass?.21:.075):m==Metal?.19:.043;
        float coat=f+(.73-f)*pow5(1.-nv);
        light=mix(light,env*ao,coat);
    }
    light=atmosphere(light,length(p),r);
    frag=vec4(develop(light),1.);
}
