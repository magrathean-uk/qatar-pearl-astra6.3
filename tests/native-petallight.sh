#!/bin/bash
# Real Metal library and renderer, small offscreen fixture only.
set -euo pipefail
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --size small --strict --wait 240 --label pearl-petallight -- bash "$0"
fi
root=$(cd "$(dirname "$0")/.." && pwd)
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-petallight.XXXXXX")
echo "PetalLight output: $out"
cat >"$out/probe.metal" <<'METAL'
#include "Pearl.metal"
// A sweep of the shipping branch against tone17e and the two chosen trials.
// Include all ordinary materials, the full recess range and red ordinary Leaves.
kernel void petalProbe(device float4* out [[buffer(0)]], uint id [[thread_position_in_grid]]) {
    uint kind=id%32, k=id/32;
    float y=k%257==256 ? normalize(float3(-.697f,.585f,.421f)).y : float(k%257)/256.f;
    // Keep the endpoint exact even when fast math contracts 1 - step * .1.
    uint step=(k/257)%11;
    float dust=step==10 ? 1.f : float(step)*.1f;
    float nl=(k&1) ? -.4f : .77f, shadow=(k&2) ? .72f : 0.f;
    float low=1.f-smoothstep(.04f,.33f,y);
    bool red=kind==30, yellow=kind==31;
    uint m=(red || yellow) ? uint(Leaves) : kind%Count;
    uint code=m;
    if (recessReceiver(m)) code|=(k%8)<<5;
    if (red) code=petalLight::code(-8192.f,float3(1,.76f,.86f),y,false);
    if (yellow) code=petalLight::code(-16384.f,float3(1.03f,1,.70f),y,false);
    float4 paint=float4(.65f,yellow ? .49f : .04f,.077f,float(code)/255.f);
    float3 n=float3(0,.8f,.6f), sun=float3(sqrt(1.f-y*y),y,0);
    float3 a=paint.rgb, d=float3(2.1f,1.7f,1.3f)*saturate(nl), i=float3(.6f,.7f,.8f);
    float3 pa=a, pd=d, pi=i;
    float3 ca=a, cd=d, ci=i;
    if (yellow) { pa.b*=.10f; pd*=1.38f; }
    if (recessReceiver(m)) ci*=1.f-recessStrength*gRecess(paint.a);
    pearlDayMaterials(ca,cd,ci,m,n.y,shadow,nl,y,dust,low);
    dayResponse(a,d,i,paint,gMaterial(paint.a),n,shadow,nl,sun,dust,low);
    float w=red || yellow ? smoothstep(.19f,.36f,y)*(1.f-dust) : 0.f;
    float3 da=w==1 ? pa : w==0 ? ca : mix(ca,pa,w);
    float3 dd=w==1 ? pd : w==0 ? cd : mix(cd,pd,w);
    float3 di=w==1 ? pi : w==0 ? ci : mix(ci,pi,w);
    float3 error=max(abs(a-da),max(abs(d-dd),abs(i-di)));
    uint expected=recessReceiver(m) ? m|((k%8)<<5) : m;
    if (y>.19f && (red || yellow)) expected=red ? 76u : 140u;
    bool valid=code==expected && gMaterial(paint.a)==m;
    // Night uses a parked overhead sun. Check the tag itself, since a lit
    // night frame would otherwise mask any high bits on Leaves.
    valid &= petalLight::code(-8192.f,float3(1,.76f,.86f),1.f,true)==Leaves;
    valid &= petalLight::code(-16384.f,float3(1.03f,1,.70f),1.f,true)==Leaves;
    out[id]=float4(error,valid ? w : -1.f);
}
METAL
xcrun -sdk macosx metal -I"$root/src" -c "$out/probe.metal" -o "$out/probe.air"
xcrun -sdk macosx metallib "$out/probe.air" -o "$out/Pearl.metallib"
mkdir "$out/textures"
ln -s "$root"/assets/textures/{Leaves,Hedge}.png "$out/textures/"
xcrun clang++ -std=c++20 -O1 -fobjc-arc -I"$root/src" "$root/tests/native-petallight.mm" "$root/src/Renderer.mm" \
    -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
    -o "$out/native-petallight"
"$out/native-petallight" "$out"
