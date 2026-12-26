@group(0) @binding(0) var linearSampler:sampler;
@group(0) @binding(1) var source:texture_2d<f32>;
@vertex fn main(@builtin(vertex_index) i:u32)->@builtin(position) vec4f {
    return vec4f(vec2f(f32((i<<1u)&2u),f32(i&2u))*2.-1.,0.,1.);
}
@fragment fn reduce(@builtin(position) p:vec4f)->@location(0) vec4f {
    let uv=p.xy/vec2f(max(textureDimensions(source)/2u,vec2u(1)));
    return textureSampleLevel(source,linearSampler,uv,0.);
}
