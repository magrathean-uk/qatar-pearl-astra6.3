# Geometry helper (src/Geo.hpp)

Header-only C++23, depends on src/Pearl.hpp only, no Geo.cpp. Everything is in namespace pearl; internals sit in pearl::geo_detail.
Checks: tests/check-geometry.sh (lane test). Examples: tests/GeometryExamples.cpp.

## Model
- Build with a Geo, hand the mesh over with finish(scene): moves the mesh, clears the builder, returns the mesh id, adds no Instance (shrinks spare capacity first).
- Vertex = 48 bytes (Pearl.hpp). Flat faces own their vertices (hard edges), curved surfaces share rings and smooth normals.
- Winding CCW seen from outside, normals unit and consistent with the winding (Geo::validate asserts this).
- UV: tiles, 1 tile per metre everywhere. Closed loops (tube/cone/lathe sides, sphere, torus, closed sweeps, closed ribbons) snap the loop to a whole number of tiles, so wrapped textures have no seam. A duplicated seam vertex carries u = tile count.
- Planar geometry in x,z, yaw 0 = north (-z), pitch positive nose up, roll positive right side down; rotation order roll, pitch, yaw (yaw alone is exactly the contract formula).
- One Geo per thread; merge with append().

## API
| call | notes |
|---|---|
| quad(a,b,c,d,col,mat,u,v) | a,b,c,d CCW from the front. u,v = tiles per metre along a->b and a->d (default 1/m). Planar UV. Non-planar quads get the averaged normal. |
| quadUV(a,b,c,d,col,mat,u0,v0,u1,v1) | explicit texture rectangle (signs, decals): a=(u0,v0) b=(u1,v0) c=(u1,v1) d=(u0,v1) |
| tri(a,b,c,col,mat) | flat triangle, world-axis planar UV (continuous across coplanar neighbours) |
| box(centre,size,col,mat,yaw) / obox(...,yaw,pitch,roll) | 24 v, 12 t; UV in metres per face |
| beam(a,b,width,depth,col,mat) | bar between two points; width horizontal, depth vertical; 24 v, 12 t |
| roundedBox(centre,size,r,col,mat,yaw,seg,pitch,roll) | all edges rounded, radius clamps to half the smallest side. seg 1: 96 v / 108 t, seg 2 (default): 216 v / 300 t, seg 4 smooth |
| tube(a,b,r,col,mat,sides) | capped cylinder; sides 8: 52 v / 32 t |
| cone(a,b,ra,rb,col,mat,sides) | capped frustum; rb or ra 0 gives a point (no degenerate triangles); sides 10: 64 v / 40 t |
| sphere(c,radii,col,mat,slices,stacks) | ellipsoid; 12x8: 115 v / 168 t; poles are triangles |
| dome(c,radii,col,mat,slices,stacks,base) | upper hemisphere, base=true adds the floor disc |
| disc(c,r,normal,col,mat,sides) | flat disc facing normal |
| torus(c,axis,R,r,col,mat,sides,ringSides) | tyres, rings; 20x10: 231 v / 400 t |
| lathe(base,axis,profile,col,mat,sides,closed,smoothDeg) | surface of revolution. profile = (radius, height), CCW with the solid on the left (bottom to top on the outside, end at radius 0 for a cap). Neighbouring segments closer than smoothDeg share smooth normals, sharper ones become hard edges |
| sweep(path,profile,col,mat,closedPath,closedProfile,capEnds,smoothDeg) | profile (x right, y up) along a 3D polyline, mitred; u = profile arc, v = path length. A closed profile given clockwise is reversed for you. capEnds triangulates both ends |
| ribbon(path,width,col,mat,yOffset,closed) | flat strip facing up (roads, paths); u across, v along |
| pipe(path,radius,col,mat,sides,closedPath) | round bar along a polyline (rails, cables, bent trunks), capped when open |
| polygon(ring,[holes],col,mat) | triangulated horizontal polygon facing up. Concave, either winding, repeated closing vertex, duplicates, collinear points and holes are fine. Only referenced vertices are emitted |
| Geo::triangulate(ring,[holes]) | the raw triangle indices (into ring + holes concatenated), CCW from above. 3000-vertex concave ring: about 11 ms |
| extrude(ring,baseY,height,col,mat) | outward walls + roof, no floor (it sits on the ground); negative height extrudes downward |
| prism(ring,holes,baseY,height,col,mat,roof,floor) | extrusion with courtyard holes (hole walls face inward), optional floor facing down |
| walls(ring,y0,y1,col,mat,closed,inward) | walls only; closed=false for fences on an open polyline (faces the right of travel); u runs continuously along the perimeter |
| archCurve(halfW,rise,shape,segs) | points left to right, relative to the spring line. Shapes Round, Segmental (rise <= halfW), Pointed. rise < 0 = shape default (halfW, 0.35 halfW, 1.35 halfW) |
| archway(baseCentre,totalW,wallH,openW,springH,depth,col,mat,yaw,shape,segs,rise) | wall with an arched opening, front faces local +z (south at yaw 0), no floor face, rise clamped to fit under wallH; soffit and jambs face the opening |
| arcade(a,b,bays,pierW,wallH,springH,depth,col,mat,shape,segs,rise) | row of arches along a->b, front faces the right of a->b; internal pier sides are not emitted |
| mark() / transform(mark,t,yaw,pitch,roll,scale) / mirrorCopyX(mark,planeX) | move, rotate, scale (negative scale flips winding correctly, normals via inverse scale) or mirror-duplicate everything added after the mark: build the right half of a vehicle, mirror it |
| append(mesh,p,yaw,scale,tint,pitch,roll) | bake another mesh in (chunk merging, per-chunk batches) |
| Geo::validate(mesh), area, volume, bounds | diagnostics; volume is signed, exact for closed meshes (a mesh standing open on y=0 measures correctly) |

Cost reference: 20000 boxes + 5000 rounded boxes build in about 50 ms (Apple Silicon, -O1), 1.56 M vertices, 91 MB uncompressed. Use instances for anything repeated; a lamp post is 398 verts, a car 2260.

## Usage
    #include "Geo.hpp"
    using namespace pearl;
    Geo g;
    g.extrude(osmFootprint, 0, 12.0f, {0.9f,0.82f,0.66f}, Stucco);           // building shell, any winding
    g.polygon(roofRingAtTop, {0.6f,0.6f,0.6f}, Concrete);                    // flat ground/roof patches
    g.arcade({-8,0,8.01f}, {2,0,8.01f}, 5, 0.5f, 3.4f, 2.2f, 0.5f, trim, Stucco, ArchShape::Pointed);
    g.ribbon(roadCentreLine, 7.0f, asphalt, Asphalt);                         // y of the path is the surface height
    g.dome({6,7,-4}, {2.2f,1.8f,2.2f}, tileBlue, Tile, 20, 6, true);
    uint32_t id = g.finish(scene);                                            // then scene.objects.push_back(Instance{id, pos, yaw})

Vehicle side items: Geo::Mark m = g.mark(); g.box(...right mirror...); g.mirrorCopyX(m);
Tyre: build once in a separate Geo (lathe along x), then g.append(wheel.m, pos, yaw) four times.

Ready-made, validated examples in tests/GeometryExamples.cpp (pearl::geoexamples): lampPost, palm, minaret, courtyardHouse, car, roadSegment. Set GEO_OBJ_DIR=<dir> when running tests/check-geometry.sh to dump them as OBJ.

## Caveats
- quad() u,v are densities (tiles per metre), not extents. Use quadUV for a full-texture rectangle.
- Pitch/roll order and signs here are my choice (the contract only fixes yaw). If the renderer rotates Instance.pitch/roll differently, only obox/roundedBox/transform/append with non-zero pitch or roll are affected.
- extrude/archway/arcade have no floor; prism(..., floor=true) adds one.
- lathe profiles must be CCW; only closed sweep profiles are auto-corrected.
- Horizontal widths are mitred in sweep, so very sharp turns (under about 150 degrees interior) are clamped to a 4x mitre.
- Triangulation is ear clipping with hole bridging, O(n^2) worst case; stuck (self-touching) input still terminates, clipping the cheapest convex corner. Self-intersecting rings give unspecified (but safe) triangles.
