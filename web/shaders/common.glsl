precision highp float;
precision highp int;
precision highp sampler2D;
precision highp sampler2DArray;
precision highp sampler2DArrayShadow;
precision highp usampler2D;

// Same order as src/Pearl.hpp and src/RenderTypes.h
const int Stucco=0, Asphalt=1, Pavers=2, Concrete=3, Stone=4, Sand=5, Grass=6, Wood=7,
          Tile=8, Metal=9, Glass=10, Water=11, Leaves=12, Bark=13, Paint=14, RoadMark=15,
          Tyre=16, Chrome=17, Lamp=18, Interior=19, Sign=20, Cloth=21, Facade=22;
const float pi=3.14159265;
uniform vec4 view[23];
#define east view[0]
#define vertical view[1]
#define front view[2]
#define eye view[3].xyz
#define time view[3].w
#define sun view[4].xyz
#define viewport view[5]
#define jitter view[6].xy
uniform bool night, haze, clearSky;
uniform int quality;
float sat(float v) {return clamp(v,0.,1.);}
float luminance(vec3 v){return dot(v,vec3(.2126,.7152,.0722));}
float pow5(float v) {float s=v*v;return v*s*s;}
float hash12(vec2 p) {
    vec3 u=fract(p.xyx*vec3(.1031,.1030,.0973));
    u+=dot(u,u.yzx+33.33);
    return fract((u.x+u.y)*u.z);
}
float noise2D(vec2 p) {
    vec2 b=floor(p), f=fract(p); f=f*f*(3.-2.*f);
    return mix(mix(hash12(b),hash12(b+vec2(1,0)),f.x),
               mix(hash12(b+vec2(0,1)),hash12(b+1.),f.x),f.y);
}
vec3 sunPosition(vec3 p,int i) {
    vec4 q=vec4(p,1.);
    int k=7+i*4;
    return vec3(dot(view[k],q),dot(view[k+1],q),dot(view[k+2],q));
}
vec3 rayFor(vec2 uv){
    vec2 ndc=2.*uv-1.-jitter;
    return front.xyz+east.xyz*(east.w*ndc.x)+vertical.xyz*(vertical.w*ndc.y);
}
vec2 projectUV(vec3 p) {
    float z=max(.001,dot(p,front.xyz));
    return .5+.5*(vec2(dot(p,east.xyz)/east.w,dot(p,vertical.xyz)/vertical.w)/z+jitter);
}
