// A coarse, asynchronous water-visibility test on the opaque depth buffer.
// Geometry beyond the planar reflection's reach uses sky and shoreline only.
@group(0) @binding(0) var paint:texture_2d<f32>;
@group(0) @binding(1) var zbuffer:texture_depth_2d;
@group(0) @binding(2) var<storage,read_write> wet:atomic<u32>;
@compute @workgroup_size(8,6)
fn check(@builtin(global_invocation_id) id:vec3u) {
    let size=textureDimensions(paint);
    let ix=vec2i((id.xy*2u+1u)*size/vec2u(128u,72u));
    let tag=u32(textureLoad(paint,ix,0).a*255.+.5);
    if((tag&31u)==11u && textureLoad(zbuffer,ix,0)>.000082) {
        atomicAdd(&wet,1u);
    }
}
