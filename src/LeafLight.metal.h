#pragma once
// Main material pass only, after the ordinary atlas sample and cutout.
#ifndef PEARL_LEAFLIGHT
#define PEARL_LEAFLIGHT 1
#endif

inline float3 pearlLeafLight(thread const Pixel& i, constant ViewData& view, float4 leaf) {
#if PEARL_LEAFLIGHT
    // Top right is ficus, bottom left sidra. The other diagonal holds
    // palm fronds and hedge sprigs. At night the renderer parks the sun overhead.
    bool ficus=i.uv.x>=2.5f;
    if (ficus==(i.uv.y>=.5f) || (view.pad0&night::flag)) return 1.f;

    // A cell spans just under half the atlas. Fade the extra contrast on
    // grazing or small sprays as their narrow dimension falls from ~49 to
    // ~16 pixels. Let the sampler choose its usual anisotropic mip throughout.
    float2 dx=dfdx(i.uv), dy=dfdy(i.uv);
    float span=sqrt(max(dot(dx,dx),dot(dy,dy)));
    float resolved=1.f-smoothstep(.010f,.030f,span);
    float nearWeight=1.f-smoothstep(32.f,90.f,length(i.p));
    float daylight=smoothstep(.02f,.24f,view.sun.y);

    // Judge the filtered, straight linear colour before instance tint or
    // coverage shading. Sidra is paler with a tighter spread around its median.
    float y=dot(leaf.rgb,float3(.24f,.68f,.08f))/max(leaf.a,.001f);
    float high=ficus ? .164f : .304f;
    float blade=smoothstep(ficus ? .050f : .149f,high,y);
    float gain=mix(ficus ? -.40f : -.36f,ficus ? .76f : .50f,blade);
    // A soft shoulder returns the brightest veins towards the original.
    gain/=1.f+6.f*max(y-high,0.f);
    gain*=resolved*nearWeight*daylight;
    // Keep the pale, raised tips yellow-green, leaving shade neutral.
    return 1.f+gain+max(gain,0.f)*float3(.18f,0.f,-.40f);
#else
    return 1.f;
#endif
}
