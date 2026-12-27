#!/bin/bash
# Clear-day material response tone17e (docs/DayMaterials.md). Lane: native-test
# (Mac). Compiles the full shader library, checks the call site, then runs one
# GPU probe of the real src/DayMaterials.metal.h (through Pearl.metal, so the
# shared material ids) against the selected prototype as written. No app run.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-daymaterials.XXXXXX")
printf 'Day materials output: %s\n' "$out"

# Static: one call, after the recess shelter and before the diffuse sum.
metal="$root/src/Pearl.metal"
[[ $(grep -c 'pearlDayMaterials(' "$metal") == 1 ]] || { echo "daymaterials: FAIL expected one call"; exit 1; }
recess=$(grep -n 'indirect \*= 1.f-recessStrength\*gRecess(paint.a);' "$metal" | cut -d: -f1)
call=$(grep -n 'pearlDayMaterials(albedo,direct,indirect,m,n.y,shadow,signedNL,sun.y,dust,lowSun);' "$metal" | cut -d: -f1)
sum=$(grep -n 'float3 light = albedo\*(indirect+direct\*(1-f0));' "$metal" | cut -d: -f1)
[[ -n $recess && -n $call && -n $sum && $recess -lt $call && $call -lt $sum ]] ||
    { echo "daymaterials: FAIL call site order recess=$recess call=$call sum=$sum"; exit 1; }
echo "ok   call site between recess shelter and diffuse sum"

xcrun -sdk macosx metal -I"$root/src" -c "$metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
cat > "$out/probe.metal" <<'EOF'
#include "Pearl.metal"
struct Case { float4 albedo, direct, indirect, k0, k1; uint4 mat; }; // k0: upY shadow signedNL sunY; k1: dust lowSun
struct Result { float4 albedo, direct, indirect, pAlbedo, pDirect, pIndirect; };
// tone17e as selected, operation for operation (white multiply included).
void prototype(thread float3& albedo, thread float3& direct, thread float3& indirect, uint m, float3 n,
               float shadow, float signedNL, float3 sun, float dust, float lowSun) {
    bool leaf = m==Leaves;
    float midday=smoothstep(.315f,.725f,sun.y)*(1.f-dust); float clear=(1.f-lowSun)*(1.f-dust); if (leaf){float lum=dot(albedo,float3(.27f,.60f,.13f)); albedo=mix(albedo,float3(lum),midday*0.395f); albedo*=mix(float3(1),float3(1.230f,1.120f,1.380f),midday); direct*=1.f+midday*1.060f;}if (m==Asphalt && n.y>.6f) {albedo*=mix(float3(1),float3(1.154f,1.201f,1.164f),mix(clear,midday,.45f)); direct*=1.f+0.279f*clear; indirect*=1.f+-0.035f*clear;} if(m==Stucco || m==Stone || m==Concrete){direct*=1.f+midday*0.140f; indirect*=1.f+midday*-0.247f;}if(m==Pavers){float pY=dot(albedo,float3(.3f,.57f,.13f));albedo=mix(albedo,float3(pY),midday*0.510f);} if(leaf){direct*=1.f+0.21f*clear;indirect*=1.f-.07f*clear; float wrap=midday*shadow*(.35f+.65f*abs(signedNL));float3 deeps=midday*float3(.044f,.041f,.056f);direct+=wrap*float3(0.968f,0.998f,0.405f); indirect+=deeps;albedo*=mix(float3(1),float3(1.000f,1.f,1.000f),midday);}
}
// The weights a frame really gets: x midday, y clear, z dust, w golden weight.
kernel void looks(device const float4* suns [[buffer(0)]], device float4* out [[buffer(1)]], uint i [[thread_position_in_grid]]) {
    float3 sun=suns[i].xyz;
    float dust=pearlHazeDust(suns[i].w>0.f ? pearlHazeFlag : 0u,sun);
    PearlDayWeights w=pearlDayWeights(sun.y,dust,1.f-smoothstep(.04f,.33f,sun.y));
    out[i]=float4(w.midday,w.clear,dust,pearlGoldenWeight(sun.y));
}
kernel void probe(device const Case* cases [[buffer(0)]], device Result* out [[buffer(1)]], uint i [[thread_position_in_grid]]) {
    Case c = cases[i];
    float3 a=c.albedo.xyz, d=c.direct.xyz, k=c.indirect.xyz;
    pearlDayMaterials(a,d,k,c.mat.x,c.k0.x,c.k0.y,c.k0.z,c.k0.w,c.k1.x,c.k1.y);
    float3 pa=c.albedo.xyz, pd=c.direct.xyz, pk=c.indirect.xyz;
    prototype(pa,pd,pk,c.mat.x,float3(0,c.k0.x,0),c.k0.y,c.k0.z,float3(0,c.k0.w,0),c.k1.x,c.k1.y);
    out[i] = {float4(a,0),float4(d,0),float4(k,0),float4(pa,0),float4(pd,0),float4(pk,0)};
}
EOF
xcrun -sdk macosx metal -I"$root/src" -c "$out/probe.metal" -o "$out/probe.air"
xcrun -sdk macosx metallib "$out/probe.air" -o "$out/probe.metallib"
xcrun clang++ -std=c++26 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-daymaterials.mm" \
    -framework Foundation -framework Metal -o "$out/native-daymaterials"
"$out/native-daymaterials" "$out/probe.metallib"
