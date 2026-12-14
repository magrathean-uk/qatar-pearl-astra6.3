#include <metal_stdlib>
#include "RenderTypes.h"
#include "Sky.metal.h"
#include "GoldenHour.metal.h"
#include "ClearSky.metal.h"
#include "MarineSky.metal.h"
#include "Streets.metal.h"
#include "Probes.metal.h"
#include "GroundLight.metal.h"
#include "Shore.metal.h"
#include "Haze.metal.h"
#include "BlueSky.metal.h"
using namespace metal;
#include "Breeze.metal.h"

enum Material : uint {
    Stucco, Asphalt, Pavers, Concrete, Stone, Sand, Grass, Wood, Tile, Metal,
    Glass, Water, Leaves, Bark, Paint, RoadMark, Tyre, Chrome, Lamp, Interior,
    Sign, Cloth, Facade, Count
};
#include "DayMaterials.metal.h"
#include "PetalLight.metal.h"
#include "RoadIron.metal.h"
#include "DateTrunk.metal.h"

struct Vertex {
    packed_float3 p, n;
    float u, v;
    packed_float3 c;
    uint mat;
};
static_assert(sizeof(Vertex)==48 && sizeof(ViewData)==384, "host/shader ABI");

// GeometryPack.hpp uses an absolute attribute ID. The original 48-byte
// entry points below also feed the same vertex bodies for standalone probes.
struct PackedVertex {
    packed_float3 p;
    float u, v;
    uint attributeID;
};
struct MeshAttribute {
    packed_float3 n, c;
    uint mat;
};
static_assert(sizeof(PackedVertex)==24 && sizeof(MeshAttribute)==28, "static upload ABI");
inline Vertex unpackVertex(PackedVertex v, device const MeshAttribute* attributes) {
    MeshAttribute a=attributes[v.attributeID];
    return {v.p,a.n,v.u,v.v,a.c,a.mat};
}

constexpr sampler tiled(coord::normalized, address::repeat, filter::linear,
                        mip_filter::linear, max_anisotropy(4));
constexpr sampler atlas(coord::normalized, address::clamp_to_edge, filter::linear,
                        mip_filter::linear, max_anisotropy(4));
constexpr sampler bilinear(coord::normalized, address::clamp_to_edge, filter::linear);
constexpr sampler nearest(coord::normalized, address::clamp_to_edge, filter::nearest);
constant uint collectHighlights = 1u<<7;
constant uint goldenSkyFlag = 1u<<8; // golden-hour sky layer bound (needs image sky, bit 0)
constexpr sampler pcf(coord::normalized, address::clamp_to_edge, filter::linear,
                      compare_func::less_equal);

float sq(float a) { return a*a; }
float pow5(float a) { return a*a*a*a*a; }
float3 safeUnit(float3 v) { return v*rsqrt(max(dot(v,v),1.e-16f)); }
float3 linearise(float3 x) {
    return select(x/12.92f,pow((x+.055f)/1.055f,2.4f),x>.04045f);
}
float2 octWrap(float2 v) {
    return (1-abs(v.yx))*select(float2(-1),float2(1),v>=0);
}
float2 encodeNormal(float3 n) {
    n /= max(dot(abs(n),float3(1)),1.e-8f);
    return (n.z<0 ? octWrap(n.xy) : n.xy)*.5f+.5f;
}
float3 decodeNormal(float2 packed) {
    float2 p = packed*2-1;
    float3 n = float3(p,1-abs(p.x)-abs(p.y));
    if (n.z<0) n.xy = octWrap(n.xy);
    return normalize(n);
}

// Generate periodic fields once and let hardware filter their mip chains
// at grazing angles. Fine aggregate, mineral veins and clustered pores
// need quite different spectra on a road seen from the driver's seat.
float2 hashGrid(int2 p, int period) {
    uint2 u = uint2(p)&uint(period-1);
    uint a = u.x*0x8da6b343u ^ u.y*0xd8163841u ^ 0xcb1ab31fu;
    a ^= a>>16;
    a *= 0x7feb352du;
    a ^= a>>15;
    a *= 0x846ca68bu;
    a ^= a>>16;
    return float2(uint2(a,a>>16)&65535u)/65535.f;
}
float noiseField(float2 uv, int period) {
    float2 q = uv*float(period);
    int2 p = int2(floor(q));
    float2 f = fract(q);
    f = f*f*(3-2*f);
    return mix(mix(hashGrid(p,period).x,hashGrid(p+int2(1,0),period).x,f.x),
               mix(hashGrid(p+int2(0,1),period).x,hashGrid(p+1,period).x,f.x),f.y);
}
kernel void seedNoise(texture2d<float,access::write> tile [[texture(0)]],
                      uint2 pixel [[thread_position_in_grid]]) {
    float2 uv = (float2(pixel)+.5f)/float2(tile.get_width(),tile.get_height());
    float sum = .54f*noiseField(uv,8)+.26f*noiseField(uv,16)
              + .13f*noiseField(uv,32)+.07f*noiseField(uv,64);
    float grain = hashGrid(int2(pixel),512).y;
    float bumps = .58f*noiseField(uv,64)+.27f*noiseField(uv,128)+.15f*noiseField(uv,256);
    float2 q = uv*8+.66f*float2(sum,noiseField(uv+.42f,16))+.11f*bumps;
    int2 cell = int2(floor(q));
    float first = 4, second = 4;
    for (int y=-1;y<=1;++y) for (int x=-1;x<=1;++x) {
        int2 b = cell+int2(x,y);
        float2 d = float2(b)+hashGrid(b,8)-q;
        float r = dot(d,d);
        second = min(second,max(first,r));
        first = min(first,r);
    }
    float fissure = 1-smoothstep(.002f,.055f,sqrt(second)-sqrt(first));
    tile.write(float4(sum,grain,fissure,bumps),pixel);
}

float3 positionOf(float3 local, device const ObjectData& m) {
    return m.x.xyz*local.x + m.y.xyz*local.y + m.z.xyz*local.z + float3(m.x.w,m.y.w,m.z.w);
}
// Living foliage moves in every vertex path alike (docs/Breeze.md).
float3 breezed(float3 p, float2 uv, uint mat, device const ObjectData& m, constant ViewData& v) {
    if (mat==Leaves && petalLight::tagged(uv.x,uv.y)) uv.y=petalLight::plainV(uv.x);
    return p+pearlBreeze(p,v.eyeTime.xyz,float3(m.x.w,m.y.w,m.z.w),uv,mat,v.eyeTime.w);
}
float3 inLight(float3 p, constant SunMap& map) {
    float4 x = float4(p,1);
    return float3(dot(map.u,x),dot(map.v,x),dot(map.z,x));
}
struct CutoutPixel {
    float4 position [[position]];
    float2 uv;
    uint mat [[flat]];
};
float4 atlasSample(texture2d_array<float> albedos, uint mask, uint mat, float2 uv) {
    uint bit = 1u<<mat;
    return albedos.sample(atlas,clamp(uv,float2(.00001f),float2(.99999f)),popcount(mask&(bit-1)));
}
bool branchAtlas(uint mat, float2 uv, uint mask) {
    return mat==Leaves && uv.x>=2.f && uv.x<=3.f && (mask&(1u<<Leaves));
}
void clipBranch(uint mat, float2 uv, uint mask, texture2d_array<float> albedos) {
    if (branchAtlas(mat,uv,mask) && atlasSample(albedos,mask,Leaves,uv-float2(2,0)).a<0.36f)
        discard_fragment();
}
#include "MedinaSpray.metal.h"
// Keep the unpacked fields in registers across each entry point's shared body.
__attribute__((always_inline))
inline CutoutPixel sunPixel(Vertex a, device const ObjectData& m, constant ViewData& view, uint layer) {
    medinaSpray::animate(a,m,view);
    float3 p = breezed(positionOf(a.p,m),float2(a.u,a.v),a.mat,m,view);
    return {float4(inLight(p,view.cascades[layer]),1),float2(a.u,a.v),a.mat};
}
vertex CutoutPixel sunVertex(uint index [[vertex_id]], uint instance [[instance_id]],
                        device const Vertex* vertices [[buffer(0)]],
                        device const ObjectData* objects [[buffer(1)]],
                        constant ViewData& view [[buffer(2)]], constant uint& layer [[buffer(3)]]) {
    return sunPixel(vertices[index],objects[instance],view,layer);
}
vertex CutoutPixel packedSunVertex(uint index [[vertex_id]], uint instance [[instance_id]],
                                   device const PackedVertex* vertices [[buffer(0)]],
                                   device const ObjectData* objects [[buffer(1)]],
                                   constant ViewData& view [[buffer(2)]], constant uint& layer [[buffer(3)]],
                                   device const MeshAttribute* attributes [[buffer(4)]]) {
    return sunPixel(unpackVertex(vertices[index],attributes),objects[instance],view,layer);
}
fragment void sunCutout(CutoutPixel i [[stage_in]], constant ViewData& view [[buffer(0)]],
                        texture2d_array<float> albedos [[texture(1)]]) {
    clipBranch(i.mat,i.uv,view.albedos,albedos);
}

struct TopPixel {
    float4 position [[position]];
    half3 colour;
    float2 uv;
    uint mat [[flat]];
};
__attribute__((always_inline))
inline TopPixel topPixel(Vertex a, device const ObjectData& m, constant ViewData& view) {
    medinaSpray::animate(a,m,view);
    float3 p = breezed(positionOf(a.p,m),float2(a.u,a.v),a.mat,m,view);
    return {float4(inLight(p,view.cascades[Overhead]),1),
            half3(linearise(saturate(float3(a.c)*m.tint.rgb))),float2(a.u,a.v),a.mat};
}
vertex TopPixel topVertex(uint index [[vertex_id]], uint instance [[instance_id]],
                          device const Vertex* vertices [[buffer(0)]],
                          device const ObjectData* objects [[buffer(1)]],
                          constant ViewData& view [[buffer(2)]]) {
    return topPixel(vertices[index],objects[instance],view);
}
vertex TopPixel packedTopVertex(uint index [[vertex_id]], uint instance [[instance_id]],
                                device const PackedVertex* vertices [[buffer(0)]],
                                device const ObjectData* objects [[buffer(1)]],
                                constant ViewData& view [[buffer(2)]],
                                device const MeshAttribute* attributes [[buffer(4)]]) {
    return topPixel(unpackVertex(vertices[index],attributes),objects[instance],view);
}
fragment half4 topColour(TopPixel i [[stage_in]], constant ViewData& view [[buffer(0)]],
                         texture2d_array<float> albedos [[texture(1)]]) {
    clipBranch(i.mat,i.uv,view.albedos,albedos);
    float3 c=float3(i.colour);
    if (branchAtlas(i.mat,i.uv,view.albedos)) {
        float4 leaf=atlasSample(albedos,view.albedos,Leaves,i.uv-float2(2,0));
        c*=leaf.rgb/max(leaf.a,.001f);
    }
    return half4(half3(c),half(i.mat)/255.h);
}

#include "Merchants.metal.h"
#include "SignTexture.metal.h"
#include "Night.metal.h"
#include "DrivingLights.metal.h"

struct Pixel {
    float4 position [[position]];
    float3 p;
    float3 n;
    float2 uv;
    half3 colour;
    uint mat [[flat]];
    uint dynamicObject [[flat]];
    uint room [[flat]];
    uint pane [[flat]];
    float recess; // ambient coverage 0..1 from ambient/recess.pao, 0 when neutral
};
#include "PassengerGlass.metal.h"
#include "TrafficGlass.metal.h"
// Static night Glass/Facade, other than shop rooms and cabin glass tags
// (u >= 1024), with TAA active. The Renderer leaves jitter.xy at zero when TAA
// is disabled or unavailable. Such panes beyond 18 m join TAA history.
// PEARL_PANE_HISTORY=0 compiles the earlier unaccumulated panes (test baseline).
#ifndef PEARL_PANE_HISTORY
#define PEARL_PANE_HISTORY 1
#endif
inline bool historyPane(constant ViewData& view, uint mat, uint room, float u, bool protectedObject) {
    return PEARL_PANE_HISTORY && (view.pad0&night::flag) && any(view.jitter.xy!=0.f) && !protectedObject &&
           (mat==Glass || mat==Facade) && !room && u<1024.f;
}
__attribute__((always_inline))
inline Pixel scenePixel(Vertex v, device const ObjectData& m, constant ViewData& view) {
    medinaSpray::animate(v,m,view);
    Pixel o;
    o.recess = 0;
    o.p = breezed(positionOf(v.p,m),float2(v.u,v.v),v.mat,m,view);
    // For orthogonal columns M^-T is M with each column divided by
    // its squared length. Non-uniform and mirrored scale both work.
    float3 s = float3(dot(m.x.xyz,m.x.xyz),dot(m.y.xyz,m.y.xyz),dot(m.z.xyz,m.z.xyz));
    float3 n = float3(v.n)/max(s,float3(1.e-12f));
    o.n = safeUnit(m.x.xyz*n.x+m.y.xyz*n.y+m.z.xyz*n.z);
    o.uv = float2(v.u,v.v);
    o.colour = half3(linearise(saturate(float3(v.c)*m.tint.rgb)));
    o.mat = v.mat<Count ? v.mat : uint(Stucco);
    o.room = shopRoom(v,m.tint.w);
    o.pane = night::paneKey(view.pad0,o.mat,o.p+view.eyeTime.xyz,o.n,o.uv,float3(o.colour),m.tint.w);
    // No motion vectors exist for dynamic instances or reflected content.
    // Keep them and sensitive cockpit/sign surfaces unjittered and unblended.
    bool protectedObject=m.tint.w<.5f || o.mat==Sign || o.mat==Interior || o.mat==Cloth;
    // Cast iron road covers (RoadIron.metal.h) are matte: jittered and
    // accumulated like the road they sit in, never a static reflector.
    bool reflective=o.mat==Water || o.mat==Glass || o.mat==Facade ||
                    o.mat==Paint || o.mat==Chrome || (o.mat==Metal && !roadIron::tagged(o.uv));
    float z = dot(o.p,view.forward.xyz);
    // Distant night panes are jittered like other static surfaces: their
    // reflections barely move with the camera beyond 18 m. Dynamic instances,
    // signs and water never qualify. This vertex test only sets the jitter;
    // material() classifies history per fragment, so a triangle crossing
    // 18 m does not flicker unaccumulated where its far end is jittered.
    bool distantPane=historyPane(view,o.mat,o.room,o.uv.x,protectedObject) && z>18.f;
    if (distantPane) reflective=false;
    o.dynamicObject=protectedObject ? 1u : (reflective ? 2u : 0u);
    // Infinite projection, reverse floating point Z. Leave a few mm for
    // coplanar road paint without offsetting the entire road surface.
    o.position = float4(dot(o.p,view.right.xyz)/view.right.w,
                        dot(o.p,view.up.xyz)/view.up.w,view.forward.w,
                        z-(o.mat==RoadMark ? .002f : 0.f));
    // A stationary view (pad1 bit 2) gives distant panes the full jitter to
    // accumulate subpixel coverage. While moving they take 0.22 of it, faded
    // in over 95 to 225 m: none on near bars and rails, which depth-edge
    // rejection keeps from accumulating, a little on far towers.
    if (!o.dynamicObject) {
        float coverage=distantPane && !(view.pad1&2u) ? .22f*smoothstep(95.f,225.f,z) : 1.f;
        o.position.xy += view.jitter.xy*view.viewport.zw*float2(2,-2)*o.position.w*coverage;
    }
    passenger::encode(o,v,m,s);
    traffic::encode(o,v,m,s);
    if (v.mat==Leaves && petalLight::tagged(v.u,v.v)) {
        o.uv.y=petalLight::plainV(v.u);
        o.mat=petalLight::code(v.v,m.tint.rgb,view.sun.y,view.pad0&night::flag);
    }
    return o;
}
// Also called directly by the Medina spray compute probe.
inline Pixel scenePixel(uint index, uint instance, device const Vertex* vertices,
                        device const ObjectData* objects, constant ViewData& view) {
    return scenePixel(vertices[index],objects[instance],view);
}
vertex Pixel sceneVertex(uint index [[vertex_id]], uint instance [[instance_id]],
                         device const Vertex* vertices [[buffer(0)]],
                         device const ObjectData* objects [[buffer(1)]],
                         constant ViewData& view [[buffer(2)]]) {
    return scenePixel(index,instance,vertices,objects,view);
}
vertex Pixel packedSceneVertex(uint index [[vertex_id]], uint instance [[instance_id]],
                               device const PackedVertex* vertices [[buffer(0)]],
                               device const ObjectData* objects [[buffer(1)]],
                               constant ViewData& view [[buffer(2)]],
                               device const MeshAttribute* attributes [[buffer(4)]]) {
    return scenePixel(unpackVertex(vertices[index],attributes),objects[instance],view);
}

// Mesh-local recess light (docs/RecessLight.md, docs/Recess.md). One byte per
// vertex in the same order as the vertex buffer, so the same vertex_id
// (index plus base vertex) addresses it. 255 is clear. Only the opaque G-buffer
// pass of a loaded file uses this entry point; every other pass is unchanged.
inline bool recessReceiver(uint m) {
    return m==Stucco || m==Concrete || m==Stone || m==Tile || m==Wood || m==Metal;
}
__attribute__((always_inline))
inline Pixel recessPixel(Vertex v, device const ObjectData& m, constant ViewData& view,
                         uint index, device const uchar* recess) {
    Pixel o = scenePixel(v,m,view);
    // Dynamic draws (tint.w 0) stay neutral even when they share a baked mesh.
    if (m.tint.w>=.5f && recessReceiver(o.mat))
        o.recess = 1.f-float(recess[index])*(1.f/255.f);
    return o;
}
vertex Pixel recessVertex(uint index [[vertex_id]], uint instance [[instance_id]],
                          device const Vertex* vertices [[buffer(0)]],
                          device const ObjectData* objects [[buffer(1)]],
                          constant ViewData& view [[buffer(2)]],
                          device const uchar* recess [[buffer(3)]]) {
    return recessPixel(vertices[index],objects[instance],view,index,recess);
}
vertex Pixel packedRecessVertex(uint index [[vertex_id]], uint instance [[instance_id]],
                                device const PackedVertex* vertices [[buffer(0)]],
                                device const ObjectData* objects [[buffer(1)]],
                                constant ViewData& view [[buffer(2)]],
                                device const uchar* recess [[buffer(3)]],
                                device const MeshAttribute* attributes [[buffer(4)]]) {
    return recessPixel(unpackVertex(vertices[index],attributes),objects[instance],view,index,recess);
}

// G-buffer colour.a holds an 8-bit code. The low five bits are the material,
// including the private Count code of an already-lit mirror image. The high
// three bits are a dithered recess level on eligible receivers. Glass and
// Facade instead reserve bit 5 for light behind the pane at night. Leaves
// reserve bits 6 and 7 for the divider petals in daylight (PetalLight.metal.h).
constant uint gMaterialMask = 31u, gRecessShift = 5u;
constant float gRecessLevels = 7.f;
static_assert(uint(Count) <= gMaterialMask && uint(Count)+1u <= gMaterialMask, "material code bits");
inline uint gCode(float a) { return uint(round(saturate(a)*255.f)); }
inline uint gMaterial(float a) { return gCode(a)&gMaterialMask; }
inline float gRecess(float a) { return float(gCode(a)>>gRecessShift)/gRecessLevels; }
// Unbiased: the expected level is coverage*7. Zero coverage is always level 0.
inline float gEncode(uint m, float coverage, float dither) {
    uint level = recessReceiver(m) ? min(uint(saturate(coverage)*gRecessLevels+saturate(dither)*.99999f),7u) : 0u;
    return float(m|(level<<gRecessShift))/255.f;
}
// Interleaved gradient noise, moved with the temporal jitter so accumulated
// frames average the eight levels into a smooth gradient.
inline float recessDither(float2 pixel, constant ViewData& view) {
    float2 q = floor(pixel)+view.jitter.xy*float2(47.f,71.f);
    return fract(52.9829189f*fract(dot(q,float2(.06711056f,.00583715f))));
}
// Fraction of indirect diffuse a fully covered recess loses (docs/Recess.md).
constant float recessStrength = .45f;

struct GBuffer {
    float4 colour [[color(0)]];
    float4 surface [[color(1)]];
};

float2 plane(float3 p, float3 n) {
    float3 a = abs(n);
    return a.y>=max(a.x,a.z) ? p.xz : (a.x>a.z ? p.zy : p.xy);
}
float2 jointMask(float2 metre, float2 spacing, float halfWidth) {
    float2 edge = abs(fract(metre/spacing+.5f)-.5f)*spacing;
    float2 footprint = max(fwidth(metre),float2(.00001f));
    return saturate((halfWidth-edge)/footprint+.5f)*saturate(2*halfWidth/footprint);
}
float cellVariation(float2 grid) {
    return fract(52.982f*fract(dot(floor(grid),float2(.06711056f,.00583715f))))-.5f;
}
float3 tangentBump(float3 n, float3 perturbation) {
    return safeUnit(n+perturbation-n*dot(n,perturbation));
}
#include "WaterOptics.metal.h"

struct TileData { float4 means[Count+2], modulation[Count+2]; }; // + Merchants, Hedge slots
#include "Hedge.metal.h"
#include "LeafLight.metal.h"
#include "MarsaStone.metal.h"
#include "AlhambraStone.metal.h"
#include "MarkWear.metal.h"
#include "VergeWater.metal.h"
#include "ParkApron.metal.h"
#include "Aggregate.metal.h"
#include "PoolLight.metal.h"
#if PEARL_AGGREGATE
// The ordinary material pipeline (including standalone probes) needs no
// aggregate code or texture. Only the road pipeline opts in at creation.
constant bool roadAggregate [[function_constant(1)]];
constant bool useAggregate = is_function_constant_defined(roadAggregate) ? roadAggregate : false;
#endif
// Carriageway UVs repeat every four metres. The survey tile spans 2.35 m.
// Tagged date palm trunks (DateTrunk.metal.h) sample the standard bark mapping.
inline float2 surfaceUV(uint m,float2 uv) {
    return m==Asphalt ? uv*1.702128f : (m==Bark ? dateTrunk::plain(uv) : uv);
}
// Hanging basket flower balls (EastBaskets.hpp kBloomV): solid Leaves, U .5, V -24576
// on every vertex. World-locked bougainvillea: a warped, rotated three-octave clump field sets
// where the pink masses and the leaf gaps sit; two jittered 3D petal layers on unaligned
// rotated lattices (about 4 cm bract clusters, then 2.4 cm bracts overlapping them) carry
// raspberry to light pink with white flecks, leaf where the clump thins or the vertex tint is
// green. Gaps are shaded bract or leaf, never black. Each layer and octave fades to its mean as
// its lattice approaches a pixel, so nothing shimmers or shows a grid.
namespace basketBloom {
inline bool tagged(float2 uv) { return uv.y<-24000.f && uv.y>-25000.f && uv.x>=0.f && uv.x<=1.f; }
inline float3 hash(float3 c) {
    uint3 q=uint3(int3(c)+int3(1<<20))*uint3(1597334677u,3812015801u,2798796415u);
    uint h=(q.x^q.y^q.z)*1597334677u;
    return float3(uint3(h,h*747796405u,h*2891336453u)>>8)*(1.f/16777216.f);
}
// Two orthonormal turns that keep every lattice off the world axes and off each other.
inline float3x3 turnA() { return float3x3(float3(0.f,.8f,.6f),float3(-.8f,.36f,-.48f),float3(-.6f,-.48f,.64f)); }
inline float3x3 turnB() { return float3x3(float3(.6f,0.f,-.8f),float3(.48f,.8f,.36f),float3(.64f,-.6f,.48f)); }
inline float vnoise(float3 x) {
    float3 i=floor(x), f=fract(x), u=f*f*(3.f-2.f*f);
    float a=hash(i).x, b=hash(i+float3(1,0,0)).x, c=hash(i+float3(0,1,0)).x, d=hash(i+float3(1,1,0)).x;
    float e=hash(i+float3(0,0,1)).x, g=hash(i+float3(1,0,1)).x, h=hash(i+float3(0,1,1)).x, k=hash(i+float3(1,1,1)).x;
    return mix(mix(mix(a,b,u.x),mix(c,d,u.x),u.y),mix(mix(e,g,u.x),mix(h,k,u.x),u.y),u.z);
}
// Three rotated, offset octaves; each fades to its mean .5 as its lattice nears a pixel (w).
inline float fbm(float3 x, float w) {
    float v=0.f, a=.5f, sum=0.f;
    for (int o=0; o<3; ++o) {
        v+=a*mix(vnoise(x),.5f,smoothstep(.3f,.8f,w));
        sum+=a; a*=.5f; w*=2.03f;
        x=turnA()*x*2.03f+float3(17.3f,-5.1f,9.7f);
    }
    return v/sum;
}
// Jittered 3D feature points, nearest of the 2x2x2 surrounding cells: nearest and second distance,
// and the nearest cell for its colour. A surface slicing 3D points gives petals of varied size.
struct Petal { float d1, d2; float3 cell; };
inline Petal petals(float3 x) {
    float3 b=floor(x-.5f);
    Petal r={9.f,9.f,b};
    for (int k=0; k<8; ++k) {
        float3 o=b+float3(float(k&1),float((k>>1)&1),float((k>>2)&1));
        float d=length(x-(o+.2f+.6f*hash(o)));
        if (d<r.d1) { r.d2=r.d1; r.d1=d; r.cell=o; } else r.d2=min(r.d2,d);
    }
    return r;
}
inline float3 tone(float t) {   // raspberry, magenta, hot pink, light pink (linear)
    t=saturate(t);
    return t<.4f ? mix(float3(.46f,.018f,.10f),float3(.66f,.03f,.26f),t*2.5f)
         : t<.8f ? mix(float3(.66f,.03f,.26f),float3(.86f,.09f,.40f),(t-.4f)*2.5f)
                 : mix(float3(.86f,.09f,.40f),float3(.92f,.34f,.58f),(t-.8f)*5.f);
}
inline float3 leafTone(float t) { return mix(float3(.030f,.062f,.018f),float3(.080f,.130f,.036f),saturate(t)); }
// One petal layer at lattice x: bract (or leaf) blobs over gap, with petal outlines, white flecks.
inline float3 layer(float3 x, float leafy, float tilt, float white, float3 gap, thread float& mask) {
    Petal c=petals(x);
    float3 id=hash(c.cell+53.f);
    float r=.42f+.2f*id.z;
    mask=1.f-smoothstep(r*.5f,r,c.d1);
    bool leaf=id.x<leafy;
    float3 col=leaf ? leafTone(id.y)*(.85f+.3f*id.z) : tone(id.y*.85f+tilt)*(.88f+.24f*id.z);
    if (!leaf && fract(id.y*7.31f+id.z)<white) col=mix(col,float3(.84f,.82f,.80f),1.f-smoothstep(.05f,.12f,c.d1));
    col*=mix(.8f,1.f,smoothstep(0.f,.16f,c.d2-c.d1));
    return mix(gap,col,mask);
}
inline float3 surface(float3 p, float3 tint, thread float& cavity) {
    float green=smoothstep(-.03f,.03f,tint.g-tint.r);
    float pale=smoothstep(.55f,.85f,min(tint.r,min(tint.g,tint.b)));
    // domain warp: a 9 cm field nudges both petal lattices by up to 2 cm
    float3 wq=p*11.f;
    float3 warp=float3(vnoise(wq),vnoise(turnB()*wq+3.1f),vnoise(turnA()*wq-7.7f))-.5f;
    float3 pw=p+warp*(.045f*(1.f-smoothstep(.3f,.8f,length(fwidth(wq)))));
    // clump density from 12 cm down: pink masses, thinner leafy patches, soft cavities between
    float3 cq=turnB()*pw*8.3f;
    float clump=fbm(cq,length(fwidth(cq)));
    float leafy=saturate(.16f+.55f*green+1.3f*(.5f-clump));
    float tilt=.35f*(clump-.5f)+.08f;
    float white=.18f+.5f*pale;
    float3 cellMean=mix(tone(.47f+tilt),leafTone(.5f),leafy);
    float3 gap=mix(tone(.15f+tilt)*.55f,leafTone(.35f)*.8f,leafy);
    // bract clusters, then smaller bracts overlapping them on another turn and offset
    float3 x1=turnA()*pw*25.f+float3(.37f,-.11f,.53f), x2=turnB()*pw*41.f-float3(1.9f,.7f,-2.3f);
    float f1=1.f-smoothstep(.35f,.9f,length(fwidth(x1))), f2=1.f-smoothstep(.35f,.9f,length(fwidth(x2)));
    float m1=0.f, m2=0.f;
    float3 mean1=mix(gap,cellMean,.72f);
    float3 c=mean1;
    if (f1>0.f) c=mix(mean1,layer(x1,leafy,tilt,white,gap,m1),f1);
    float3 top=cellMean;
    if (f2>0.f) top=mix(cellMean,layer(x2,leafy*1.1f,tilt+.1f,white,cellMean,m2),f2);
    c=mix(c,top,mix(.55f,.9f*m2,f2));
    float m=mix(.72f,max(m1,m2),f1);
    cavity=mix(.82f,1.f,smoothstep(.25f,.6f,clump))*mix(.86f,1.f,m);
    return c;
}
}  // namespace basketBloom
fragment GBuffer material(Pixel i [[stage_in]], constant ViewData& view [[buffer(0)]],
                          texture2d<float> noise [[texture(0)]],
                          texture2d_array<float> albedos [[texture(1)]],
                          texture2d_array<float> normals [[texture(2)]],
                          texture2d_array<float> rearViews [[texture(3)]],
                          texture2d<float> streets [[texture(4)]],
                          texture2d<float> signs [[texture(5)]],
                          texture2d<float> shore [[texture(6)]],
#if PEARL_AGGREGATE
                          texture2d<float> aggregateField [[texture(7), function_constant(useAggregate)]],
#endif
                          constant TileData& stats [[buffer(1)]]) {
    if (i.mat==passenger::marked) passenger::decode(i,view);
    if (i.mat==traffic::marked) traffic::decode(i,view);
    uint m = i.mat & gMaterialMask;
    clipBranch(m,i.uv,view.albedos,albedos);
    float3 p = i.p+view.eyeTime.xyz;
    float3 n = safeUnit(i.n);
    if (dot(n,n)<.5f) n = safeUnit(cross(dfdy(i.p),dfdx(i.p)));
    if (dot(n,i.p)>0) n = -n;
    if (m==Chrome && i.uv.x>=2048.f && i.uv.x<=2053.f) {
        uint which=uint((i.uv.x-2048.f)*.5f);
        if (which<3 && (view.pad0&(16u<<which))) {
            float u=i.uv.x-(2048.f+2.f*float(which));
            if (u>=0.f && u<=1.f && i.uv.y>=0.f && i.uv.y<=1.f) {
                // The UV contract is left-to-right from the driver's seat;
                // the rear-facing camera's screen x runs in the other direction.
                float3 image=rearViews.sample(bilinear,float2(1.f-u,i.uv.y),which).rgb;
                return {float4(image,float(Count)/255.f),float4(encodeNormal(n),.2f,0)};
            }
        }
    }
    float2 st = plane(p,n);
    float3 base = float3(i.colour);
    float rough = .75f, cavity = 1;
    float3 bump = 0;
    bool trunk = false;          // tagged Phoenix trunk band (docs/DateTrunk.md)
    float3 trunkTint = 1;
    // All fields are in metres. The larger patch and the aggregate use
    // different projections, keeping a repeated tile out of long sightlines.
    float2 rotated = float2(.823f*st.x-.568f*st.y,.568f*st.x+.823f*st.y);
    float4 coarse = noise.sample(tiled,rotated*.026f);
    float4 fine = noise.sample(tiled,st*.52f);
    float stain = coarse.r-.5f, grain = fine.g-.5f, pores = fine.a-.5f;
    float3 micro = float3(grain,pores,fine.r-.5f);
    switch (m) {
        case Asphalt: {
            float4 patch = noise.sample(tiled,st*.119f+coarse.ra*.032f);
            float grit = smoothstep(.79f,.99f,fine.g);
            float repair = smoothstep(.63f,.66f,coarse.r+patch.a*.14f+pores*.08f);
            float wear = smoothstep(.43f,.74f,patch.r+.25f*coarse.a);
            float crack = patch.b*smoothstep(.54f,.76f,coarse.a+stain*.35f);
            base *= 1+.28f*stain+0.375f*(patch.r-.5f)+.25f*pores+.34f*grain+.24f*grit;
            base *= mix(float3(1),float3(.79f,.81f,.84f),repair);
            base += wear*float3(.009f,.006f,.003f);
            cavity = 1-.53f*crack;
            rough = .82f+.13f*pores-.047f*repair-.067f*wear;
            bump = micro*.16f+float3(patch.a-.5f,0,patch.r-.5f)*.037f;
            break;
        }
        case Pavers:
        case Tile: {
            float2 spacing = m==Pavers ? float2(.215f,.108f) : float2(.39f,.39f);
            float2 q = m==Pavers ? i.uv*2.f : st;
            if (m==Pavers) q.x += fract(floor(q.y/spacing.y)*.5f)*spacing.x;
            float2 joints = jointMask(q,spacing,m==Pavers ? .003f : .0022f);
            float edge = max(joints.x,joints.y);
            float tone = cellVariation(q/spacing)*(1.f-smoothstep(.08f,.28f,length(fwidth(q))));
            base *= 1+tone*.21f+stain*.32f+grain*.18f;
            cavity = 1-edge*.46f;
            rough = (m==Tile ? .38f : .74f)+tone*.10f+edge*.14f;
            bump = micro*.075f;
            break;
        }
        case Concrete:
        case Stone:
        case Sand:
        case Stucco: {
            float variation = m==Stucco ? .08f : (m==Sand ? .24f : .16f);
            base *= 1+variation*(stain+.62f*(fine.r-.5f)+grain*.65f);
            if (m==Stone) {
                float vein = noise.sample(tiled,rotated*float2(.083f,.36f)+fine.ra*.026f).b;
                base *= 1-.095f*vein;
            }
            if (m==Concrete || m==Stucco)
                base *= 1-.10f*exp(-2.8f*abs(p.y))*(1+stain);
            rough = m==Stone ? .50f : .85f;
            bump = micro*(m==Stucco ? .065f : .11f);
            break;
        }
        case Grass: {
            float4 blades = noise.sample(tiled,rotated*float2(1.48f,.39f));
            float dry = smoothstep(.33f,.81f,coarse.r+.22f*pores);
            base *= mix(float3(.77f,.88f,.75f),float3(1.43f,1.12f,.80f),dry);
            base *= 1+grain*.45f+(blades.a-.5f)*.68f+pores*.43f;
            rough = .93f;
            bump = float3(grain,.1f,blades.a-.5f)*.58f;
            break;
        }
        case Leaves:
            if (basketBloom::tagged(i.uv)) {
                base=basketBloom::surface(p,base,cavity);
                rough=.62f;
                break;
            }
            base *= 1+.32f*stain+.16f*grain+.28f*(fine.r-.5f);
            bump = micro*.29f;
            rough = .57f+.24f*pores;
            break;
        case Wood:
        case Bark: {
            if (m==Bark && dateTrunk::tagged(i.uv)) {
                // Staggered cut leaf bases on the trunk's own U round and V up, in
                // place of the world-planar streaks below.
                dateTrunk::Surface s=dateTrunk::surface(i.uv,float3(i.colour),n,i.p);
                trunk=true; trunkTint=s.tint; rough=s.rough; bump=s.bump;
                break;
            }
            float4 fibres = noise.sample(tiled,st*float2(.82f,.093f)+coarse.ra*.049f);
            float rib = fibres.a-.5f;
            base *= 1+.32f*stain+rib*(m==Bark ? .85f : .43f)+grain*.12f;
            rough = m==Bark ? .90f : .6f;
            bump = float3(rib,pores*.12f,fibres.r-.5f)*(m==Bark ? .58f : .15f);
            break;
        }
        case RoadMark:
            cavity = .95f-.22f*smoothstep(.69f,.91f,fine.a+grain*.2f);
            rough = .68f;
            bump = micro*.07f;
            markWear::apply(i,view,noise,rotated,coarse,fine,base,rough);
            break;
        case Water: {
            if (poolLight::tagged(i.uv)) {  // PoolLight hook: Beach Centrale pool (docs/PoolLight.md)
                poolLight::apply(i.uv,i.p,p,coarse.r,view,noise,base,n,rough);
                break;
            }
            float shelter = 0;
            if(view.pad0 & 2u) {
                float open = pearlStreetLighting(streets,p,float3(0,1,0),0).visibility;
                shelter = 1-smoothstep(0.829f,0.958f,open);
            }
            n = water::normal(i.p.xz,view.eyeTime,noise,shelter);
            // The open flats return more green light than a sheltered channel.
            float shoal=noise.sample(tiled,rotated*float2(.0062f,.0087f)).r-.5f;
            float3 sandbar=float3(.0026f,.181f,.166f)*(1.f+shoal*.536f+.18f*stain);
            float3 gulf=mix(base*.37f,sandbar,.925f);
            if (pearlShoreValid(shore)) {
                // Open Gulf colour from the baked coastal guide (Shore.metal.h). Enclosed canals,
                // marina basins and inland water keep the calm colour above.
                PearlShore coast=pearlShore(shore,p.xz);
                // .b is cracked plaster. Use two rotated low-frequency fields for suspended sand.
                float plume=noise.sample(tiled,p.xz*float2(.00123f,.00171f)+float2(shoal,-shoal)*.038f).r;
                plume = .68f*plume+.32f*noise.sample(tiled,rotated*float2(.00261f,.0051f)).r;
                gulf=mix(pearlShoreColour(coast.shelf,plume,shoal+.5f),gulf,coast.shelter);
            }
            float pool=smoothstep(.365f,.47f,base.g);
            gulf=mix(gulf,base*float3(.175f,.75f,.855f),pool);
            base=mix(gulf,float3(.0023f,.072f,.052f)*(1+.31f*stain),shelter);
            rough=mix(.121f+.033f*coarse.r,.047f+.009f*coarse.r,shelter);
            break;
        }
        case Glass:
            rough = .112f;
            break;
        case Facade:
            // Subtle pane-to-pane variation on distant curtain walls.
            base *= 1+.23f*cellVariation(st/float2(1.55f,3.3f));
            rough = .142f;
            break;
        case Metal: {
            if (roadIron::tagged(i.uv)) {
                // Dry cast iron covers: own relief and the reserved roughness band.
                roadIron::Surface iron=roadIron::surface(i.uv,float3(i.colour),p,n,i.p,noise,tiled,coarse);
                base=iron.base; n=iron.n; rough=iron.rough;
                break;
            }
            rough = .32f + pores*.08f;
            // Cast bronze. Keep the eye bright while ageing the recesses.
            if (all(abs(i.uv-float2(1784.f,-1784.f))<.012f)) {
                float patina = .34f*stain+.65f*grain+.55f*pores;
                float polished = smoothstep(.46f,.91f,base.r);
                rough = mix(0.505f+pores*.12f,.37f,polished);
                float oxide = saturate(1.31f*patina+.2f);
                base *= mix(float3(.426f,.47f,.48f),float3(.94f),polished);
                base *= 1.f+patina*0.77f;
                base += oxide*float3(.0008f,.006f,.005f);
                bump = micro*0.21f;
                cavity = 0.820f;
            }
            break;
        }
        case Chrome: rough = .105f; break;
        case Paint: rough = .185f; break;
        case Tyre: rough = .82f; break;
        case Lamp: rough = .22f; break;
        case Sign: rough = .43f; break;
        case Interior:
        case Cloth:
            // Use authored UVs on moving parts to anchor the leather grain.
            base *= 1+(noise.sample(tiled,i.uv*3).g-.5f)*(m==Cloth ? .18f : .085f);
            rough = m==Cloth ? .94f : .64f;
            break;
        default: break;
    }
    if (pearlClippedLeaf(m,i.uv) && pearlHedgeTile(view.albedos)) {
        // Clipped hedge and topiary (docs/Hedge.md): world-locked leaf tile, its
        // own micro relief and roughness in place of the generic foliage noise.
        PearlHedgeSurface clipped=pearlHedge(albedos,noise,view.albedos,stats.means[pearlHedgeSlot].rgb,
                                             float3(i.colour),p,n,length(i.p));
        base=clipped.albedo;n=clipped.n;rough=clipped.rough;bump=0;
    }
    if ((view.normals & (1u<<m)) && !trunk) bump *= .25f;
    n = tangentBump(n,bump);
    uint bit = 1u<<m;
    bool atlasLeaf = branchAtlas(m,i.uv,view.albedos);
    bool atlasSign = m==Sign && i.uv.x>=2.f && i.uv.x<=3.f && (view.albedos&bit);
    bool interiorPane = m==Facade && i.uv.x>=0.f && i.uv.x<=1.f &&
                        i.uv.y>=0.f && i.uv.y<=1.f && (view.albedos&bit);
    if (atlasLeaf) {
        float4 leaf=atlasSample(albedos,view.albedos,m,i.uv-float2(2,0));
        base=float3(i.colour)*leaf.rgb/max(leaf.a,.001f);
        base*=clamp(1.f+0.36f*(leaf.a-.68f),.74f,1.2f);
        base*=pearlLeafLight(i,view,leaf);
        cavity=1;
        n=safeUnit(i.n); if (dot(n,i.p)>0) n=-n;
    } else if (i.room) {
        base=float3(i.colour)*shopAlbedo(albedos,view.albedos,i.room,i.uv,i.p,n);
        cavity=1;
    } else if (atlasSign || interiorPane) {
        float2 uv=atlasSign ? i.uv-float2(2,0) : i.uv;
        base=float3(i.colour)*(atlasSign ? signAlbedo(signs,albedos,view.albedos,uv)
                                         : atlasSample(albedos,view.albedos,m,uv)).rgb;
        // Residential glass on the top two atlas tiles. Locate the centre
        // of the physical pane once per quad, independently of the viewpoint.
        if (interiorPane && uv.y<.5f && p.y>2.7f) {
            float2 stPane=fract(uv*2.f);
            float2 dx=dfdx(uv), dy=dfdy(uv);
            float determinant=dx.x*dy.y-dy.x*dx.y;
            if (abs(determinant)>1e-12f) {
                float3 horizontal=(dfdx(i.p)*dy.y-dfdy(i.p)*dx.y)/determinant;
                float3 upright=(dfdy(i.p)*dx.x-dfdx(i.p)*dy.x)/determinant;
                float3 centre=p+(horizontal*(.5f-stPane.x)+upright*(.5f-stPane.y))*.5f;
                // Apart from a Venetian blind or sheer, let darker rooms read
                // through. Soft pleats are filtered below a pixel.
                float a=dot(centre,float3(1.656f,2.878f,.912f));
                float b=dot(centre,float3(.385f,.898f,-1.94f));
                float amount=smoothstep(-.41f,.61f,sin(a)*.54f+cos(b)*.46f);
                float2 pix=fwidth(uv)*2.f;
                float closed=smoothstep(-.043f-pix.y,.043f+pix.y,1.47f*amount-.15f-stPane.y);
                float ripple=sin(stPane.x*40.f+sin(a))*(1-smoothstep(.025f,.155f,pix.x));
                float shade=.88f+.093f*ripple+.073f*cos(b);
                float3 linen=mix(float3(.39f,.41f,.396f),float3(.52f,.494f,.394f),.5f+.5f*sin(b));
                base=mix(base,linen*shade,closed*.79f);
            }
        }
        cavity=1;
    } else if ((view.albedos & bit) && (m==Stucco || m==Asphalt || m==Pavers ||
               m==Concrete || m==Stone || m==Sand || m==Grass || m==Wood || m==Tile || m==Bark)) {
        uint layer = popcount(view.albedos&(bit-1));
        float3 ratio = albedos.sample(tiled,surfaceUV(m,i.uv),layer).rgb/max(stats.means[m].rgb,float3(.001f));
        // Centred variation preserves the artist's tint under linear lighting.
        base = mix(float3(i.colour),base,m==Asphalt ? .86f : (m==Stucco ? .67f : (m==Pavers ? .83f:.52f)))*mix(float3(1),clamp(ratio,float3(.35f),float3(2.f)),m==Asphalt ? .73f : (trunk ? .3f : .56f))
             /max(stats.modulation[m].rgb,float3(.01f));
        if(m==Grass){
            // Break up the grass tile in world space where the irrigation varies.
            float verdure=noise.sample(tiled,rotated*.00357f+fine.ga*.0009f).r-.5f;
            float irrigation=smoothstep(.19f,.74f,verdure+.64f*coarse.r+.28f*pores);
            base*=mix(float3(.724f,.811f,.76f),float3(1.18f,1.04f,.685f),irrigation);
            base*=(1.f+0.48f*verdure);
            // Pale tufts and small patches interrupt the irrigated lawn at foot level.
            float4 tufts=noise.sample(tiled,rotated*.295f+coarse.aa*.043f);
            float tufty=smoothstep(.35f,.645f,tufts.r+.21f*pores);
            float colour=smoothstep(.44f,.62f,tufts.a+.106f*stain+.065f*grain);
            base*=mix(float3(.78f,.864f,.879f),float3(1.324f,1.136f,1.056f),tufty);
            base*=mix(float3(.924f,.924f,.971f),float3(1.236f,1.059f,1.092f),colour);
        }
        if(m!=Asphalt && m!=Pavers) cavity=1;
        // Segment the pale stone at street level, with contact dirt in the joints.
        if (m==Stone && p.y<.38f && i.uv.y>=0.f && i.uv.y<=.225f) {
            float joint=jointMask(i.uv,float2(1.f,.79f),.005f).x;
            float etched=cellVariation(float2(i.uv.x,0))*(1.f-smoothstep(.12f,.85f,fwidth(i.uv.x)));
            float lo=1.f-smoothstep(.25f,.38f,p.y);
            base *= 1.f + lo*(-.17f - .40f*joint+.20f*etched+.18f*stain+.21f*pores);
        }
    }
    if (view.normals & bit) {
        float2 a = dfdx(i.uv), b = dfdy(i.uv);
        float det = a.x*b.y-b.x*a.y;
        float3 gx = dfdx(i.p), gy = dfdy(i.p);
        float3 tangent = (gx*b.y-gy*a.y)*sign(det);
        float3 bitangent = (gy*a.x-gx*b.x)*sign(det);
        uint layer = popcount(view.normals&(bit-1));
        float3 ts = normals.sample(tiled,surfaceUV(m,i.uv),layer).xyz*2-1;
        ts.xy *= m==Asphalt ? .2f : (trunk ? .11f : .26f);
        if (abs(det)>1.e-14f) {
            float3 t = safeUnit(tangent-n*dot(tangent,n));
            float3 bdir = cross(n,t)*sign(dot(cross(n,t),bitangent));
            n = safeUnit(t*ts.x+bdir*ts.y+n*max(ts.z,.03f));
        }
    }
    if (trunk) base *= trunkTint;
#if PEARL_AGGREGATE
    if (useAggregate) aggregate::apply(i,view,aggregateField,base,n,rough);
#endif
    marsaStone::apply(i,view,coarse,fine,base,cavity,n,rough);
    alhambraStone::apply(i,view,coarse,fine,base,cavity,n,rough);
    parkApron::apply(i,view,p,coarse,fine,base,n,rough);
    vergeWater::apply(i,view,p,fine,base,n,rough);
    // One spare code in the two-bit alpha distinguishes static reflectors
    // from the car. Both stay below the existing .5 temporal exclusion.
    float motionClass=i.dynamicObject ? 0.f : 1.f;
    if ((view.pad0&collectHighlights) && i.dynamicObject==2u) motionClass=1.f/3.f;
    // Night panes take their history class from this fragment's own depth,
    // not the provoking vertex: accumulated beyond 18 m, a static reflector
    // nearer. The nearer part of a triangle crossing 18 m is only partly
    // jittered: under a fifth of the jitter at 18 m on a wall from 8 to 60 m.
    if (historyPane(view,i.mat,i.room,i.uv.x,i.dynamicObject==1u))
        motionClass=dot(i.p,view.forward.xyz)>18.f ? 1.f : ((view.pad0&collectHighlights) ? 1.f/3.f : 0.f);
    float code=i.recess>0.f ? gEncode(m,i.recess,recessDither(i.position.xy,view)) : float(i.mat)/255.f;
    if (i.pane && night::window(i.pane,m,i.uv,i.room,base))
        code=float(m|night::litPane)/255.f;
    float3 surface=float3(encodeNormal(n),rough);
    if (m==Water) surface=water::pack(surface.xy,rough);
    return {float4(saturate(base*cavity),code),float4(surface,motionClass)};
}

vertex float4 fullscreen(uint index [[vertex_id]]) {
    return float4(index==1 ? 3.f : -1.f,index==2 ? 3.f : -1.f,0,1);
}
float3 rayAt(float2 uv, constant ViewData& v) {
    float2 s = (uv-v.jitter.xy*v.viewport.zw-.5f)*float2(2*v.right.w,-2*v.up.w);
    return v.forward.xyz + s.x*v.right.xyz + s.y*v.up.xyz;
}
float3 projectScreen(float3 p, constant ViewData& v) {
    float z = dot(p,v.forward.xyz);
    float2 q = float2(dot(p,v.right.xyz)/v.right.w,-dot(p,v.up.xyz)/v.up.w);
    return float3(.5f+q*(.5f/max(.001f,z))+v.jitter.xy*v.viewport.zw,z);
}
float eyeDepth(float reversed, constant ViewData& v) {
    return v.forward.w/max(reversed,1.e-8f);
}
float interleaved(float2 p) {
    return fract(52.982f*fract(dot(p,float2(.06711056f,.00583715f))));
}

float overhang(float3 p, float3 n, float2 direction, constant ViewData& v,
               depth2d<float> overhead) {
    if (n.y<.33f) return 1;
    constant SunMap& s = v.cascades[Overhead];
    float3 q = inLight(p,s);
    float fade = 1-smoothstep(.76f,.99f,max(abs(q.x),abs(q.y)));
    if (fade<=0 || q.z>=1 || q.z<=0) return 1;
    float2 uv = q.xy*float2(.5f,-.5f)+.5f;
    float sum = 0;
    // Sample a cone above the receiver, compensating for sloping ground.
    // Let a tall canopy occlude less skylight than a parked car.
    for (int i=0;i<7;++i) {
        float2 offset = direction*(.052f*float(i));
        float d = overhead.sample(nearest,uv+offset/(2*s.size.x));
        float height = (q.z-d)*s.size.w+dot(offset,n.xz)/n.y;
        sum += smoothstep(.042f,.16f,height)/(1+.12f*max(0.f,height)+.015f*sq(max(0.f,height-2.f)));
        direction = float2(-.737369f*direction.x-.67549f*direction.y,
                            .67549f*direction.x-.737369f*direction.y);
    }
    return max(.058f,1-1.153f*fade*smoothstep(.33f,.85f,n.y)*sum/7);
}

// Evaluate the near-field hemisphere and contact visibility together.
// Store linear depth for edge-aware reconstruction.
__attribute__((always_inline))
inline float4 occlusionAt(float4 frag, constant ViewData& v, depth2d<float> depth,
                          texture2d<float> surface, depth2d<float> overhead,
                          thread const night::Lights* lamps) {
    uint2 px = uint2(frag.xy)*2;
    float raw = depth.read(px);
    if (raw<=0) return float4(1,1,0,1);
    float z = eyeDepth(raw,v);
    if (z>175.f) return float4(1,1,z,1);
    float2 uv = (float2(px)+.5f)*v.viewport.zw;
    float4 s = surface.read(px);
    float2 offset = s.w<.5f ? v.jitter.xy*v.viewport.zw : float2(0);
    float3 p = rayAt(uv+offset,v)*z;
    float3 n = decodeNormal(s.xy);
    float jitter = hashGrid(int2(frag.xy),4096).x;
    float radius = clamp(z*.19f,.12f,2.45f);
    float screenRadius = min(radius*v.viewport.y/(2*z*v.up.w),94.f);
    float angle = jitter*6.2831853f;
    float2 dir = float2(cos(angle),sin(angle));
    float occ = 0, sky = 0;
    for (int tap=0;tap<12;++tap) {
        float r = (float(tap)+.5f)/12;
        float2 q = uv+dir*(1.6f+screenRadius*r*r)*v.viewport.zw;
        dir = float2(-.737369f*dir.x-.67549f*dir.y,.67549f*dir.x-.737369f*dir.y);
        if (any(q<0) || any(q>=1)) continue;
        uint2 at = uint2(q*v.viewport.xy);
        float d = eyeDepth(depth.read(at),v);
        float3 delta = rayAt((float2(at)+.5f)*v.viewport.zw,v)*d-p;
        float l2 = dot(delta,delta)+.00001f;
        float3 a = delta*rsqrt(l2);
        float horizon = saturate(dot(n,a)-.093f);
        float w = horizon*sq(saturate(1-l2/(radius*radius)));
        occ += w;
        sky += w*saturate(.54f+.58f*a.y);
    }
    float ao = max(.156f,1-occ*.37f)*overhang(p,n,dir,v,overhead);
    float skyOpen = max(.16f,1-sky*.395f);
    float contact = 1;
    float3 direction=v.sun.xyz;
    float share=1.f, localShadow=1.f;
    if (lamps) {
        if (z>=48.f) return float4(ao,1,z,skyOpen);
        night::KeyLight key=night::dominant(*lamps,p+v.eyeTime.xyz,n);
        direction=safeUnit(key.direction);
        share=key.share;
        localShadow=night::shadow(key,p,n,v,overhead);
    }
    float nl = dot(n,direction);
    if (nl>.06f && z<48.f) {
        float reach = clamp(z*.08f,.10f,.75f);
        float bias = .002f+z*.00065f;
        for (int k=0;k<8;++k) {
            float t = (float(k)+.45f+jitter*.52f)*.125f;
            float3 q = projectScreen(p+n*bias+direction*(reach*t*t),v);
            if (any(q.xy<0) || any(q.xy>=1) || q.z<v.forward.w) break;
            float delta = q.z-eyeDepth(depth.sample(nearest,q.xy),v);
            if (delta>bias && delta<.029f+.16f*t+z*.0015f) {
                contact = .12f+.88f*smoothstep(.50f,1.f,t);
                break;
            }
        }
        if (lamps) contact=min(localShadow,mix(1.f,contact,share));
        contact = mix(contact,1.f,smoothstep(29.f,48.f,z));
    }
    return float4(ao,contact,z,skyOpen);
}

// Compile the two directions separately. Sharing a runtime branch here can
// change the last bits of daytime horizon taps on otherwise identical frames.
fragment float4 occlusion(float4 frag [[position]], constant ViewData& v [[buffer(0)]],
                          depth2d<float> depth [[texture(0)]],
                          texture2d<float> surface [[texture(1)]],
                          depth2d<float> overhead [[texture(2)]]) {
    return occlusionAt(frag,v,depth,surface,overhead,nullptr);
}
fragment float4 nightOcclusion(float4 frag [[position]], constant ViewData& v [[buffer(0)]],
                               constant NightGrid& grid [[buffer(3)]],
                               device const NightEmitter* emitters [[buffer(4)]],
                               device const NightRange* ranges [[buffer(5)]],
                               device const uint* indices [[buffer(6)]],
                               depth2d<float> depth [[texture(0)]],
                               texture2d<float> surface [[texture(1)]],
                               depth2d<float> overhead [[texture(2)]]) {
    night::Lights lights{grid,emitters,ranges,indices};
    return occlusionAt(frag,v,depth,surface,overhead,&lights);
}
float3 visibilityAt(float2 pixel, float z, texture2d<float> ambient, float2 slope=float2(0)) {
    if (z>175.f) return 1;
    float2 uv = pixel*.5f-.5f;
    int2 corner = int2(round(uv));
    int2 last = int2(ambient.get_width(),ambient.get_height())-1;
    float2 f = uv-float2(corner);
    float3 sum = .0001f;
    float total = .0001f;
    float scale = 1/(.022f+z*.012f);
    for (int y=-1; y<=1; ++y) for (int x=-1; x<=1; ++x) {
        float4 a = ambient.read(uint2(clamp(corner+int2(x,y),int2(0),last)));
        float2 offset = float2(x,y)-f;
        float weight = sq(saturate(1-.25f*dot(offset,offset)));
        // Half-resolution taps live at centres of even full-size pixels.
        // On receding roads compare depth on the receiver plane, otherwise
        // every other row can lose all nine contact samples.
        float corrected = a.z*(1.f+dot(slope,2.f*offset-.5f));
        float w = weight*sq(saturate(1-abs(corrected-z)*scale));
        sum += a.xyw*w;
        total += w;
    }
    return mix(sum/total,float3(1),smoothstep(105.f,175.f,z));
}

// Filter a projected sun disc. A blocker estimate widens the kernel only
// where receivers separate from casters. Correct receiver depth per tap on
// sloped surfaces, where a constant depth bias would detach the shadow.
float sunSlice(float3 p, float3 n, float nl, uint layer,
               constant ViewData& view, depth2d_array<float> maps) {
    constant SunMap& s = view.cascades[layer];
    float texel = max(s.size.y,s.size.z);
    float normalBias = texel*(.18f+.78f*sqrt(saturate(1-nl*nl)));
    float3 q = inLight(p+n*normalBias,s);
    float2 uv = q.xy*float2(.5f,-.5f)+.5f;
    float z = q.z-(.0018f+.12f*texel)/s.size.w;
    float2 slope = float2(dot(n,normalize(s.u.xyz)),-dot(n,normalize(s.v.xyz)))
                 * s.size.yz/(max(nl,.22f)*s.size.w);
    constexpr float pixel = 1.f/float(ShadowPixels);
    float blocker = maps.sample(nearest,uv,layer);
    float separation = saturate(z-blocker)*s.size.w;
    float radius = clamp(.82f+.0047f*separation/texel,.82f,3.15f);
    float light = 0;
    for (int y=-1; y<=1; ++y) for (int x=-1; x<=1; ++x) {
        float2 step = float2(x,y)*radius;
        float weight = (x==0 ? 2.f : 1.f)*(y==0 ? 2.f : 1.f);
        light += weight*maps.sample_compare(pcf,uv+step*pixel,layer,z+dot(slope,step));
    }
    return light*(1.f/16.f);
}
float sunlight(float3 p, float3 n, float nl, float z,
               constant ViewData& v, depth2d_array<float> maps) {
    if (nl<=0 || z>=v.cascades[CascadeCount-1].size.x) return 1;
    uint i = z<v.cascades[0].size.x ? 0u : (z<v.cascades[1].size.x ? 1u : 2u);
    float limit = v.cascades[i].size.x;
    float light = sunSlice(p,n,nl,i,v,maps);
    if (z>limit*.87f) {
        float next = i+1<CascadeCount ? sunSlice(p,n,nl,i+1,v,maps) : 1;
        light = mix(light,next,smoothstep(.87f*limit,limit,z));
    }
    return light;
}

float3 horizon(float mu) {
    return float3(1.5f,1.426f,1.385f)+float3(.56f,.38f,.21f)*pow(saturate(mu),5.f);
}
float3 skyColour(float3 ray, float3 sun) {
    float altitude = saturate(ray.y);
    float mu = dot(ray,sun);
    float3 tint = mix(float3(.55f,.726f,1.04f),float3(.239f,.431f,.776f),altitude);
    float3 sky = mix(tint,horizon(mu),exp(-6.3f*altitude));
    // A solar radius of 0.266 degrees and a forward scattering aureole.
    float d2 = dot(ray-sun,ray-sun);
    float disc = 1-smoothstep(.0038f*.0038f,.00545f*.00545f,d2);
    float glow = .032f/(d2+.009f)+.003f/(d2+.00019f);
    sky += float3(1,.807f,.53f)*(glow+disc*75)*smoothstep(-.075f,.045f,sun.y);
    return sky;
}
// The panorama includes its own solar disc and lens flare. Bound its peaks
// before scene exposure; the separate shadowed directional sun carries that
// energy. Never project the photographed lower hemisphere onto the scene.
// Golden-hour blend weight: zero (day sky untouched) without the layer or
// with the sun above y=.325.
float goldenWeight(uint flags, float3 sun) {
    return (flags&goldenSkyFlag) ? pearlGoldenWeight(sun.y) : 0.f;
}
// Specular sky radiance, day panorama blended into the golden-hour layer.
// Each side is only sampled when its weight is non-zero.
float3 skyTap(texture2d<float> sky, texture2d<float> golden, float3 d, float3 sun, float rough, float g) {
    if (g<=0) return pearlSkySpecular(sky,d,sun,rough);
    float3 low=pearlGoldenSky(golden,d,sun,rough);
    return g>=1 ? low : mix(pearlSkySpecular(sky,d,sun,rough),low,g);
}
float3 imageSky(texture2d<float> sky, texture2d<float> golden, float3 ray, float3 sun, float rough, uint flags) {
    float g=goldenWeight(flags,sun);
    float3 above=safeUnit(float3(ray.x,max(ray.y,.012f),ray.z));
    float3 hdr=skyTap(sky,golden,above,sun,rough,g);
    float cosSun=clamp(dot(above,sun),-1.f,1.f);
    float nearSun=1-smoothstep(.20f,.36f,acos(cosSun));
    if (nearSun>0) {
        float3 axis=abs(sun.y)<.9f ? float3(0,1,0) : float3(1,0,0);
        float3 x=safeUnit(cross(sun,axis));
        float3 y=cross(sun,x);
        float3 a=safeUnit(x*.92388f+y*.38268f);
        float3 b=cross(sun,a);
        float3 p=skyTap(sky,golden,safeUnit(sun*.92106f+a*.38942f),sun,rough,g);
        float3 q=skyTap(sky,golden,safeUnit(sun*.92106f-a*.38942f),sun,rough,g);
        float3 r=skyTap(sky,golden,safeUnit(sun*.92106f+b*.38942f),sun,rough,g);
        float3 t=skyTap(sky,golden,safeUnit(sun*.92106f-b*.38942f),sun,rough,g);
        float2 offset=clamp(float2(dot(above,a),dot(above,b))/.38942f,-1.f,1.f);
        float3 reference=(p+q+r+t)*.25f+(p-q)*(.5f*offset.x)+(r-t)*(.5f*offset.y);
        hdr=mix(hdr,max(reference,float3(0)),nearSun);
    }
    return min(hdr,float3(.18f))*5.f;
}
// The diffuse convolution contains the source sun. Estimate its cosine
// lobe in source coordinates and remove it before adding the shadowed sun.
float3 diffuseSkyWithoutSun(texture2d<float> sky, float3 normal, float3 sun) {
    float2 uv=pearlSkyUV(normal,sun);
    float longitude=(uv.x-.5f)*(2.f*M_PI_F), latitude=uv.y*M_PI_F;
    float3 sourceDirection=float3(sin(latitude)*cos(longitude),cos(latitude),sin(latitude)*sin(longitude));
    float solar=saturate(dot(sourceDirection,pearlSkySourceSun));
    float3 irradiance=pearlSkyDiffuse(sky,normal,sun)-float3(.56f,.55f,.54f)*solar;
    return max(irradiance,float3(.012f,.018f,.028f));
}
float3 sceneSky(texture2d<float> sky, texture2d<float> golden, float3 ray, float3 sun, uint flags, float rough) {
    if (flags&night::flag) return night::sky(ray);
    if (!(flags&1u)) return skyColour(ray,sun);
    float3 image=imageSky(sky,golden,ray,sun,rough,flags);
    // Dusty Gulf horizon lifts the sky and gives the short path overhead more blue.
    float alt=max(0.f,ray.y);
    float cosS=clamp(dot(ray,sun),-1.f,1.f);
    float amber=1-smoothstep(.04f,.33f,sun.y);
    float dust=pearlHazeDust(flags,sun);
    float clearDay=(1.f-step(.001f,dust))*smoothstep(.19f,.36f,sun.y);
    float lobe=pow(saturate(cosS),7.f);
    float3 horizonL=mix(float3(2.180f,2.170f,2.110f),mix(float3(1.38f,.96f,.721f),float3(2.63f,1.304f,.597f),lobe),amber);
    float3 zenith=image*float3(.45f,.74f,1.02f)+float3(.006f,.121f,.335f);
    zenith=mix(zenith,horizonL,mix(.069f,.054f,clearDay)*(1.f-amber));
    zenith*=mix(float3(1),float3(.815f,.756f,.671f),amber);
    float3 skyL=mix(zenith,horizonL,exp(-alt*mix(11.8f,7.1f,amber)));
    skyL.b*=1.f+.30f*clearDay;
    // A distant horizontal layer of fine ice crystals. Broad prevailing wind
    // with smaller sheared streaks. Fade their contrast into the dust.
    if(alt>.035f && rough<.35f) {
        float2 at=ray.xz/(alt+.096f);
        float2 st=float2(dot(at,float2(.74f,.67f)),dot(at,float2(-.67f,.74f)));
        float bend=noiseField(st*.093f+.212f,8);
        st*=(float2(.51f,1.18f)+.12f*bend);
        st.y+=.28f*bend;
        float scud=noiseField(st*.24f,8)*.31f+noiseField(st*.23f,16)*.19f+
                   noiseField(st*.21f,32)*.11f+noiseField(st*.205f,64)*.08f+
                   noiseField(st*.106f,4)*.31f;
        float veil=smoothstep(.42f,.76f,scud)*smoothstep(.035f,.26f,alt);
        float cover=mix(.285f,.224f,clearDay)+.51f*amber;
        skyL=mix(skyL,horizonL*mix(1.16f,mix(.38f,.89f,lobe),amber),cover*veil)+amber*veil*float3(.117f,.067f,.029f);
    }
    // Clear day: measured cirrus wisps from the golden layer (docs/ClearSky.md).
    float wisp=(flags&goldenSkyFlag) ? pearlClearSkyWeight(clearDay,alt,rough) : 0.f;
    if (wisp>0) skyL=pearlClearSky(golden,skyL,ray,sun,alt,lobe,rough,wisp);
    // Clear day: tone rolloff by sun and ray elevation (docs/MarineSky.md).
    float marine=pearlMarineSkyWeight(clearDay,rough);
    if (marine>0) skyL=pearlMarineSky(skyL,alt,cosS,sun.y,marine);
    // Optional cloudless Gulf daylight, B or --blue-sky (docs/BlueSky.md).
    float blue=pearlBlueSkyWeight(flags,clearDay);
    if (blue>0) skyL=pearlBlueSky(skyL,alt,cosS,blue);
    float scattering=mix(.053f,.029f,clearDay)/(1.016f-cosS);
    if (dust>0) {
        // Marine haze: forward-scattered sunlight spreads into a pearl veil.
        skyL=mix(skyL,pearlHazeVeil(horizonL,alt,amber),dust);
        scattering*=1.f-.79f*dust;
    }
    // Golden hour: the photographed cloud deck as real radiance, warmed and
    // capped below its own sun so the single procedural disc stays the sun.
    float g=goldenWeight(flags,sun);
    if (g>0) {
        float3 upper=safeUnit(float3(ray.x,max(.009f,ray.y),ray.z));
        float3 photons=pearlGoldenSky(golden,upper,sun,rough);
        float3 cloud=min(photons,float3(.94f))*float3(6.25f,5.02f,4.05f);
        float3 amberSky=mix(cloud,horizonL,.60f*exp(-alt*13.9f));
        skyL=mix(skyL,amberSky,.795f*g);
        scattering*=mix(1.f,.41f,g);
        if (dust>0) {
            // Soften the photographed deck the way the dust softens the veil.
            float grey=dot(skyL,float3(.2126f,.7152f,.0722f));
            skyL=mix(skyL,grey*float3(1.07f,.99f,.90f),.30f*dust*g);
        }
    }
    float disc=smoothstep(.999980f,.999995f,cosS);
    return skyL+mix(float3(1,.815f,.53f),float3(.797f,.411f,.142f),amber)*(scattering+disc*33.f);
}
float3 atmospheric(float3 colour, float3 ray, float dist, float3 sun) {
    float density = .00068f+.00054f*exp(-abs(ray.y)*8.f);
    float transmission = exp(-density*max(dist-7.f,0.f));
    return mix(horizon(dot(ray,sun)),colour,transmission);
}

// Compact forward pass for a rear-view surface. It sees the real static and
// dynamic scene but does not recursively render mirrors or water reflections.
fragment float4 rearSky(float4 frag [[position]], constant ViewData& view [[buffer(0)]],
                        texture2d<float> sky [[texture(0)]],
                        texture2d<float> golden [[texture(1)]]) {
    float3 ray=normalize(rayAt(frag.xy*view.viewport.zw,view));
    return float4(sceneSky(sky,golden,ray,view.sun.xyz,view.pad0,0),1);
}
fragment float4 rearMaterial(Pixel i [[stage_in]],constant ViewData& view [[buffer(0)]],
                             constant TileData& stats [[buffer(1)]],
                             constant NightGrid& grid [[buffer(3)]],
                             device const NightEmitter* emitters [[buffer(4)]],
                             device const NightRange* ranges [[buffer(5)]],
                             device const uint* indices [[buffer(6)]],
                             constant DriveLightBuffer& cars [[buffer(7)]],
                             device const uchar2* blockers [[buffer(8)]],
                             texture2d_array<float> albedos [[texture(0)]],
                             texture2d<float> skyDiffuse [[texture(1)]],
                             texture2d<float> signs [[texture(2)]]) {
    if (i.mat==passenger::marked) passenger::decode(i,view);
    if (i.mat==traffic::marked) traffic::decode(i,view);
    uint m=i.mat & gMaterialMask;clipBranch(m,i.uv,view.albedos,albedos);
    float3 n=safeUnit(i.n);if(dot(n,i.p)>0)n=-n;
    float3 base=float3(i.colour);uint bit=1u<<m;
    if (branchAtlas(m,i.uv,view.albedos)) {
        float4 leaf=atlasSample(albedos,view.albedos,m,i.uv-float2(2,0));
        base*=leaf.rgb/max(leaf.a,.001f);
    } else if (pearlClippedLeaf(m,i.uv) && pearlHedgeTile(view.albedos)) {
        base*=pearlHedgeAlbedo(albedos,view.albedos,stats.means[pearlHedgeSlot].rgb,i.p+view.eyeTime.xyz,n);
    } else if (i.room) {
        base*=shopAlbedo(albedos,view.albedos,i.room,i.uv,i.p,n);
    } else if ((m==Sign && i.uv.x>=2 && i.uv.x<=3 && (view.albedos&bit)) ||
               (m==Facade && i.uv.x>=0 && i.uv.x<=1 && i.uv.y>=0 && i.uv.y<=1 && (view.albedos&bit))) {
        float2 uv=m==Sign ? i.uv-float2(2,0) : i.uv;
        base*=(m==Sign ? signAlbedo(signs,albedos,view.albedos,uv) : atlasSample(albedos,view.albedos,m,uv)).rgb;
    } else if ((view.albedos&bit) && (m==Stucco || m==Asphalt || m==Pavers || m==Concrete || m==Stone ||
               m==Sand || m==Grass || m==Wood || m==Tile || m==Bark)) {
        uint layer=popcount(view.albedos&(bit-1));
        float3 ratio=albedos.sample(tiled,surfaceUV(m,i.uv),layer).rgb/max(stats.means[m].rgb,float3(.001f));
        base*=mix(float3(1),clamp(ratio,float3(.35f),float3(2.f)),.48f)/max(stats.modulation[m].rgb,float3(.01f));
    }
    marsaStone::rear(i,view,base,n);
    alhambraStone::rear(i,view,base,n);
    if (view.pad0&night::flag) {
        night::Lights lights{grid,emitters,ranges,indices};
        bool lit=night::window(i.pane,m,i.uv,i.room,base);
        float3 world=i.p+view.eyeTime.xyz;
        float3 light=night::shade(lights,view.pad0,m,base,lit,world,i.p,n,.4f,float3(1),1.f);
        return float4(light+drive::spill(cars,blockers,world,n,-safeUnit(i.p),base,m,1.f),1);
    }
    float nl=saturate(dot(n,view.sun.xyz));
    float3 sky=(view.pad0&1u)?min(diffuseSkyWithoutSun(skyDiffuse,n,view.sun.xyz),float3(.16f))*5.f
                             : float3(.57f,.696f,.872f)*(.58f+.42f*n.y);
    float3 light=base*(sky+float3(.25f,.21f,.17f)+float3(1.56f,1.36f,1.043f)*nl);
    if(m==Leaves)light+=base*float3(.2f,.18f,.08f)*saturate(-dot(n,view.sun.xyz));
    if(m==Lamp)light+=base;
    if(m==Water)light=base*float3(.45f,.8f,.85f);
    float3 seen=atmospheric(light,safeUnit(i.p),length(i.p),view.sun.xyz);
    float dust=pearlHazeDust(view.pad0,view.sun.xyz);
    if (dust>0) {
        // Same dust as the main pass, so distant cues in the mirror soften alike.
        bool own=m==Interior || m==Cloth || m==Tyre || m==Sign || m==Lamp;
        float3 tint=pearlHazeSolar(dust)*.5f+pearlHazeIndirect(dust)*.5f;
        float lowSun=1.f-smoothstep(.04f,.33f,view.sun.y);
        float fog=1.f-exp(-.00063f*dust*max(length(i.p)-9.f,0.f));
        seen=mix(seen*(own ? pearlHazeNeutral(tint) : tint),pearlHazeMirrorAir(lowSun),fog);
    }
    return float4(seen,1);
}

// A clipped, one-third-linear-resolution rendering of the actual waterfront.
// Store reciprocal mirrored eye depth in alpha so ripple displacement starts
// at zero where a quay meets the water.
struct MirrorPixel {
    float4 position [[position]];
    float clip [[clip_distance]] [1];
    float3 p;
    half3 n;
    half3 base;
    float2 uv;
    uint mat [[flat]];
    uint room [[flat]];
    uint pane [[flat]];
};
__attribute__((always_inline))
inline MirrorPixel mirrorPixel(Vertex a, device const ObjectData& m, constant ViewData& v) {
    medinaSpray::animate(a,m,v);
    MirrorPixel o;
    o.p = breezed(positionOf(a.p,m),float2(a.u,a.v),a.mat,m,v);
    o.clip[0] = a.mat==Water ? -1.f : o.p.y-v.sun.w;
    float3 q = o.p;
    q.y = 2*v.sun.w-q.y;
    o.position = float4(dot(q,v.right.xyz)/(1.12f*v.right.w),
                        dot(q,v.up.xyz)/(1.12f*v.up.w),v.forward.w,dot(q,v.forward.xyz));
    // The receiving water is excluded from temporal jitter and history.
    float3 inv = float3(a.n)/max(float3(dot(m.x.xyz,m.x.xyz),dot(m.y.xyz,m.y.xyz),
                                          dot(m.z.xyz,m.z.xyz)),float3(1.e-12f));
    o.n = half3(safeUnit(m.x.xyz*inv.x+m.y.xyz*inv.y+m.z.xyz*inv.z));
    o.base = half3(linearise(saturate(float3(a.c)*m.tint.rgb)));
    o.uv = float2(a.u,a.v);
    o.mat = a.mat;
    o.room = shopRoom(a,m.tint.w);
    o.pane = night::paneKey(v.pad0,o.mat,o.p+v.eyeTime.xyz,float3(o.n),o.uv,float3(o.base),m.tint.w);
    return o;
}
vertex MirrorPixel mirrorVertex(uint index [[vertex_id]], uint instance [[instance_id]],
                                device const Vertex* vertices [[buffer(0)]],
                                device const ObjectData* objects [[buffer(1)]],
                                constant ViewData& v [[buffer(2)]]) {
    return mirrorPixel(vertices[index],objects[instance],v);
}
vertex MirrorPixel packedMirrorVertex(uint index [[vertex_id]], uint instance [[instance_id]],
                                      device const PackedVertex* vertices [[buffer(0)]],
                                      device const ObjectData* objects [[buffer(1)]],
                                      constant ViewData& v [[buffer(2)]],
                                      device const MeshAttribute* attributes [[buffer(4)]]) {
    return mirrorPixel(unpackVertex(vertices[index],attributes),objects[instance],v);
}
struct MirrorFragment {
    float4 position [[position]];
    float3 p;
    half3 n;
    half3 base;
    float2 uv;
    uint mat [[flat]];
    uint room [[flat]];
    uint pane [[flat]];
};
fragment float4 waterfront(MirrorFragment i [[stage_in]], constant ViewData& v [[buffer(0)]],
                           constant NightGrid& grid [[buffer(3)]],
                           device const NightEmitter* emitters [[buffer(4)]],
                           device const NightRange* ranges [[buffer(5)]],
                           device const uint* indices [[buffer(6)]],
                           constant DriveLightBuffer& cars [[buffer(7)]],
                           device const uchar2* blockers [[buffer(8)]],
                           depth2d_array<float> maps [[texture(0)]],
                           texture2d_array<float> albedos [[texture(1)]],
                           texture2d<float> skySpec [[texture(2)]],
                           texture2d<float> skyDiffuse [[texture(3)]],
                           texture2d<float> golden [[texture(4)]]) {
    clipBranch(i.mat,i.uv,v.albedos,albedos);
    float3 n = safeUnit(float3(i.n));
    float3 q = i.p;
    q.y -= 2*v.sun.w;
    if (dot(q,n)>0) n = -n;
    float z = 1/i.position.w;
    float3 base=float3(i.base);
    if (branchAtlas(i.mat,i.uv,v.albedos)) {
        float4 leaf=atlasSample(albedos,v.albedos,Leaves,i.uv-float2(2,0));
        base*=leaf.rgb/max(leaf.a,.001f);
    } else if (i.room) {
        base*=shopAlbedo(albedos,v.albedos,i.room,i.uv,q,n);
    } else if ((v.pad0&night::flag) && i.mat==Facade && (v.albedos&(1u<<Facade)) &&
               all(i.uv>=0) && all(i.uv<=1)) {
        base*=atlasSample(albedos,v.albedos,Facade,i.uv).rgb;
    }
    if (v.pad0&night::flag) {
        night::Lights lights{grid,emitters,ranges,indices};
        bool lit=night::window(i.pane,i.mat,i.uv,i.room,base);
        float3 world=i.p+v.eyeTime.xyz;
        float3 light=night::shade(lights,v.pad0,i.mat,base,lit,world,q,n,.4f,float3(1),1.f);
        return float4(light+drive::spill(cars,blockers,world,n,-safeUnit(q),base,i.mat,1.f),i.position.w);
    }
    uint layer = z<v.cascades[0].size.x ? 0u : (z<v.cascades[1].size.x ? 1u : 2u);
    constant SunMap& s = v.cascades[layer];
    float3 l = inLight(i.p+n*max(s.size.y,s.size.z),s);
    float shadow = 1;
    if (all(abs(l.xy)<1) && l.z>0 && l.z<1)
        shadow = maps.sample_compare(pcf,l.xy*float2(.5f,-.5f)+.5f,layer,l.z);
    float3 indirect = (v.pad0&1u) ? min(diffuseSkyWithoutSun(skyDiffuse,n,v.sun.xyz),float3(.16f))*5.f
                                  : float3(.45f,.51f,.61f)*(.88f+.28f*n.y);
    // Match the reflected fronts to the changing sun above the water.
    float lowSun=1.f-smoothstep(.04f,.33f,v.sun.y);
    indirect*=mix(float3(1),float3(.637f,.641f,.75f),lowSun);
    float3 direct = mix(float3(1.73f,1.44f,1.088f),float3(1.928f,1.f,.478f),lowSun)*saturate(dot(n,v.sun.xyz))*shadow;
    float dust=pearlHazeDust(v.pad0,v.sun.xyz);
    if (dust>0) {
        indirect*=pearlHazeIndirect(dust);
        direct*=pearlHazeSolar(dust);
    }
    float3 c = base*(indirect+direct);
    float3 haze=sceneSky(skySpec,golden,safeUnit(float3(q.x,.06f,q.z)),v.sun.xyz,v.pad0,.6f);
    float transmission=exp(-.0009f*max(length(q)-7.f,0.f));
    if (dust>0) transmission=pow(transmission,pearlHazeExtinction(dust));
    float aureole=pow(saturate(dot(safeUnit(q),v.sun.xyz)),8.f);
    transmission=pow(transmission,1.f+lowSun*(.46f+1.51f*aureole));
    haze=mix(haze,mix(float3(.401f,.309f,.252f),float3(1.7f,.883f,.36f),aureole),lowSun);
    return float4(mix(haze,c,transmission),i.position.w);
}

float3 reflectance(uint m, float3 c) {
    if (m==Chrome) return mix(float3(.52f),c,.47f);
    if (m==Metal) return mix(float3(.055f),c,.70f);
    if (m==Water) return .0204f;
    if (m==Paint || m==Glass || m==Facade) return .048f;
    if (m==Tyre || m==Cloth || m==Interior) return .017f;
    return .034f;
}
float3 fresnel(float3 f0, float cosine) {
    return mix(f0,float3(1),pow5(saturate(1-cosine)));
}
float coatReflection(float cosine) {
    // Two dielectric interfaces, including internal bounces. Reserve that
    // energy before lighting the pigmented base so a pale bonnet still
    // picks up dark window frames and trees at grazing angles.
    float f = .048f+.952f*pow5(saturate(1-cosine));
    return 2*f/(1+f);
}
float3 specular(float3 n, float3 v, float3 l, float nl, float nv, float rough, float3 f0) {
    float3 h = safeUnit(v+l);
    float nh = saturate(dot(n,h));
    // GGX, height-correlated Smith visibility, Schlick Fresnel. Irradiance
    // is expressed relative to a Lambertian white, cancelling the pi.
    float a2 = max(.00048f,sq(sq(rough)));
    float d = a2/sq(1+nh*nh*(a2-1));
    float gv = nl*sqrt(nv*nv*(1-a2)+a2);
    float gl = nv*sqrt(nl*nl*(1-a2)+a2);
    return fresnel(f0,saturate(dot(v,h)))*(.5f*d/max(.0001f,gv+gl));
}
// Blue-sky daylight, midday23/pearl. Meter the camera, never the receiver.
struct StreetExposure { float noon, meter; };
inline float streetGain(StreetExposure e) { return 1.f+e.meter*1.38f; }
inline StreetExposure streetExposure(texture2d<float> streets, float3 eye, float3 sun, uint flags) {
    if (!(flags&pearlBlueSkyFlag) || (flags&3u)!=3u || (flags&night::flag) ||
        sun.y<=.19f || pearlHazeDust(flags,sun)>0.f) return {0.f,0.f};
    const float2 extent=float2(7837.5f,5706.25f);
    float2 local=eye.xz+float2(4200.f,3400.f);
    float2 edge=min(local,extent-local);
    if (any(edge<=0.f)) return {0.f,0.f};
    // Fade both effects only where the 10 m footprint crosses the field edge.
    float noon=smoothstep(.19f,.36f,sun.y)*smoothstep(0.f,5.f,min(edge.x,edge.y));
    float2 b=local/extent, step5=5.f/extent;
    float2 other=float2(step5.x,-step5.y);
    float4 skyRoom=streets.sample(pearlStreetsSampler,b)*.36f+.16f*(
        streets.sample(pearlStreetsSampler,b+step5)+streets.sample(pearlStreetsSampler,b-step5)+
        streets.sample(pearlStreetsSampler,b+other)+streets.sample(pearlStreetsSampler,b-other));
    float height=skyRoom.b*510.f;
    float ground=1.f-smoothstep(height*.38f,max(height,3.f),eye.y);
    float tight=1.f-smoothstep(8.f,28.f,skyRoom.a*32.f);
    return {noon,noon*ground*tight*(1.f-smoothstep(.51f,.92f,skyRoom.r))};
}
inline void streetIndirect(thread float3& indirect, StreetExposure e, uint m, float ny, bool protectedMaterial) {
    if (e.noon<=0.f || protectedMaterial) return;
    float wall=1.f-smoothstep(.21f,.91f,abs(ny));
    indirect*=1.f-.34f*e.noon*(1.f-e.meter)*wall;
    if (m==Leaves || m==Grass || m==Bark) indirect*=1.f-.32f*e.noon;
    if (m==Asphalt) indirect*=1.f+.17f*e.noon;
}
inline void clearRoadLight(thread float3& direct, thread float3& indirect,
                           StreetExposure exposure, uint m, float up, float nv, float sunY) {
    // The afternoon film shows a broad, warm diffuse lift on open roads and turf.
    // Fade the correction out near sunset, at midday and inside tight streets.
    if ((m==Asphalt || m==Grass) && exposure.noon>0.f) {
        float open = exposure.noon*(1.f-exposure.meter)*smoothstep(.59f,.96f,up);
        float weight = open*smoothstep(.26f,.425f,sunY)*(1.f-smoothstep(.425f,.59f,sunY));
        if (m==Asphalt) {
            weight *= 1.f+.19f*smoothstep(.09f,.35f,nv);
            direct   *= 1.f+weight*float3(1.30f,1.10f,1.09f);
            indirect *= 1.f+weight*float3(.49f,.38f,.40f);
        } else {
            direct   *= 1.f+weight*float3(.78f,.65f,.68f);
            indirect *= 1.f+weight*float3(1.65f,1.49f,1.46f);
        }
    }
}
// The high bits on a petal carry its pigment, never recess coverage.
inline void dayResponse(thread float3& albedo, thread float3& direct, thread float3& indirect,
                        float4 paint, uint m, float3 n, float shadow, float signedNL,
                        float3 sun, float dust, float lowSun) {
    uint code=gCode(paint.a);
    if (code==petalLight::red || code==petalLight::yellow) {
        petalLight::day(albedo,direct,indirect,code,n.y,shadow,signedNL,sun.y,dust,lowSun);
        return;
    }
    // Baked recess shelter affects indirect diffuse only, before tone17e.
    indirect *= 1.f-recessStrength*gRecess(paint.a);
    pearlDayMaterials(albedo,direct,indirect,m,n.y,shadow,signedNL,sun.y,dust,lowSun);
}
fragment float4 lighting(float4 frag [[position]], constant ViewData& v [[buffer(0)]],
                         constant NightGrid& grid [[buffer(3)]],
                         device const NightEmitter* emitters [[buffer(4)]],
                         device const NightRange* ranges [[buffer(5)]],
                         device const uint* indices [[buffer(6)]],
                         constant DriveLightBuffer& cars [[buffer(7)]],
                         device const uchar2* blockers [[buffer(8)]],
                         depth2d<float> depth [[texture(0)]],
                         texture2d<float> surface [[texture(1)]],
                         texture2d<float> colour [[texture(2)]],
                         texture2d<float> ambient [[texture(3)]],
                         depth2d_array<float> maps [[texture(4)]],
                         texture2d<float> skySpec [[texture(5)]],
                         texture2d<float> skyDiffuse [[texture(6)]],
                         texture2d<float> streets [[texture(7)]],
                         texture2d<float> groundField [[texture(8)]],
                         texture2d<float> golden [[texture(9)]],
                         constant PearlGroundLightUniforms& contactField [[buffer(1)]]) {
    uint2 px = uint2(frag.xy);
    float raw = depth.read(px);
    float4 s = raw>0 ? surface.read(px) : float4(0,0,0,1);
    float2 offset = s.w<.5f ? v.jitter.xy*v.viewport.zw : float2(0);
    float3 unscaled = rayAt(frag.xy*v.viewport.zw+offset,v);
    float3 ray = normalize(unscaled);
    float3 sun = v.sun.xyz;
    StreetExposure exposure=streetExposure(streets,v.eyeTime.xyz,sun,v.pad0);
    float gain=streetGain(exposure);
    if (raw<=0) return float4(sceneSky(skySpec,golden,ray,sun,v.pad0,0)*gain,1);
    float z = eyeDepth(raw,v);
    float3 p = unscaled*z;
    float4 paint = colour.read(px);
    uint m = gMaterial(paint.a);
    if (m==Water) s.xyz=water::unpack(s.xyz);
    float3 n = decodeNormal(s.xy);
    float3 base = paint.rgb;
    if (m==Count) return float4(base,1); // already-lit mirror image
    // Tagged cast iron: Metal in the reserved roughness band. It shades as a
    // rough dark dielectric, never as polished metal (docs/RoadIron.md).
    bool iron=m==Metal && roadIron::band(s.z);
    if (v.pad0&night::flag) {
        uint lm=iron ? uint(Asphalt) : m;
        night::Lights lights{grid,emitters,ranges,indices};
        float3 world=p+v.eyeTime.xyz;
        bool lit=(m==Glass || m==Facade) && (gCode(paint.a)&night::litPane);
        float shelter=recessReceiver(m) ? 1.f-recessStrength*gRecess(paint.a) : 1.f;
        if ((v.pad0&8u) && night::ground(m))
            shelter*=pearlGroundIndirectFactor(groundField,contactField,world,n,.79f);
        if ((v.pad0&2u) && m!=Interior && m!=Water && m!=Lamp && !lit)
            shelter*=mix(1.f,pearlStreetLighting(streets,world,n,0.f).visibility,.54f);
        float2 slope=float2(dot(n,v.right.xyz)*v.right.w,-dot(n,v.up.xyz)*v.up.w);
        slope*=2.f*v.viewport.zw/min(-.02f,dot(n,unscaled));
        float3 visibility=visibilityAt(frag.xy,z,ambient,slope);
        float3 light=night::shade(lights,v.pad0,lm,base,lit,world,p,n,s.z,visibility,shelter);
        return float4(light+drive::spill(cars,blockers,world,n,-ray,base,lm,visibility.x),1);
    }
    float3 f0 = reflectance(m,base);
    float nv = max(.001f,dot(n,-ray));
    float signedNL = dot(n,sun);
    float nl = saturate(signedNL);
    bool leaf = m==Leaves;
    float3 visibility = visibilityAt(frag.xy,z,ambient);
    float shadow = sunlight(p,leaf && signedNL<0 ? -n : n,leaf ? abs(signedNL) : nl,z,v,maps);
    shadow = min(shadow,visibility.y)*smoothstep(-.025f,.08f,sun.y);
    float lowSun=1.f-smoothstep(.04f,.33f,sun.y);
    float3 solar = mix(float3(1.64f,1.416f,1.04f),float3(1.761f,.932f,.425f),lowSun)*mix(.024f,1.f,shadow)*1.86f;
    float dust=pearlHazeDust(v.pad0,sun);
    // Cabin, signs and lamps take the haze as brightness only, never as a hue.
    bool ownColour=m==Interior || m==Cloth || m==Tyre || m==Sign || m==Lamp;
    if (dust>0) solar*=ownColour ? pearlHazeNeutral(pearlHazeSolar(dust)) : pearlHazeSolar(dust);
    float3 sky = (v.pad0&1u) ? min(diffuseSkyWithoutSun(skyDiffuse,n,sun),float3(.16f))*5.f
                            : float3(.57f,.696f,.872f)*(.58f+.42f*n.y);
    float3 streetFactor=float3(1);
    // Terrain currently has a flat shared datum; raised grades need a future
    // explicit ground-height input before the bake can model them accurately.
    if ((v.pad0&2u) && m!=Interior && m!=Facade && m!=Lamp && m!=Water) {
        PearlStreetLighting field=pearlStreetLighting(streets,p+v.eyeTime.xyz,n,0.f);
        streetFactor=field.visibility+field.bounce;
    }
    if (m==Water) sky=mix(sky,float3(.843f,.958f,.965f),.68f*lowSun*smoothstep(75.f,207.f,z));
    sky=mix(sky,float3(.661f,.772f,.817f)*(.72f+.28f*n.y),.52f);
    float3 bounce = float3(.345f,.285f,.211f)*(.64f-.46f*n.y);
    float3 indirect = (sky*streetFactor*visibility.z+bounce)*visibility.x;
    if (dust>0) indirect*=ownColour ? pearlHazeNeutral(pearlHazeIndirect(dust)) : pearlHazeIndirect(dust);
    float3 albedo = base;
    if (m==Pavers) albedo *= float3(.791f,.851f,.921f);
    // Keep reflectance independent of the sun. Otherwise dappled shade and lit asphalt converge.
    if(m==Asphalt) albedo*=float3(.727f,.754f,.812f);
    if(m==Asphalt && n.y>.6f) {
        // Broad sky dome reflected from the aggregate at grazing angles.
        float grazing=pow5(1-nv);
        // The aggregate scatters the sky over a broad lobe even in tree cover.
        indirect+=(.385f+float3(.307f,.416f,.463f)*grazing)*visibility.x;
        solar*=mix(.56f,.941f,lowSun);
        if (dust>0) albedo*=mix(1.f,.925f,dust);
    }
    if(m==Grass){
        float value = dot(albedo, float3(.3f,.57f,.13f));
        albedo=mix(albedo,float3(value),0.11f);
        albedo*=float3(.224f,.281f,.178f);
        float3 turfPoint=p+v.eyeTime.xyz;
        float mowing=cos(dot(turfPoint.xz,float2(.92f,2.63f)))*.051f*(1.f-smoothstep(46.f,125.f,z));
        float vertical=smoothstep(.05f,.26f,nv);
        albedo *= mix(0.79f,1.f,vertical)*(1.f+mowing);
        // Diffuse haze light lifts the turf out of its clear-sky saturation.
        if (dust>0) albedo*=mix(float3(1.f),float3(1.37f,1.23f,1.04f),dust);
    }
    if(m==Leaves) {
        float lum=dot(albedo,float3(.3f,.57f,.13f));
        albedo=mix(albedo,float3(lum),0.178f);
        indirect+=float3(.490f,.531f,.291f);
        // Softer deep foliage: the multiply-scattered canopy under a veiled sky.
        if (dust>0) albedo*=mix(float3(1),float3(1.48f,1.30f,1.09f),dust);
    }
    // The field covers outdoor receivers. Keep it off glass, the car
    // and people even if they pass very close to the recorded ground.
    if ((v.pad0 & 8u) && (m==Asphalt || m==Pavers || m==Concrete || m==Stone ||
                         m==Sand || m==Grass || m==RoadMark || m==Tile)) {
        indirect *= pearlGroundIndirectFactor(groundField, contactField,
                                              p+v.eyeTime.xyz, n, .79f);
    }
    if (m==Paint) albedo *= .656f*(1-coatReflection(nv))*(dust>0 ? mix(1.f,1.24f,dust) : 1.f);
    if (m==Metal) albedo *= iron ? roadIron::dayAlbedo : float3(.29f);
    if (m==Chrome) albedo *= .063f;
    if (m==Water) albedo *= mix(.36f,.735f,smoothstep(.05f,.14f,s.z))*(1.f-water::fresnel(nv));
    if (m==Glass || m==Facade) albedo *= m==Glass ? .41f : .92f;
    if (m==Interior) {
        solar *= .40f;
        indirect *= .88f;
    }
    indirect*=mix(float3(1),float3(.637f,.641f,.75f),lowSun);
    indirect*=1.f-0.163f*(1.f-lowSun);
    float3 direct = solar*nl;
    // Preserve detail in pale plaster and paving on both sides of the street.
    if(m==Stucco || m==Concrete || m==Stone || m==Pavers) {
        direct*=0.476f;
        indirect=indirect*.892f+float3(.042f,.04f,.037f)*visibility.x;
    }
    dayResponse(albedo,direct,indirect,paint,m,n,shadow,signedNL,sun,dust,lowSun);
    streetIndirect(indirect,exposure,m,n.y,ownColour || iron);
    clearRoadLight(direct,indirect,exposure,m,n.y,nv,sun.y);
    float3 light = albedo*(indirect+direct*(1-f0));
    if(m==Water) light *= 1.06f;
    if (leaf) {
        float scatter = saturate(-signedNL)*(.34f+.66f*pow(saturate(dot(ray,sun)),3.f));
        light += solar*base*float3(1.49f,1.56f,.54f)*scatter + albedo*float3(.30f,.296f,.15f)*saturate(.65f-.35f*signedNL);
    }
    if (nl>0 && shadow>0) {
        float3 spec;
        if (m==Water) {
            spec=water::glint(n,-ray,sun,nl,nv,s.z,water::pixelSpan(z,ray,v));
        } else spec=specular(n,-ray,sun,nl,nv,s.z,f0);
        // A hedge is an aggregate of small leaves. A single planar glint
        // across the entire top would read as a bright white stone coping.
        float guard = m==Leaves ? .145f : m==Water ? .286f : m==Asphalt ? .09f : (m==Pavers || m==Concrete || m==Stone ? .64f : .92f);
        if (iron) guard=roadIron::sunGuard;
        if (m==Asphalt && s.z<.63f) guard+=marsaStone::glint(p+v.eyeTime.xyz,base,s.z);
        light += direct*min(spec,float3(90))*guard;
    }
    if (m==Lamp) light += base*1.37f;
    if (m==Facade && (v.albedos&(1u<<Facade))) light += base*.12f;
    // Broad sky reflection for rough dielectrics, with reduced energy in
    // sheltered recesses. Glossy surfaces get traced reflections below.
    // Water already receives the visible sky through its reflected ray.
    if (m!=Water) {
        float3 reflected = reflect(ray,n);
        float3 softSky = (v.pad0&1u) ? imageSky(skySpec,golden,reflected,sun,s.z,v.pad0)
            : mix(float3(.136f,.11f,.097f),float3(.43f,.54f,.69f),saturate(.5f+.5f*reflected.y));
        softSky=mix(float3(.136f,.11f,.097f),softSky,smoothstep(-.14f,.1f,reflected.y));
        float3 diffuseF = mix(f0,max(f0,float3(1-s.z)),pow5(1-nv));
        light += softSky*diffuseF*visibility.x*(.16f+.36f*s.z)*(1-.77f*s.z);
    }
    float distance=length(p);
    float density=(0.000285f+.000262f*exp(-abs(ray.y)*8.f))*mix(1.f,0.550f,smoothstep(25.f,220.f,v.eyeTime.y));
    // Clear mornings keep the short street views distinct. Preserve the
    // veil across the water and the haze at both low sun settings.
    float clearDay=(1.f-step(.001f,dust))*smoothstep(.19f,.36f,sun.y);
    density*=mix(1.f,mix(.284f,.95f,smoothstep(510.f,1800.f,distance)),clearDay);
    float transmission=exp(-density*max(distance-9.f,0.f)*smoothstep(1.f,118.f,distance));
    float3 haze=sceneSky(skySpec,golden,safeUnit(float3(ray.x,.06f,ray.z)),sun,v.pad0,.6f);
    // Path radiance subtends only a fraction of the forward-scattered sky.
    float3 air=mix(float3(.297f,.363f,.443f),haze*.296f,.36f)*mix(1.f,0.690f,smoothstep(80.f,330.f,v.eyeTime.y));
    if (dust>0) {
        transmission=pow(transmission,pearlHazeExtinction(dust));
        air=mix(air,pearlHazeAir,dust*.53f);
    }
    float aureole=pow(saturate(dot(ray,sun)),8.f);
    air=mix(air,mix(float3(.401f,.309f,.252f),float3(1.7f,.883f,.36f),aureole),lowSun);
    transmission=pow(transmission,1.f+lowSun*(.46f+1.51f*aureole));
    // One atmospheric layer for the sea, mainland and distant towers.
    if (distance>4300.f) {
        float3 rim=sceneSky(skySpec,golden,safeUnit(float3(ray.x,0,ray.z)),sun,v.pad0,0.f);
        air=mix(air,rim,0.950f*smoothstep(4300.f,15700.f,distance));
    }
    return float4(mix(air,light,transmission)*gain,1);
}

// Trace reflected rays against this frame's camera depth. A crossing is
// refined in world space and checked against a thickness window so a car
// in front of a distant wall cannot smear into the entire reflection.
float4 traceReflection(float3 p, float3 n, float3 r, float z, float rough,
                       constant ViewData& v, depth2d<float> depth, texture2d<float> light,
                       texture2d<float> surface) {
    float3 origin = p+n*(.012f+.0015f*z);
    float t = .038f+.005f*z;
    float previous = 0;
    float3 q = 0;
    bool found = false;
    for (int j=0;j<27;++j) {
        q = projectScreen(origin+r*t,v);
        if (q.z<v.forward.w || any(q.xy<=0) || any(q.xy>=1)) break;
        float delta = q.z-eyeDepth(depth.sample(nearest,q.xy),v);
        if (delta>0) {
            found = true;
            break;
        }
        previous = t;
        t = t*1.38f+.019f;
    }
    if (!found) return 0;
    for (int k=0;k<5;++k) {
        float middle = (t+previous)*.5f;
        q = projectScreen(origin+r*middle,v);
        if (q.z>eyeDepth(depth.sample(nearest,q.xy),v)) t = middle;
        else previous = middle;
    }
    q = projectScreen(origin+r*t,v);
    float delta = q.z-eyeDepth(depth.sample(nearest,q.xy),v);
    // Check both sides of the crossing. A discontinuity at a silhouette
    // can make the final depth plausible while the preceding sample is sky.
    float3 before = projectScreen(origin+r*previous,v);
    float prior = eyeDepth(depth.sample(nearest,before.xy),v)-before.z;
    float3 hitNormal = decodeNormal(surface.sample(nearest,q.xy).xy);
    float2 edge = min(q.xy,1-q.xy);
    float confidence = smoothstep(0.f,.052f,min(edge.x,edge.y))*
                       (1-smoothstep(.09f,.25f+q.z*.014f,max(prior,delta)))*
                       smoothstep(.025f,.24f,-dot(r,hitNormal))*
                       smoothstep(.02f,.14f,t);
    float2 blur = v.viewport.zw*min(3.f,rough*rough*t*6.f);
    float3 hit = light.sample(nearest,q.xy).rgb*.5f;
    float weight=.5f;
    float hitDepth=eyeDepth(depth.sample(nearest,q.xy),v);
    // Never blur sky or a distant silhouette into a confirmed surface hit.
    for (int side=-1;side<=1;side+=2) {
        float2 tap=clamp(q.xy+float(side)*blur,float2(0),float2(1));
        float raw=depth.sample(nearest,tap);
        if (raw>0 && abs(eyeDepth(raw,v)-hitDepth)<max(.12f,.015f*hitDepth)) {
            hit+=light.sample(nearest,tap).rgb*.25f;
            weight+=.25f;
        }
    }
    return float4(hit/weight,confidence);
}

// In the blind spots of the screen-space trace, the local overhead pass
// provides a short-range height field with colour. Use this only as a
// low-frequency proxy. The eye-depth trace takes priority where available.
float3 localEnvironment(float3 fallback, float3 p, float3 n, float3 r, constant ViewData& v,
                        depth2d<float> overhead, texture2d<float> localColour) {
    constant SunMap& s = v.cascades[Overhead];
    float3 origin = inLight(p+n*.19f,s);
    if (any(abs(origin.xy)>.99f) || origin.z<0 || origin.z>1) return fallback;
    float3 step = float3(dot(s.u.xyz,r),dot(s.v.xyz,r),dot(s.z.xyz,r));
    float t = .34f;
    for (int j=0; j<15; ++j) {
        float3 q = origin+step*t;
        if (any(abs(q.xy)>=1) || q.z<0 || q.z>1) break;
        float2 uv = q.xy*float2(.5f,-.5f)+.5f;
        float h = (q.z-overhead.sample(nearest,uv))*s.size.w;
        if (h>.04f) {
            float4 c = localColour.sample(nearest,uv);
            uint material = uint(round(c.a*255));
            if (material==Water || material==Interior) return fallback;
            float fade = 1-smoothstep(.77f,1.f,max(abs(q.x),abs(q.y)));
            fade *= smoothstep(.34f,1.5f,t)*(1-smoothstep(24.f,40.f,t));
            fade *= smoothstep(.04f,.38f,h);
            if (material==Leaves) fade *= 1-smoothstep(2.8f,5.f,h);
            float3 incident = float3(.41f,.46f,.54f)+float3(1.08f,.90f,.70f)*saturate(-dot(r,v.sun.xyz));
            if (v.pad0&night::flag)
                incident=material==Lamp ? float3(2.f) : float3(.055f,.049f,.052f);
            return mix(fallback,incident*c.rgb,.79f*fade);
        }
        t = t*1.305f+.15f;
    }
    return fallback;
}

#include "LagoonSpray.metal.h"
#include "LawnSpray.metal.h"
#include "Windscreen.metal.h"
float3 reflectionAt(float3 ray, float z, float3 p, float3 n, float rough, uint m, float3 base,
                    constant ViewData& v, depth2d<float> depth, texture2d<float> light,
                    texture2d<float> surface, texture2d<float> mirror,
                    depth2d<float> overhead, texture2d<float> localColour, texture2d<float> skySpec,
                    texture2d<float> probeAtlas, texture2d<float> golden, constant ProbeView& probeView) {
    float nv = saturate(dot(-ray,n));
    float3 r = reflect(ray,n);
    bool dark=(v.pad0&night::flag)!=0;
    float4 hit = 0;
    if (m==Water) hit=water::reflected(mirror,ray,r,z,rough,v);
    // Most quay pixels are completely covered. Skip the dome in that case.
    float3 sky = 0;
    if (hit.w<.99999f) sky=sceneSky(skySpec,golden,r,v.sun.xyz,v.pad0,rough);
    float3 ground = float3(.112f,.101f,.087f)*(.68f+.32f*saturate(r.y+1));
    if (dark) ground=float3(.014f,.012f,.014f);
    float3 environment = mix(ground,sky,smoothstep(-.16f,.21f,r.y));
    if (m!=Water && z<240.f) {
        hit = traceReflection(p,n,r,z,rough,v,depth,light,surface);
    }
    if (!dark && (v.pad0&4u) && (m==Paint || m==Glass || m==Facade || m==Chrome) && hit.w<1.f) {
        // Selection is centred on the camera, so limit its use to nearby,
        // similarly elevated surfaces. Distant windows keep their own fallback.
        float influence=(1-smoothstep(12.f,32.f,length(p))) *
                        (1-smoothstep(3.f,8.f,abs(p.y))) *
                        (1-smoothstep(.25f,.65f,rough));
        if (influence>0) {
            PearlProbeSelection selection=probeView.selection;
            selection.weights*=influence;
            environment=pearlProbeRadiance(probeAtlas,selection,r,rough,environment,
                                           probeView.bakeSun.xyz,v.sun.xyz);
        }
    }
    // Dynamic nearby geometry in the overhead field takes precedence over a
    // static probe, just as a confirmed screen-space hit does.
    if (m!=Water && z<64.f && hit.w<.98f)
        environment=localEnvironment(environment,p,n,r,v,overhead,localColour);
    float3 radiance = mix(environment,hit.xyz,hit.w);
    if (m==Water) {
        // The footprint is premultiplied. Open taps see the sky, never the
        // generic brown lower hemisphere used by non-water materials.
        float3 dome=dark ? sky*float3(.42f,.53f,.67f) : min(sky,float3(3.2f));
        float3 tint=dark ? float3(.89f,.88f,.86f) :
            mix(float3(.57f,.71f,.69f),float3(.74f,.84f,.9f),smoothstep(.05f,.14f,rough));
        radiance=hit.xyz*tint+(1.f-hit.w)*dome*(dark ? float3(1) : tint);
    }
    if(!dark && (m==Glass || m==Facade)) radiance= min(radiance,float3(.865f,.982f,1.116f))*float3(.80f,.92f,.99f);
    float3 f = fresnel(reflectance(m,base),nv);
    if (m==Water) f=water::fresnel(nv);
    if (m==Paint) f = coatReflection(nv);
    if (m==Glass || m==Facade) {
        float coating=(m==Facade ? 1.f : smoothstep(.048f,.176f,base.g));
        f=mix(max(f,float3(.047f)),float3(.137f)+.842f*f,coating);
    }
    float transmission = exp(-.0013f*length(p));
    float dust=pearlHazeDust(v.pad0,v.sun.xyz);
    if (dust>0) transmission=pow(transmission,pearlHazeExtinction(dust));
    return radiance*f*transmission*(1-.68f*rough);
}

// Fixed daylight exposure keeps the dashboard and covered parking readable
// when the skyline enters frame. Work in linear light through the shoulder,
// then store perceptual brightness for the edge filter.
float3 filmCurve(float3 c) {
    float3 x = max(c,float3(0))*1.047f*float3(1.058f,1.034f,0.978f);
    float3 y = (x*(1.975f*x+.193f))/(x*(1.928f*x+.827f)+.356f);
    float luma = dot(y,float3(.2126f,.7152f,.0722f));
    return saturate(mix(float3(luma),y,0.978f)+float3(.0015f,.0026f,.0029f));
}

fragment float4 develop(float4 frag [[position]], constant ViewData& v [[buffer(0)]],
                        depth2d<float> depth [[texture(0)]],
                        texture2d<float> surface [[texture(1)]],
                        texture2d<float> colour [[texture(2)]],
                        texture2d<float> light [[texture(3)]],
                        texture2d<float> mirror [[texture(4)]],
                        depth2d<float> overhead [[texture(5)]],
                        texture2d<float> localColour [[texture(6)]],
                        texture2d<float> skySpec [[texture(7)]],
                        texture2d<float> probeAtlas [[texture(8)]],
                        texture2d<float> golden [[texture(9)]],
                        constant ProbeView& probeView [[buffer(1)]]) {
    uint2 px = uint2(frag.xy);
    float2 uv = frag.xy*v.viewport.zw;
    float3 scene = light.read(px).rgb;
    float raw = depth.read(px);
    if (raw>0) {
        float4 paint = colour.read(px);
        uint m = gMaterial(paint.a);
        if (vergeWater::road(m) && vergeWater::nearby(v)) {
            float z=eyeDepth(raw,v);
            if (vergeWater::inDepthRange(z,v))
                vergeWater::reflectFilm(scene,rayAt(uv,v)*z,z,px,v,depth,light,surface,skySpec,golden);
        }
        if (m==Water || m==Glass || m==Facade || m==Metal || m==Chrome || m==Paint) {
            float4 s = surface.read(px);
            if (m==Water) s.xyz=water::unpack(s.xyz);
            float3 n = decodeNormal(s.xy);
            float z = eyeDepth(raw,v);
            float2 offset = s.w<.5f ? v.jitter.xy*v.viewport.zw : float2(0);
            float3 p = rayAt(uv+offset,v)*z;
            // Cast iron covers take no screen, probe or sky mirror at all.
            if (!(m==Metal && roadIron::band(s.z)))
                scene += reflectionAt(normalize(p),z,p,n,s.z,m,paint.rgb,v,depth,light,
                                      surface,mirror,overhead,localColour,skySpec,probeAtlas,golden,probeView);
        }
    }
    if (v.pad0&lagoonSpray::flag)
        scene=lagoonSpray::apply(scene,uv,raw,raw>0 ? gMaterial(colour.read(px).a) : uint(Count),v);
#if PEARL_LAWN_SPRAY
    scene=lawnSpray::apply(scene,uv,raw,v);
#endif
    // Keep a scalar from actual scene radiance (including traced highlights)
    // in the otherwise unused film alpha. It never enters temporal history.
    float energy=1;
    if (v.pad0&collectHighlights) {
        float l=dot(scene,float3(.2126f,.7152f,.0722f));
        if (v.pad0&night::flag) {
            // Reuse both diffusion scales. Keep the dash and already-lit
            // mirrors out of the seed, and let only genuine highlights bloom.
            energy=raw>0 && raw<=v.forward.w/3.5f ? smoothstep(.48f,1.7f,l) : 0.f;
        } else if (raw<=0) energy=.62f*smoothstep(.56f,2.1f,l)+.38f*smoothstep(2.f,7.f,l);
        else if (l>.72f && raw<=v.forward.w/3.5f) {
            float source=surface.read(px).w;
            energy=source<.5f ? smoothstep(.72f,2.25f,l) : smoothstep(1.42f,3.6f,l);
            if (source<.1f) energy=0;
        } else energy=0;
    }
    scene = windscreen::apply(scene,uv,raw,v,probeView.pane,depth,colour,light,overhead);
    float2 sensor = uv-.5f;
    scene *= 1-.26f*dot(sensor,sensor);
    if (v.pad0&night::flag) return float4(sqrt(night::develop(scene)),energy);
    return float4(sqrt(filmCurve(scene)),energy);
}

struct TemporalOutput {
    float4 colour [[color(0)]];
    float depth [[color(1)]];
};
fragment TemporalOutput temporalResolve(float4 frag [[position]],
        constant ViewData& v [[buffer(0)]], constant ViewData& previous [[buffer(1)]],
        texture2d<float> film [[texture(0)]], depth2d<float> depth [[texture(1)]],
        texture2d<float> surface [[texture(2)]], texture2d<float> colour [[texture(3)]],
        texture2d<float> history [[texture(4)]], texture2d<float> oldDepth [[texture(5)]]) {
    uint2 px=uint2(frag.xy);
    float2 uv=frag.xy*v.viewport.zw;
    float3 current=film.read(px).rgb;
    float raw=depth.read(px);
    uint m=raw>0 ? gMaterial(colour.read(px).a) : uint(Count);
    float z=raw>0 ? eyeDepth(raw,v) : 0;
    bool dynamicObject=raw>0 && surface.read(px).w<.5f;
    // Dynamic geometry has no per-object motion vectors. Reject it and its
    // former pixels, plus animated water and sensitive close foreground.
    bool reject=dynamicObject || (raw>0 && (z<3.5f || m==Water || m==Sign || m==Interior || m==Cloth));
    float encoded=reject ? -max(raw,1.e-8f) : raw;
    if (!(v.pad1&1u) || reject) return {float4(current,1),encoded};
    float3 ray=rayAt(uv,v);
    float3 relative=raw>0 ? ray*z+(v.eyeTime.xyz-previous.eyeTime.xyz) : ray*10000.f;
    float3 q=projectScreen(relative,previous);
    bool stationary=(v.pad1&2u)!=0;
    // In a fixed view, accumulate subpixel coverage at the same output pixel
    // instead of repeatedly resampling history as the projection jitters.
    if (stationary) q.xy=uv;
    // projectScreen adds the previous jitter, giving the exact earlier sample.
    // At night, beyond 18 m (fully by 32 m), add the jitter step instead so
    // history is read at the current jittered position: a moving view then
    // accumulates subpixel coverage, as a stationary one does above.
    else if (PEARL_PANE_HISTORY && (v.pad0&night::flag) && z>18.f)
        q.xy+=(v.jitter.xy-previous.jitter.xy)*v.viewport.zw*smoothstep(18.f,32.f,z);
    if (q.z<=previous.forward.w || any(q.xy<=0) || any(q.xy>=1)) return {float4(current,1),encoded};
    float old=oldDepth.sample(nearest,q.xy).r;
    // Bilinear history must never mix in moving or excluded neighbours.
    int2 oldSize=int2(oldDepth.get_width(),oldDepth.get_height());
    int2 corner=int2(floor(q.xy*float2(oldSize)-.5f));
    for (int y=0;y<=1;++y) for (int x=0;x<=1;++x) {
        float neighbour=oldDepth.read(uint2(clamp(corner+int2(x,y),int2(0),oldSize-1))).r;
        if (neighbour<0) return {float4(current,1),encoded};
    }
    if (old<0) return {float4(current,1),encoded};
    bool different=(raw<=0)!=(old<=0);
    if (raw>0 && old>0) {
        float oldZ=previous.forward.w/max(old,1.e-8f);
        different=abs(oldZ-q.z)>max(.035f,.006f*q.z);
    }
    // At a truly stationary view, static depth differences are changing
    // subpixel coverage. Dynamic/rejected neighbours were excluded above.
    if (different && !stationary) return {float4(current,1),encoded};
    float3 lo=current,hi=current;
    int2 last=int2(film.get_width(),film.get_height())-1;
    // Cross neighbourhood reduces bandwidth; centre is already included.
    for (int y=-1;y<=1;++y) for (int x=-1;x<=1;++x) {
        if (abs(x)+abs(y)!=1) continue;
        float3 c=film.read(uint2(clamp(int2(px)+int2(x,y),int2(0),last))).rgb;
        lo=min(lo,c);hi=max(hi,c);
    }
    float3 prior=history.sample(bilinear,q.xy).rgb;
    if (!stationary || !different) prior=clamp(prior,lo,hi);
    float motion=length((q.xy-uv)*v.viewport.xy);
    float age=max(v.jitter.z,1.f);
    float weight=stationary ? min(.95f,age/(age+1.f)) : mix(.86f,.48f,saturate(motion/12.f));
    // Night panes keep 0.68 of history while moving and the full stationary
    // weight in a fixed view (no reprojection, so nothing lags). Every other
    // reflector, and all daytime glass, keeps the original 0.55 cap.
    if (m==Paint || m==Chrome || (m==Metal && !(raw>0 && roadIron::band(surface.read(px).z)))) weight=min(weight,.55f);
    if (m==Glass || m==Facade) weight=min(weight,(PEARL_PANE_HISTORY && (v.pad0&night::flag)) ? (stationary ? .95f : .68f) : .55f);
    return {float4(mix(current,prior,weight),1),encoded};
}

float brightness(float3 c) { return dot(c,float3(.299f,.587f,.114f)); }
// Keep identical arithmetic at high-contrast edges across both output PSOs.
// Inlining into the shutter path can change the final rounding by one code.
__attribute__((noinline)) float3 edgeFilter(float4 frag, constant ViewData& v, texture2d<float> film) {
    float2 step = v.viewport.zw;
    float2 uv = frag.xy*step;
    float3 centre = film.read(uint2(frag.xy)).rgb;
    float m = brightness(centre);
    float nw = brightness(film.sample(bilinear,uv+step*float2(-1,-1)).rgb);
    float ne = brightness(film.sample(bilinear,uv+step*float2( 1,-1)).rgb);
    float sw = brightness(film.sample(bilinear,uv+step*float2(-1, 1)).rgb);
    float se = brightness(film.sample(bilinear,uv+step*float2( 1, 1)).rgb);
    float lo = min(m,min(min(nw,ne),min(sw,se)));
    float hi = max(m,max(max(nw,ne),max(sw,se)));
    if (hi-lo>max(.033f,hi*.095f)) {
        float2 axis = float2(sw+se-nw-ne,nw+sw-ne-se);
        float reduce = max(.008f,(nw+ne+sw+se)*.03125f);
        float2 d = clamp(axis/(min(abs(axis.x),abs(axis.y))+reduce),-7.f,7.f)*step;
        float3 inner = .5f*(film.sample(bilinear,uv-d/6).rgb+film.sample(bilinear,uv+d/6).rgb);
        float3 span = inner*.5f+.25f*(film.sample(bilinear,uv-d*.5f).rgb+
                                       film.sample(bilinear,uv+d*.5f).rgb);
        float luma = brightness(span);
        centre = (luma<lo || luma>hi) ? inner : span;
    }
    return centre;
}
float4 displayColour(float3 centre, float2 pixel) {
    float3 c = saturate(centre+(interleaved(pixel)-.5f)/255.f);
    // The target performs the sole display transfer to sRGB.
    return float4(c*c,1);
}

fragment float4 antialias(float4 frag [[position]], constant ViewData& v [[buffer(0)]],
                          texture2d<float> film [[texture(0)]]) {
    return displayColour(edgeFilter(frag,v,film),frag.xy);
}

#include "Optics.metal.h"
