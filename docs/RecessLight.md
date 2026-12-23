# Recess light in the native renderer

The renderer reads the optional baked file `ambient/recess.pao` (format and bake: [Recess.md](Recess.md)) at every `Renderer::upload` and uses it to take a fraction of indirect diffuse light out of sheltered masonry near corners, reveals and seams. Sun, shadows, specular, reflections, emitters and colour grading are untouched.

## Host

* `upload` loads `<resources>/ambient/recess.pao` with `pearl::Recess::load` and calls `lookup(mesh)` for every valid mesh. Matched meshes copy their bytes, all other meshes get 255, into one `MTLBuffer` of one byte per uploaded vertex, at the same base vertex as the vertex buffer. The `Recess` object is a local of the upload and is released before it returns. No CPU copy is retained.
* Each successful upload logs one line: baked meshes in the file, matched meshes, matched and total vertices, and how many matched vertices are below 255.
* A missing or invalid file, no matching mesh, a failed allocation, a missing shader or `PEARL_RECESS=0` leave the buffer nil and draw with the previous G-buffer pipeline. The first such reason is logged once per renderer.
* `PEARL_RECESS=0` is read at `init`, so the comparison pipeline is not even built.
* A reupload replaces the buffer together with the vertices and indices, so it is idempotent. A file rewritten between uploads is read again.

## GPU

* Only the opaque G-buffer pass changes, and only while the buffer exists: `packedRecessVertex` (vertex buffer 3, `uchar`, indexed by the same `vertex_id` as the vertices, which includes the base vertex) replaces `packedSceneVertex`. Both call the same `scenePixel`. Shadow, overhead, waterfront mirror and cabin rear-view passes keep their old functions and bindings.
* Coverage is `1 - byte/255`, interpolated per fragment. It is set only for static draws (`tint.w >= .5`) of Stucco, Concrete, Stone, Tile, Wood and Metal, the baker's casting set. Dynamic draws stay at zero even if they share a baked mesh.
* G-buffer `colour.a` holds an 8-bit code: material in the low five bits (including the private `Count` code of a lit mirror image), recess level 0 to 7 in the high three bits. Neutral pixels keep level 0, so every code below 32 has its old meaning and byte value. The level is dithered with interleaved gradient noise that moves with the temporal jitter, so it is unbiased and the temporal resolve averages it into a smooth gradient.
* `gMaterial` and `gRecess` decode it in every consumer of the G-buffer colour: lighting, develop (wet and glossy reflections, SSR) and the temporal resolve. The overhead `localColour` side target still stores a plain material code.
* Lighting multiplies the final indirect diffuse term by `1 - 0.45 * level/7`, the starting strength in Recess.md. Direct sun, shadow, specular and reflected light are unchanged.

## Check

`bash tests/native-recess.sh` (Mac, runs under `hostload run --pool xcode`) builds the production metallib and `Renderer.mm` into a scratch folder under `$CLEAN_DEV_BUILDS` and renders a synthetic courtyard with Metal API and shader validation on. It checks:

* the code helpers on the GPU over all 256 bytes and 67,584 encodes, including Count and the passenger tag;
* pixel-identical output against `PEARL_RECESS=0` for an all-255 file, missing, bad checksum, truncated, bad magic and changed-mesh files;
* zero bytes on glass, sign, lamp, water, facade, interior, leaves, paint, chrome, cloth and road materials, and on a dynamic draw of a baked mesh, change nothing;
* a left-wall-only file at a non-zero base vertex darkens only the left wall;
* darkening stays fractional, is larger on the shaded wall than on the sunlit one, never brightens a pixel away from silhouettes, and leaves the sky intact, with temporal resolve on and off;
* reuploads, including after another scene, reproduce the image exactly.

It writes `pair.png`, `temporal.png` and `specials.png` for inspection. `RECESS_VALIDATION=0` turns off Metal validation.
