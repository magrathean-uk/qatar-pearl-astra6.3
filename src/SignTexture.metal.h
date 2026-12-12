#pragma once
// Native-resolution sign atlas lookup. Bound by Renderer.mm beside the
// material array: texture(5) in material, texture(2) in rearMaterial. A 1x1
// placeholder means no native sheet; fall back to the 1024 px array slice.
// Signs are excluded from temporal jitter, so filtering alone carries the
// lettering: trilinear plus 8x anisotropy for raking street-blade views.
constexpr sampler signSampler(coord::normalized, address::clamp_to_edge, filter::linear,
                              mip_filter::linear, max_anisotropy(8));
float4 signAlbedo(texture2d<float> signs, texture2d_array<float> albedos, uint mask, float2 uv) {
    if (signs.get_width()>1u)
        return signs.sample(signSampler,clamp(uv,float2(.00001f),float2(.99999f)));
    return atlasSample(albedos,mask,Sign,uv);
}
