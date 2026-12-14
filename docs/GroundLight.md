# Near-ground ambient visibility

The offline field records short-range ambient contact around actual static scene geometry. It is independent of the sun and must affect only a portion of indirect light. It does not replace direct shadow maps, screen-space ambient effects, or the existing large-scale street sky-visibility field. Terrain, road surfaces and water are not used as blockers. Dynamic player, traffic and pedestrians are not baked.

The full field covers x [-2700, 3550) and z [-1640, 1700) at 0.5 m per texel: 12,500 x 6,680, 167,000,064 bytes including its header (159.3 MiB). It is linear RG8: R is ambient visibility; G is the reference receiver height in 0.125 m steps from -12 m, with zero reserved for an unrepresented receiver. A field with no receiver returns neutral. The reference height lets the shader avoid applying a bridge-deck bake to a lower underpass, or ground contact to upper floors. One x/z texel represents only one height: where roads overlap, the unrepresented surface fades to neutral rather than gaining a false dark patch. Water must be excluded by the caller. Terrain slopes, rail tops and very thin features are approximations at 0.5 m, and a field must be rebaked when static geometry changes.

## Integration

Copy a validated final `.pgl` file to `resourceDir/ambient/groundlight.pgl`. In Objective-C++ include `GroundLightMetal.hpp` and call `pearl::loadGroundLight(device, resourceDir, result)`. It validates the complete file and creates an `RG8Unorm` texture; on failure it returns false without changing the output. Trial and incomplete-layer data are rejected by default. An explicit fourth argument `true` permits those for controlled previews. The result contains the texture, header and `GroundLightUniforms`; the latter is a 32-byte, 16-byte-aligned match for `PearlGroundLightUniforms` in Metal.

Include `GroundLight.metal.h`, bind the texture and uniform, and apply the factor to the desired part of indirect lighting only:

```metal
float contact = pearlGroundIndirectFactor(groundField, groundUniforms,
    worldPosition, worldNormal, 0.6f);
indirect *= contact;
```

The helper returns neutral outside the rectangle, where receiver height is missing or mismatches the world point, and on vertical-facing surfaces. `portion` selects how much of the indirect component receives the contact effect. Do not apply it to direct sunlight, specular, water, the cockpit or emissive materials. If loading fails, use a factor of one. The field is tied to the geometry snapshot; a trial must not silently be used as the final bake.

## Method and limits

The baker calls the project's C++ world builders and uses the same two-level instanced BVH as the probe baker. Terrain and roads provide upward-facing receiver geometry; district, landmark, landscape, signs and street-life geometry provide blockers. Near LOD instances are retained and far substitutes dropped to avoid stacked LODs. Sign artwork and glass are excluded; the signs layer is isolated and its elevated sign/backing triangles removed while low supports remain. Textured foliage cards and solid leaf crowns use deterministic partial transmission rather than acting as opaque billboards. Other translucent and alpha-textured materials are approximated.

A receiver point 7 cm above the surface traces 64 deterministic cosine-weighted hemisphere rays to 12 m, plus 16 low-angle contact rays to 3 m. Both contributions decrease with distance and the maximum baked darkening is capped at 58%. A height-aware 5 x 5 filter smooths the sampled result without filtering across height discontinuities. A coarse active-tile mask skips areas more than 12 m from all blocker bounds. This is an ambient approximation: repeated meshes, thin fences or leaf cards can still alias, and broad planar vegetation or unmodelled texture cutouts can change the result. In particular, signs and transparent surfaces should be checked in the final scene.

## File format and rebake

Version 1 is little-endian: a 64-byte `GroundLightHeader` followed by `width * height * 2` row-major RG8 bytes. The header is eight-byte `PGRLIT01`; uint32 version, width, height, layers, flags; float32 x0, z0, cell size, base height, height step; and four reserved uint32s. Layer bits are terrain 1, roads 2, districts 4, landmarks 8, landscape 16, signs 32 and street life 64. Flags bit 0 marks missing layers; bit 1 marks a trial. The loader validates version, dimensions, flags, height encoding, finite origin, cell size and exact file length. `--final` is accepted only for the full field and still marks missing layers; use it only after the final static geometry is reviewed.

From an isolated snapshot containing `src/`, `tools/probes/`, `tools/ambient/` and `assets/pearl.map`, on Linux with CUDA 12.6:

```sh
mkdir -p "$CLEAN_DEV_BUILDS/pearl-groundlight"
tools/ambient/build.sh cuda "$CLEAN_DEV_BUILDS/pearl-groundlight/bake"
OMP_NUM_THREADS=8 "$CLEAN_DEV_BUILDS/pearl-groundlight/bake" \
  assets/pearl.map /path/to/output/groundlight.pgl --final
```

