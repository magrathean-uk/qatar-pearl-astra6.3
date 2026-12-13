#!/bin/bash
# Optional cloudless Gulf daylight (docs/BlueSky.md). Lane: native-test (Mac).
# Run under the shared GPU pool: hostload run --pool xcode -- bash tests/native-bluesky.sh
# 1. GPU probe: the live sceneSky with the blue-sky bit against the measured
#    "breeze" sceneSky (verbatim below, its patch switchable), on the real sky
#    and golden textures, every bearing and roughness; isolation in haze, at
#    night, for a low sun and for the fallback sky.
# 2. Production Renderer: B on/off, haze, night, low sun, missing sky
#    resources and an on-off-on toggle without leakage. No app launch.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-bluesky-test.XXXXXX")
printf 'Blue-sky fixture output: %s\n' "$out"
xcrun -sdk macosx metal -I"$root/src" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$out/Pearl.metallib"
cat > "$out/probe.metal" <<'EOF'
#include "Pearl.metal"
// Reference: sceneSky of lowbeam19/blueFlight22/breeze.metal, verbatim except
// for its name and the patch switch. patch=false is the basis (normal) sky.
float3 breezeSceneSky(texture2d<float> sky, texture2d<float> golden, float3 ray, float3 sun, uint flags, float rough, bool patch) {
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
    if (patch && clearDay>0.f) {
        float level=smoothstep(.042f,.133f,alt);
        float3 basic=float3(.012f,.125f,.625f)
           +float3(1.52f,2.f,2.50f)*exp(-max(.077f,alt)*float3(8.078f,4.227f,5.026f));
        basic.z+=2.517f*(1.f-smoothstep(.204f,.609f,alt));
        float3 clear=(1.f+clamp(cosS,-.80f,.54f)*float3(.85f,.728f,.464f))*basic;
        float3 next=mix(float3(.71f,1.32f,2.12f),clear*float3(.745f,.867f,.921f),level);
        skyL=mix(skyL,next,clearDay*.988f);
    }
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
struct Case { float4 ray; float4 sun; uint4 flags; float4 knobs; }; // knobs.x: rough
struct Result { float4 live; float4 breeze; float4 basis; };
kernel void probe(device const Case* cases [[buffer(0)]], device Result* out [[buffer(1)]],
                  texture2d<float> sky [[texture(0)]], texture2d<float> golden [[texture(1)]],
                  uint i [[thread_position_in_grid]]) {
  Case c = cases[i];
  uint f = c.flags.x, base = f & ~pearlBlueSkyFlag;
  out[i].live = float4(sceneSky(sky, golden, c.ray.xyz, c.sun.xyz, f, c.knobs.x), 0);
  out[i].breeze = float4(breezeSceneSky(sky, golden, c.ray.xyz, c.sun.xyz, base, c.knobs.x, true), 0);
  out[i].basis = float4(breezeSceneSky(sky, golden, c.ray.xyz, c.sun.xyz, base, c.knobs.x, false), 0);
}
EOF
xcrun -sdk macosx metal -I"$root/src" -c "$out/probe.metal" -o "$out/probe.air"
xcrun -sdk macosx metallib "$out/probe.air" -o "$out/probe.metallib"
for kind in full none; do
  mkdir -p "$out/$kind/sky"
  cp "$out/Pearl.metallib" "$out/$kind/"
done
cp "$root"/assets/sky/spec*.rgba16f "$root/assets/sky/diffuse.rgba16f" "$root/assets/sky/twilight.rgb9e5" "$out/full/sky/"
xcrun clang++ -std=c++20 -O2 -fobjc-arc -I"$root/src" "$root/tests/native-bluesky.mm" "$root/src/Renderer.mm" \
  -framework Foundation -framework Metal -framework QuartzCore -framework ImageIO -framework CoreGraphics \
  -o "$out/native-bluesky"
"$out/native-bluesky" "$root/assets" "$out/probe.metallib" "$out"
