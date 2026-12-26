// Relative coordinates keep centimetre details stable kilometres from the origin.
// All 16-byte rows up to the first options vector share the C++ ViewData layout.
struct SunMap {u:vec4f, v:vec4f, z:vec4f, size:vec4f}
struct Camera {right:vec4f, up:vec4f, forward:vec4f, eye:vec4f}
struct Fixture {position:vec4f,energy:vec4f}
struct Headlights {head:vec4f,tail:vec4f,right:vec4f,up:vec4f,forward:vec4f}
struct Car {position:vec4f,basis:vec4f,axles:vec4f}
struct Motion { x:vec4f, y:vec4f, z:vec4f }
struct Windscreen { x:vec4f, y:vec4f, z:vec4f, eye:vec4f }
struct Scene {
    cam: Camera,
    sun:vec4f, viewport:vec4f, jitter:vec4f,
    sunMaps: array<SunMap,3>, overhead:SunMap,
    mode:vec4f,     // night, haze, cloudless sky, detail level
    settings:vec4f, // sun cascades, planar reflection, history valid, sample
    old:Camera, prior:vec4f, // previous jitter, fixture count, headlights
    cached:array<SunMap,3>, offsets:array<vec4f,3>,
    probes:array<vec4f,4>,
    lamps:array<Fixture,24>, beam:array<Headlights,7>,
    means:array<vec4f,10>, counts:vec4f, cars:array<Car,32>,
    motions:array<Motion,192>,
    pane:Windscreen,
    probeOrigins:array<vec4f,4>,
    instruments:vec4f, // km/h, engine rpm, gear, vehicle yaw
}
@group(0) @binding(0) var<uniform> scene:Scene;
const PI=3.14159265;
const Stucco=0u; const Asphalt=1u; const Pavers=2u; const Concrete=3u;
const Stone=4u; const Sand=5u; const Grass=6u; const Wood=7u; const Tile=8u;
const Metal=9u; const Glass=10u; const Water=11u; const Leaves=12u; const Bark=13u;
const Paint=14u; const RoadMark=15u; const Tyre=16u; const Chrome=17u;
const Lamp=18u; const Interior=19u; const Sign=20u; const Cloth=21u; const Facade=22u;
const RearImage=23u;
fn night()->bool {return scene.mode.x>.5;}
fn luma(c:vec3f)->f32{return dot(c,vec3f(.2126,.7152,.0722));}
fn pow5(v:f32)->f32 {return v*v*v*v*v;}
fn hash(p:vec2f)->f32 {
    var q=fract(p.xyx*vec3f(.1031,.1030,.0973));
    q+=dot(q,q.yzx+33.33);
    return fract((q.x+q.y)*q.z);
}
fn noise(p:vec2f)->f32 {
    let b=floor(p);let f=fract(p);let k=f*f*(3.-2.*f);
    return mix(mix(hash(b),hash(b+vec2f(1,0)),k.x),mix(hash(b+vec2f(0,1)),hash(b+1.),k.x),k.y);
}
fn rayAt(uv:vec2f)->vec3f {
    let q=vec2f(2.,-2.)*(uv-.5)-scene.jitter.xy;
    return scene.cam.forward.xyz+scene.cam.right.xyz*(scene.cam.right.w*q.x)
            +scene.cam.up.xyz*(scene.cam.up.w*q.y);
}
fn project(p:vec3f,cam:Camera,jitter:vec2f)->vec3f {
    let z=dot(cam.forward.xyz,p);
    let screen=vec2f(dot(cam.right.xyz,p)/cam.right.w,dot(cam.up.xyz,p)/cam.up.w)/max(z,.0001);
    return vec3f(.5+vec2f(.5,-.5)*(screen+jitter),z);
}
fn sunProjection(p:vec3f,m:SunMap)->vec3f {
    let a=vec4f(p,1.);
    return vec3f(dot(a,m.u),dot(a,m.v),dot(a,m.z));
}
@vertex fn screen(@builtin(vertex_index) i:u32)->@builtin(position) vec4f {
    let uv=vec2f(f32((i<<1u)&2u),f32(i&2u));
    return vec4f(uv*2.-1.,0.,1.);
}
