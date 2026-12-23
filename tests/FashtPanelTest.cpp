// Floresta circle approach sign (fashtPanel33, blueFrame33 c26/c36, Q_9178, blueRefine33): plan, seat, grade, mesh,
// atlas legend, clipping, contacts, driver view and fail-closed registration, as the app uses them. docs/FashtPanel.md.
#include "FashtPanel.hpp"
#include "Geo.hpp"
#include "Landscape.hpp"
#include "Roads.hpp"
#include "SignsAtlas.hpp"
#include "Terrain.hpp"
#include "WorldObstacles.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <string>

using namespace pearl;
using namespace pearl::signs;
namespace fp=pearl::signs::fashtpanel;

namespace {
int checks=0;
void check(bool ok,const char* message) {
  ++checks;
  if (!ok) { std::fprintf(stderr,"FAIL FashtPanel: %s\n",message); std::exit(1); }
}
constexpr Vec3 up{0,1,0};
float flat(Vec3 a,Vec3 b) { return std::hypot(a.x-b.x,a.z-b.z); }
Way& way(MapData& m,int64_t id,const char* pearlKind="road") {
  for (auto& w:m.ways) if (w.id==id && w.get("pearl")==pearlKind) return w;
  std::fprintf(stderr,"missing way %lld\n",(long long)id); std::exit(2);
}
size_t ours(const std::vector<Placement>& plan) {
  return size_t(std::count_if(plan.begin(),plan.end(),[](const Placement& p){ return fp::owns(p.key); }));
}
Vec3 rightOf(Vec3 d) { return {-d.z,0,d.x}; }
// Station on Pearl Boulevard: axis26 s (2259.4 at the leg's first node), d signed, driver right positive.
struct SD { float s,d; Vec3 t; };
SD station(const MapData& map,Vec3 p) {
  float s0=2259.4f;
  const Way *leg=nullptr,*road=nullptr;
  for (auto& w:map.ways) { if (w.id==fp::leg) leg=&w; if (w.id==fp::road) road=&w; }
  for (size_t i=0;i+1<leg->pts.size();++i) s0+=flat(leg->pts[i],leg->pts[i+1]);
  float best=1e9f; SD r{};
  for (size_t i=0;i+1<road->pts.size();++i) {
    Vec3 t=road->pts[i+1]-road->pts[i],v=p-road->pts[i]; t.y=v.y=0; float n=length(t); t=t/n;
    float a=dot(v,t),gap=length(v-t*std::clamp(a,0.f,n));
    if (gap<best) best=gap,r={s0+a,dot(v,rightOf(t)),t};
    s0+=n;
  }
  return r;
}

struct Triangle { Vec3 a,b,c; uint32_t mat; Color colour; float u; };
struct Hit { float distance=1e6f; uint32_t mat=Count; Color colour{}; float u=0; };
using Faces=std::vector<Triangle>;
Hit cast(const Faces& faces,Vec3 eye,Vec3 dir) {
  Hit hit;
  for (auto& f:faces) {
    Vec3 u=f.b-f.a,v=f.c-f.a,h=cross(dir,v),d=eye-f.a,q=cross(d,u);
    float det=dot(u,h);
    if (std::abs(det)<1e-10f) continue;
    float b=dot(d,h)/det,c=dot(dir,q)/det,t=dot(v,q)/det;
    if (b>=-1e-5f && c>=-1e-5f && b+c<=1+1e-5f && t>0 && t<hit.distance) hit={t,f.mat,f.colour,f.u};
  }
  return hit;
}
void collect(Faces& out,const Scene& scene,Vec3 pos,float range,float ceiling=8.f) {
  for (const auto& o:scene.objects) {
    if (o.nearD!=0 || (o.p.x!=0 && flat(o.p,pos)>range+150)) continue;
    const auto& mesh=scene.meshes[o.mesh];
    geo_detail::Rot rot(o.yaw,o.pitch,o.roll);
    auto world=[&](Vec3 p) { return o.p+rot({p.x*o.scale.x,p.y*o.scale.y,p.z*o.scale.z}); };
    for (size_t i=0;i<mesh.i.size();i+=3) {
      auto& v=mesh.v[mesh.i[i]];
      Vec3 a=world(v.p), b=world(mesh.v[mesh.i[i+1]].p), c=world(mesh.v[mesh.i[i+2]].p);
      if (std::min({a.x,b.x,c.x})>pos.x+range || std::max({a.x,b.x,c.x})<pos.x-range ||
          std::min({a.z,b.z,c.z})>pos.z+range || std::max({a.z,b.z,c.z})<pos.z-range ||
          std::min({a.y,b.y,c.y})>ceiling) continue;
      out.push_back({a,b,c,v.mat,{v.c.x*o.tint.x,v.c.y*o.tint.y,v.c.z*o.tint.z},v.u});
    }
  }
}
size_t zfight(const Mesh& m) {
  size_t n=0;
  for (size_t i=0;i<m.i.size();i+=3) {
    Vec3 a=m.v[m.i[i]].p,b=m.v[m.i[i+1]].p,c=m.v[m.i[i+2]].p,na=unit(cross(b-a,c-a));
    Vec3 g=(a+b+c)/3;
    for (size_t j=0;j<m.i.size();j+=3) {
      if (i==j) continue;
      Vec3 p=m.v[m.i[j]].p,q=m.v[m.i[j+1]].p,r=m.v[m.i[j+2]].p,nb=unit(cross(q-p,r-p));
      if (std::abs(dot(na,nb))<.9999f || std::abs(dot(g-p,nb))>.0004f) continue;
      Vec3 e0=q-p,e1=r-p,w=g-p;
      float d00=dot(e0,e0),d01=dot(e0,e1),d11=dot(e1,e1),d20=dot(w,e0),d21=dot(w,e1),den=d00*d11-d01*d01;
      if (std::abs(den)<1e-14f) continue;
      float v=(d11*d20-d01*d21)/den,u=(d00*d21-d01*d20)/den;
      if (v>.01f && u>.01f && u+v<.99f) ++n;
    }
  }
  return n;
}
const AtlasPanel* panel(const char* name) {
  for (const auto& p:kAtlas) if (std::string_view(p.name)==name) return &p;
  return nullptr;
}

void atlas(const char* dump) {
  const AtlasPanel* a=panel("fasht_legend");
  check(a!=nullptr,"atlas panel missing");
  check(a->x-kAtlasBleed>=kAtlasSize/2 && a->y-kAtlasBleed>=kAtlasSize/2 && a->x+a->w+kAtlasBleed<=kAtlasSize && a->y+a->h+kAtlasBleed<=kAtlasSize,"legend outside the free lower strip");
  for (const auto& o:kAtlas) if (&o!=a)
    check(!(a->x-kAtlasBleed<o.x+o.w+kAtlasBleed && o.x-kAtlasBleed<a->x+a->w+kAtlasBleed &&
            a->y-kAtlasBleed<o.y+o.h+kAtlasBleed && o.y-kAtlasBleed<a->y+a->h+kAtlasBleed),"legend bleed overlaps another panel");
  std::set<std::string> names; size_t n=0;
  for (const auto& l:kAtlasLines) {
    if (std::string_view(l.panel)!="fasht_legend") continue;
    ++n; names.insert(l.name);
    check(l.x>=a->x && l.y>=a->y && l.x+l.w<=a->x+a->w && l.y+l.h<=a->y+a->h && l.w>20 && l.h==25,"line outside its panel");
    for (const auto& o:kAtlasLines) if (&o!=&l && std::string_view(o.panel)==l.panel)
      check(l.x+l.w<=o.x || o.x+o.w<=l.x || l.y+l.h<=o.y || o.y+o.h<=l.y,"legend lines overlap");
    // On the sign: inside the cobalt field, clear of the diagram and of every other line.
    float x0=l.left, x1=l.left+l.w/fp::kLegendPxPerM, y0=l.y0-l.h/2.f/fp::kLegendPxPerM, y1=l.y0+l.h/2.f/fp::kLegendPxPerM;
    check(x0>-fp::inner && x1<fp::inner && y0>fp::panelY0 && y1<fp::openTop(x0) && y1<fp::openTop(x1),"line leaves the panel");
    float gx=std::max({fp::ringX-.43f-x1,x0-(fp::ringX+.43f),0.f}), gy=std::max({fp::ringY-.61f-y1,y0-(fp::ringY+.43f),0.f});
    check(gx>0 || gy>0,"line over the roundabout diagram");
    for (const auto& o:kAtlasLines) if (&o!=&l && std::string_view(o.panel)==l.panel) {
      float ox0=o.left, ox1=o.left+o.w/fp::kLegendPxPerM, oy0=o.y0-o.h/2.f/fp::kLegendPxPerM, oy1=o.y0+o.h/2.f/fp::kLegendPxPerM;
      check(x1<=ox0 || ox1<=x0 || y1<=oy0 || oy1<=y0,"lines overlap on the sign");
    }
  }
  check(n==14,"fourteen legend lines");
  for (const char* k:{"fasht_en1","fasht_en2","fasht_en3","fasht_en4","fasht_en5","fasht_en6","fasht_ar1","fasht_ar2","fasht_ar3","fasht_ar4","fasht_ar5","fasht_ar6","fasht_ten","fasht_tar"})
    check(names.count(k)==1,"legend line missing");
  check(2*fp::inner*fp::kLegendPxPerM>=680,"legend density under a 680 px panel");
  std::ifstream f("assets/textures/Sign.png",std::ios::binary|std::ios::ate);
  auto size=size_t(f.tellg());
  std::printf("atlas: fasht_legend %dx%d at %d,%d, %zu lines at %.0f px/m (%.0f px across the panel); Sign.png %zu bytes\n",
      a->w,a->h,a->x,a->y,n,fp::kLegendPxPerM,2*fp::inner*fp::kLegendPxPerM,size);
  check(f && size<2u*1024*1024,"Sign.png over 2 MiB");
  if (!dump) { std::printf("  (no decoded atlas given: glyph pixels not checked)\n"); return; }
  // Glyphs in the real sheet, decoded independently: slab ground equals the panel gradient, white ink present, none on the slab rim.
  std::ifstream raw(dump,std::ios::binary|std::ios::ate);
  check(raw && size_t(raw.tellg())==size_t(kAtlasSize)*kAtlasSize*3,"decoded atlas size");
  std::vector<unsigned char> px(size_t(kAtlasSize)*kAtlasSize*3);
  raw.seekg(0); raw.read((char*)px.data(),std::streamsize(px.size()));
  auto at=[&](int x,int y) { return &px[(size_t(y)*kAtlasSize+x)*3]; };
  for (const auto& l:kAtlasLines) {
    if (std::string_view(l.panel)!="fasht_legend") continue;
    size_t ink=0, rim=0; float worst=0;
    for (int y=l.y;y<l.y+l.h;++y) for (int x=l.x;x<l.x+l.w;++x) {
      const unsigned char* c=at(x,y);
      bool white=std::min({c[0],c[1],c[2]})>200;
      ink+=white; if (white && (y==l.y || y==l.y+l.h-1 || x==l.x || x==l.x+l.w-1)) ++rim;
    }
    for (int y=l.y+1;y<l.y+l.h-1;++y) {
      Color g=fp::grad(l.y0+(l.h/2.f-(y-l.y+.5f))/fp::kLegendPxPerM);
      const unsigned char* c=at(l.x+2,y);
      worst=std::max({worst,std::abs(c[0]-g.x*255),std::abs(c[1]-g.y*255),std::abs(c[2]-g.z*255)});
    }
    std::printf("  %s: %zu ink px, ground off by %.1f/255\n",l.name,ink,worst);
    check(ink>=60 && rim==0,"glyphs missing or clipped");
    check(worst<=3,"slab ground differs from the panel gradient");
  }
}

void templates(const Mesh& m) {
  auto err=Geo::validate(m);
  check(err.empty(),err.c_str());
  size_t tris=m.i.size()/3, bytes=m.v.size()*sizeof(Vertex)+m.i.size()*4;
  Vec3 lo,hi; Geo::bounds(m,lo,hi);
  size_t z=zfight(m);
  std::printf("fasht_panel: %zu triangles, %zu vertices, %zu bytes, y %.3f..%.3f, x %.3f..%.3f, z %.3f..%.3f, z-fight %zu\n",
      tris,m.v.size(),bytes,lo.y,hi.y,lo.x,hi.x,lo.z,hi.z,z);
  check(tris>0 && tris<4000,"triangle budget");
  check(std::abs(lo.y-fp::footY)<1e-4f && std::abs(hi.y-fp::height)<.003f,"burial or top height");
  check(std::abs(fp::height-5.97f)<.01f && std::abs(2*fp::halfW-4.63f)<.01f,"triangulated 4.63 x 5.97 m");
  check(hi.x<=fp::postX+fp::capHX+1e-4f && lo.x>=-fp::postX-fp::capHX-1e-4f && hi.z<=fp::capHZ+1e-4f && lo.z>=-fp::capHZ-1e-4f,"footprint");
  check(z==0,"coplanar overlap");
  // Byte-identical vertices shared once, first-seen order, none unreferenced (stock 2546 vertices, 1996 distinct).
  { std::set<std::string> distinct; uint32_t next=0; bool order=true;
    for (uint32_t i:m.i) { if (i>next) order=false; if (i==next) ++next; }
    for (const Vertex& v:m.v) distinct.emplace(reinterpret_cast<const char*>(&v),sizeof v);
    check(order && next==m.v.size() && distinct.size()==m.v.size() && m.v.size()==1996,"vertex sharing"); }
  const AtlasPanel* a=panel("fasht_legend");
  float u0=2+a->x/float(kAtlasSize), u1=2+(a->x+a->w)/float(kAtlasSize), v0=a->y/float(kAtlasSize), v1=(a->y+a->h)/float(kAtlasSize);
  size_t atlasTris=0; double whiteArea=0, blueArea=0, ivoryArea=0; size_t gradBad=0;
  for (size_t i=0;i<m.i.size();i+=3) {
    const Vertex &A=m.v[m.i[i]],&B=m.v[m.i[i+1]],&C=m.v[m.i[i+2]];
    Vec3 n=cross(B.p-A.p,C.p-A.p);
    if (A.mat==Sign) {
      bool tex=A.u>=2;
      for (const Vertex* v:{&A,&B,&C}) {
        check((v->u>=2)==tex,"mixed atlas triangle");
        if (tex) check(v->u>=u0 && v->u<=u1 && v->v>=v0 && v->v<=v1,"UV outside the legend panel");
        else check(v->u==.5f && v->v==.5f,"atlas leak");
        if (!tex && v->c.x<.5f && v->p.z>0) { Color g=fp::grad(v->p.y); if (length(g-v->c)>1e-5f) ++gradBad; }
      }
      if (tex) { check(n.z>0 && A.p.z>fp::zP,"legend slab faces away or sits behind the panel"); ++atlasTris; }
      else if (A.p.z>0) {
        check(n.z>0,"sign face does not look at the driver");
        if (A.c.x>.9f) whiteArea+=n.z*.5; else blueArea+=n.z*.5;
      }
    }
    if (A.mat==Stucco && std::abs(unit(n).z)>.99f && n.z>0 && (A.p.y+B.p.y+C.p.y)/3>fp::capTop) ivoryArea+=n.z*.5;
    check(A.mat==Sign || A.mat==Stucco || A.mat==Paint,"material");
  }
  double ring=3.14159265*(fp::ringRo*fp::ringRo-fp::ringRi*fp::ringRi);
  std::printf("  atlas triangles %zu, diagram %.3f m2 (ring alone %.3f), cobalt %.3f m2, ivory front %.3f m2\n",atlasTris,whiteArea,ring,blueArea,ivoryArea);
  check(atlasTris==28,"fourteen textured slabs");
  check(gradBad==0,"panel colours leave the gradient");
  check(whiteArea>ring && whiteArea<ring+.25,"diagram area");
  check(blueArea>11 && blueArea<14.5,"cobalt field area");
  check(ivoryArea>8,"ivory frame front");
  // The panel is not a flat rectangle on posts: lobed arch, recessed field, proud lip, open shadow gap.
  check(fp::openTop(0)>fp::shoulder+.85f && fp::openTop(.9f)<fp::openTop(.3f) && fp::openTop(1.3f)<fp::openTop(.9f),"lobed arch");
}

void artwork(const Placement& p,const Faces& world,const SD& f) {
  // Driver in the right lane 30 m back, eye 1.6 m.
  Vec3 eye=p.p-f.t*30+rightOf(f.t)*(1.7f-f.d); eye.y=1.6f;
  Vec3 fx=right(p.yaw), fz=-forward(p.yaw);
  auto local=[&](float x,float y,float z) { return p.p+fx*x+up*y+fz*z; };
  struct Probe { float x,y,z; const char* what; };
  const AtlasLine* en2=nullptr; for (const auto& l:kAtlasLines) if (std::string_view(l.name)=="fasht_en2") en2=&l;
  for (Probe q:{Probe{1.25f,3.30f,fp::zP,"cobalt field"},Probe{fp::ringX+fp::ringRo-.03f,fp::ringY,fp::zP+.006f,"diagram ring"},
                Probe{en2->left+.4f,en2->y0,fp::zP+.006f,"FLORESTA GARDENS line"},Probe{-2.0f,3.0f,fp::zF,"ivory jamb"},
                Probe{0,5.6f,fp::zF,"ivory header"},Probe{-fp::postX,.3f,fp::plinthHZ,"left plinth"},Probe{fp::postX,.3f,fp::plinthHZ,"right plinth"}}) {
    Vec3 target=local(q.x,q.y,q.z);
    Hit h=cast(world,eye,unit(target-eye));
    bool ok=std::abs(h.distance-length(target-eye))<.06f;
    std::printf("  driver ray to %s: mat %u u %.3f colour %.2f %.2f %.2f at %.2f of %.2f m\n",q.what,h.mat,h.u,h.colour.x,h.colour.y,h.colour.z,h.distance,length(target-eye));
    check(ok,"driver cannot see the face");
    std::string_view w=q.what;
    if (w=="cobalt field") check(h.mat==Sign && h.colour.z>h.colour.x*3 && h.u<1,"cobalt colour");
    if (w=="diagram ring") check(h.mat==Sign && h.colour.x>.8f && h.u<1,"white diagram");
    if (w=="FLORESTA GARDENS line") check(h.mat==Sign && h.u>=2,"legend not textured");
    if (w=="ivory jamb" || w=="ivory header" || w.ends_with("plinth")) check(h.mat==Stucco && h.colour.x>h.colour.z*1.15f,"ivory stucco");
  }
  // Shadow gap: a level ray 0.3 m above grade passes under the panel between the posts.
  Faces sign; for (const auto& t:world) if (t.mat==Sign || t.mat==Stucco || t.mat==Paint) sign.push_back(t);
  for (float x:{-1.2f,0.f,1.2f}) {
    Vec3 a=local(x,.30f,1.5f), b=local(x,.30f,-1.5f);
    Hit h=cast(sign,a,unit(b-a));
    check(h.distance>3.f,"no shadow gap under the panel");
  }
}
} // namespace

int main(int argc,char** argv) {
  std::setvbuf(stdout,nullptr,_IONBF,0);
  auto map=loadMap("assets/pearl.map");
  check(fp::registered(map),"no map match");
  atlas(argc>1 ? argv[1] : nullptr);
  Mesh m=makeTemplate(fp::key);
  templates(m);
  Scene scene;
  auto plan=planSigns(map);
  buildSignsStats(scene,map);
  check(scene.objects.size()==plan.size() && ours(plan)==1,"plan to scene");
  size_t at=0; while (!fp::owns(plan[at].key)) ++at;
  const Placement& p=plan[at];
  const auto& o=scene.objects[at];
  SD f=station(map,o.p);
  std::printf("fasht_panel at (%.3f, %.4f, %.3f) yaw %.2f deg; Pearl Boulevard s %.2f d %.2f; road heading %.2f deg\n",
      o.p.x,o.p.y,o.p.z,o.yaw*57.29578f,f.s,f.d,std::atan2(f.t.x,-f.t.z)*57.29578f);
  check(p.way==fp::road && !p.node && length(p.p-o.p)==0 && p.yaw==o.yaw && o.nearD==0 && o.farD>=600,"instance");
  check(flat(o.p,{1137.6015f,0,6.0885f})<.002f && std::abs(f.s-2717.58f)<.2f && std::abs(f.d-12.29f)<.05f,"seat from the triangulation");
  check(std::abs(dot(right(o.yaw),fp::across())-1)<1e-5f,"panel axis from the triangulated bases");
  check(dot(forward(o.yaw),f.t)>.98f && dot(-forward(o.yaw),f.t)<-.98f,"face does not look at the approaching driver");
  // Walk and cycle lanes at d 4.5..8.5 and 15.3..18.1 stay clear.
  float dlo=1e9f,dhi=-1e9f;
  for (Vec3 c:fp::footprint(o.p,o.yaw)) { SD q=station(map,c); dlo=std::min(dlo,q.d); dhi=std::max(dhi,q.d); }
  std::printf("  footprint d %.2f..%.2f\n",dlo,dhi);
  check(dlo>8.5f+.3f && dhi<15.3f-.3f,"footprint reaches the walk or cycle lane");

  // Grade: both posts seated, the panel over grass with its shadow gap.
  TerrainField field(map);
  RoadFootprint rf(map);
  Vec3 fx=right(o.yaw), fz=-forward(o.yaw);
  {
    Ground mid=field.kind(o.p.x,o.p.z);
    check(mid==Ground::Grass && std::abs(field.height(o.p.x,o.p.z)-o.p.y)<.003f,"seat not on the verge grass grade");
  }
  for (float s:{-1.f,1.f}) {
    float lo=1e9f,hi=-1e9f;
    int edging=0;
    for (int i=0;i<=6;++i) for (int k=0;k<=6;++k) {
      Vec3 q=o.p+fx*(s*fp::postX+(i/3.f-1)*fp::plinthHX)+fz*((k/3.f-1)*fp::plinthHZ);
      Ground g=field.kind(q.x,q.z);
      check(g==Ground::Grass || g==Ground::Land || g==Ground::Paved,"post not on verge ground");
      check(!rf.onCarriageway(q.x,q.z) && !rf.inTrench(q.x,q.z),"post in the carriageway");
      float y=field.height(q.x,q.z);
      // One corner of the right plinth stands on the edging of the footpath beside it. The grade is that of the verge.
      if (g==Ground::Paved) { ++edging; check(y<=-.0119f,"post on paving above the path edging"); continue; }
      lo=std::min(lo,y); hi=std::max(hi,y);
    }
    check(edging<=(s<0?0:5),"post stands on the footpath");
    std::printf("  %s post: grade %.3f..%.3f, plinth %.3f..%.3f\n",s<0?"left":"right",lo,hi,o.p.y+fp::footY,o.p.y+fp::capTop);
    check(o.p.y+fp::footY<lo-.02f && hi<o.p.y+fp::capTop-fp::capH-.2f,"post floats or is buried");
    check(std::abs(hi-o.p.y)<.003f,"post does not touch the grade");
  }
  Scene garden,roads,terrain;
  buildLandscape(garden,map);
  buildRoads(roads,map);
  buildTerrain(terrain,map);
  for (float s:{-1.f,0.f,1.f}) {
    Faces ground; Vec3 c=o.p+fx*(s*fp::postX); collect(ground,roads,c,1.f); collect(ground,terrain,c,1.f);
    Hit h=cast(ground,c+up*3,-up);
    float gy=c.y+3-h.distance;
    std::printf("  rendered ground material %u at %.4f under x %.2f\n",h.mat,gy,s*fp::postX);
    check((h.mat==Grass || h.mat==Sand || h.mat==Stucco || h.mat==Concrete) && gy>o.p.y+fp::footY+.02f && gy<o.p.y+.02f,"rendered ground under the sign");
  }
  // Clipping: no landscape or terrain geometry inside the sign's box above grade.
  Geo placed; placed.append(scene.meshes[o.mesh],o.p,o.yaw,o.scale,o.tint,o.pitch,o.roll);
  float x0=1e9f,x1=-1e9f,z0=1e9f,z1=-1e9f;
  for (const auto& v:placed.m.v) {
    check(!rf.onCarriageway(v.p.x,v.p.z,0) && !rf.inTrench(v.p.x,v.p.z),"vertex above traffic");
    Vec3 d=v.p-o.p; x0=std::min(x0,dot(d,fx)); x1=std::max(x1,dot(d,fx)); z0=std::min(z0,dot(d,fz)); z1=std::max(z1,dot(d,fz));
  }
  size_t clash=0; float nearest=100;
  for (const Scene* s:{&garden,&terrain,&roads}) {
    Faces near; collect(near,*s,o.p,4.f,fp::height+o.p.y);
    for (auto& tr:near) for (Vec3 v:{tr.a,tr.b,tr.c,(tr.a+tr.b+tr.c)/3}) {
      if (v.y<o.p.y+.03f || v.y>o.p.y+fp::height) continue;
      Vec3 d=v-o.p; float a=dot(d,fx),b=dot(d,fz);
      float gx=std::max({x0-.03f-a,a-x1-.03f,0.f}), gz=std::max({z0-.03f-b,b-z1-.03f,0.f});
      if (gx==0 && gz==0) ++clash;
      nearest=std::min(nearest,std::hypot(gx,gz));
    }
  }
  float signGap=100,solidGap=100;
  auto all=obstacles(plan);
  auto mine=obstacles({p});
  check(mine.size()==6,"six contacts");
  for (float s:{-1.f,1.f}) {
    Vec3 post=o.p+fx*(s*fp::postX); bool found=false;
    for (const auto& c:mine) found|=flat(c.p,post)<1e-3f && c.radius>=fp::plinthHZ && c.height==fp::height;
    check(found,"contact on each post");
  }
  for (const auto& q:all) if (!fp::owns(q.key)) for (const auto& c:mine) signGap=std::min(signGap,flat(c.p,q.p)-c.radius-q.radius);
  for (const auto& q:landscapeSolids()) for (const auto& c:mine) solidGap=std::min(solidGap,flat(c.p,q.p)-c.radius-q.radius);
  std::printf("Clearance: raised geometry in the box %zu, nearest %.3f m, other sign contacts %.2f m, landscape solids %.2f m\n",clash,nearest,signGap,solidGap);
  check(clash==0 && signGap>.5f && solidGap>.3f,"clipping or crowding");
  {
    Faces world; collect(world,scene,o.p,45.f); collect(world,garden,o.p,45.f); collect(world,terrain,o.p,45.f);
    artwork(p,world,f);
  }

  // Fail closed: any guard edit removes only this sign and leaks no coordinate.
  auto others=[](const std::vector<Placement>& v) { std::vector<Placement> r; for (auto& q:v) if (!fp::owns(q.key)) r.push_back(q); return r; };
  auto same=[](const std::vector<Placement>& a,const std::vector<Placement>& b) {
    if (a.size()!=b.size()) return false;
    for (size_t i=0;i<a.size();++i) if (a[i].key!=b[i].key || length(a[i].p-b[i].p)!=0 || a[i].yaw!=b[i].yaw || a[i].why!=b[i].why) return false;
    return true;
  };
  const auto base=others(plan);
  struct Case { const char* what; void (*edit)(MapData&); bool othersSame; };
  const Case cases[]={
    {"road node 1 moved 0.2 m",[](MapData& m){ way(m,fp::road).pts[1].x+=.2f; },false},
    {"road retagged tertiary",[](MapData& m){ way(m,fp::road).tags["highway"]="tertiary"; },false},
    {"road renamed",[](MapData& m){ way(m,fp::road).tags["name:en"]="Street 100"; },true},
    {"road missing",[](MapData& m){ way(m,fp::road).id=-1; },false},
    {"leg end node moved 0.2 m",[](MapData& m){ way(m,fp::leg).pts.back().z+=.2f; },false},
    {"leg missing",[](MapData& m){ way(m,fp::leg).id=-2; },false},
    {"ring not a roundabout",[](MapData& m){ way(m,fp::ring).tags.erase("junction"); },false},
    {"ring missing",[](MapData& m){ way(m,fp::ring).id=-3; },false},
    {"ring duplicated",[](MapData& m){ Way w=way(m,fp::ring); m.ways.push_back(w); },false},
  };
  for (const Case& c:cases) {
    MapData copy=map; c.edit(copy);
    auto alt=planSigns(copy);
    bool leak=false; for (auto& q:alt) leak|=flat(q.p,fp::seat())<1.f;
    std::printf("  %s: ours %zu, others %s\n",c.what,ours(alt),same(others(alt),base) ? "identical" : "changed");
    check(ours(alt)==0 && !leak,"does not fail closed");
    if (c.othersSame) check(same(others(alt),base),"other placements disturbed");
  }
  std::printf("FashtPanel OK (%d checks)\n",checks);
}
