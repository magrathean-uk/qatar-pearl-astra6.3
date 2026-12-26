# Local ambient visibility

`ambient/recess.pao` is optional. Each selected mesh has one byte per original vertex. Zero means fully covered and 255 means clear. Values are linear. Apply a fraction of the coverage to indirect diffuse light only. Leave the sun, direct shadows, emissive light and ground field alone.

## Host upload

Include `Recess.hpp` from C++ or Objective-C++. Keep the file alive from resource setup through mesh upload.

```cpp
pearl::Recess ao;
bool loaded = ao.load(res + "/ambient/recess.pao");
size_t bakedMeshes = ao.size();

// Once per static mesh, before repacking its vertices.
const uint8_t* visibility = ao.lookup(mesh);
for (size_t i = 0; i < mesh.v.size(); ++i)
    destination[i] = visibility ? visibility[i] : 255;
```

A missing or invalid file returns false and clears all entries. A changed or absent mesh returns null. Each pointer remains valid until reload or destruction. Copy bytes during setup and release the CPU file afterwards. For a normalised byte attribute, a starting point for the renderer is `indirectDiffuse *= mix(1.f, visibility, .45f)`. Keep dynamic draws neutral even if they share geometry. The renderer and packaged asset are separate integration steps.

## Native export and Linux bake

Run from the project root in Bash after the native app build. Use its exact object directory and map. Even small changes from compiler flags or platform maths can change geometry bits. Set `PEARL_OUT` if the app was built outside the default location. Stage only the dump, baker and headers for Hostman.

```bash
set -eu
out=${PEARL_OUT:-"$CLEAN_DEV_BUILDS/the-pearl-qatar"}
job=$(mktemp -d "$CLEAN_DEV_BUILDS/recess.XXXXXX")
mkdir -p "$job/input/src" "$job/input/tools/recess"
bash tools/recess/build.sh export "$job/export" "$out/obj"
"$job/export" assets/pearl.map "$job/input/recess.mesh"
cp src/{Pearl,Recess}.hpp "$job/input/src/"
cp tools/recess/{build.sh,bake.cpp,*.hpp} "$job/input/tools/recess/"
(
  cd "$job"
  ~/dev/records/hostman/bin/hostman-run the-pearl-qatar \
    --src "$job/input" --get recess.pao -- bash -ec \
    'bash tools/recess/build.sh bake ./bake && ./bake recess.mesh recess.pao 20 64'
)
test -s "$job/hostman-results/the-pearl-qatar/recess.pao"
mkdir -p assets/ambient
cp "$job/hostman-results/the-pearl-qatar/recess.pao" assets/ambient/recess.pao
```

Then package normally so the resource is included before signing. The exporter links `Map.o`, `Terrain.o`, `Roads.o`, `Districts.o` and `Landmarks.o`. `tools/recess/scene.hpp` calls the first four scene builders in app order, selects the meshes and stops before Landscape. The baker accepts 1 to 64 threads and an even 8 to 512 rays per probe. Defaults are up to 20 hardware threads and 64 rays. Run the bake on Linux.

## What contributes

* Select placed Districts and Landmarks meshes and the deck and two face detail levels at each mapped CanalArch crossing. Match the five placements at each midpoint. Other Terrain and all Roads meshes are excluded.
* Only triangles wholly made from Stucco, Concrete, Stone, Tile, Wood or Metal cast and receive. Empty, unreferenced, excluded and degenerate-only vertices stay at 255. A selected mesh keeps its original indexing, including excluded parts.
* A local median-split BVH finds the nearest two-sided hit for each cosine-weighted direction. Paired golden-angle disk samples are shared across probes. A smooth cubic falloff reaches zero coverage at 2.2 local metres.
* Matching positions and normals share a probe across UV and material seams. The origin moves 6 mm along the geometric surface normal and up to 18 mm towards the face interior, limited by the narrowest adjacent triangle. This lets a corner see its adjoining wall. Reject hits within 1.5 mm and almost parallel finishes within 9 mm of the receiver plane.
* Coverage decreases with the largest incident triangle area or squared quarter-span, whichever is greater. A tiny contact has little effect on a long face. This cannot reconstruct shadow detail between widely spaced vertices.
* Each mesh is independent. Neighbouring meshes, other instances and other detail levels cannot occlude it. Scale changes the effective world radius. Re-export after changing geometry, vertex ordering or material assignments.

## Binary contract

Both files use little-endian integers and IEEE binary32. Keys are sorted by vertex count, index count and hash. A key is two uint32 counts followed by a uint64 hash of the exact ordered position, normal, material and index words. UVs, colours, names, pointers, placement and instance count are absent. The hash is a cache key and has a finite collision probability.

* `PRMESH01` has three uint32 totals for meshes, vertices and indices. Each key precedes 28 bytes per vertex and four bytes per index. The baker validates sizes, finite positions, normals, materials, index bounds and every fingerprint before tracing.
* `PRECAO01` has two uint32 totals for meshes and visibility bytes, then a uint64 FNV-1a checksum over all records. Each record is its 16-byte key followed immediately by its visibility bytes. The loader checks exact file length, strict key ordering, per-record bounds, final byte total and checksum. Limits are 65,536 records, 16 MiB of visibility, 1,048,576 vertices and 4,194,304 indices per mesh.

## Focused checks

`tests/run.sh` discovers `tests/check-recess.sh` on the Linux test lane. For the focused check alone, use `~/dev/records/hostman/bin/hostman-run the-pearl-qatar -- bash tests/check-recess.sh`. It compares single-thread and multithread outputs, checks flat, tilted, enclosed and oversized faces, seams, excluded materials, range and geometry changes, then tries damaged files.

`bash tests/native-recessfile.sh` compares the shipped `assets/ambient/recess.pao` with the buildings. It runs on the Mac only, as part of the release gate, because the keys need the app's own objects. It prints the selected and matched meshes for the canal crossings, the districts and the landmarks, names the first meshes without an entry, and counts the entries that no mesh uses. A mesh without an entry fails it, and so does an unused entry, apart from the numbers accepted at the top of `tests/native-recessfile.cpp`. Those stay at zero until the first run on the Mac shows how many differences the present file has. After a change to a building, bake again or accept the loss there on purpose.

For a Linux map smoke test with the five prebuilt Linux world objects in `$obj` and an empty output directory `$d`, run the following on the same host.

```bash
bash tools/recess/build.sh export "$d/export" "$obj"
"$d/export" assets/pearl.map "$d/recess.mesh"
bash tools/recess/build.sh bake "$d/bake"
"$d/bake" "$d/recess.mesh" "$d/smoke.pao" 8 8
c++ -std=c++26 -O2 -Isrc -Itools/recess tests/RecessTest.cpp -o "$d/test"
"$d/test" map "$d"
```

The map check reconstructs meshes from the dump and verifies every lookup and excluded vertex. It measures portability of the data path. Native production keys must come from the matching native app objects.
