// Geometric checks on the generated parts themselves. check-diners covers the
// map, real guest mix, reach, performance limits and exact dynamic/static swap.
#include "Quays.hpp"
#include <cstdio>
#include <map>
using namespace pearl;
using namespace pearl::quays::guests;
namespace cut = pearl::quays::guests::gd::tailoring;

static int failures, persona, posture, lod;
static void check(bool pass, const char* what) {
  if (!pass && ++failures <= 40)
    std::printf("FAIL persona %d pose %d q%d: %s\n",persona,posture,lod,what);
}

// Check directed edges after welding coincident vertices at colour/material
// seams. The handedness check also rejects a wholly inside-out shell.
static void closed(const Mesh& m) {
  std::map<std::array<float,3>,int> points;
  std::map<std::pair<int,int>,int> edges;
  for (size_t i=0; i<m.i.size(); i+=3) {
    int ids[3];
    for (int j=0; j<3; ++j) {
      Vec3 v = m.v[m.i[i+j]].p;
      ids[j] = points.emplace(std::array{v.x,v.y,v.z},int(points.size())).first->second;
    }
    for (int j=0; j<3; ++j) ++edges[{ids[j],ids[(j+1)%3]}];
  }
  for (auto [edge,n] : edges)
    check(n==1 && edges.contains({edge.second,edge.first}),"open or non-manifold edge");
  check(points.size()+m.i.size()/3==edges.size()/2+2,"expected a single closed shell");
  check(Geo::volume(m)>0,"inverted solid");
}

// Odd crossings of a skew ray. Test overlap of real triangle volumes, not
// proximity of the pivots or intersection of axis-aligned bounding boxes.
static bool inside(const Mesh& m, Vec3 p, size_t start=0) {
  constexpr Vec3 d{1,.1273f,.2419f};
  bool in = false;
  for (size_t j=start; j<m.i.size(); j+=3) {
    Vec3 a=m.v[m.i[j]].p, u=m.v[m.i[j+1]].p-a, v=m.v[m.i[j+2]].p-a;
    Vec3 h=cross(d,v), b=p-a, q=cross(b,u);
    float det=dot(h,u);
    if (std::fabs(det)<1e-10f) continue;
    float r=dot(h,b)/det, s=dot(d,q)/det;
    if (r>=0 && s>=0 && r+s<=1 && dot(v,q)/det>0) in=!in;
  }
  return in;
}
static Vec3 local(Vec3 p, Xf t) {
  geo_detail::Rot R(t.yaw,t.pitch,t.roll);
  p -= t.p;
  return {dot(p,R({1,0,0})),dot(p,R({0,1,0})),dot(p,R({0,0,1}))};
}

static void legs(const Persona& P) {
  auto D=gd::dress(P.dress);
  auto m=gd::lowerBody(P,posture,lod);
  auto err=Geo::validate(m);
  check(err.empty(),err.c_str());
  Vec3 lo,hi;
  Geo::bounds(m,lo,hi);
  check(lo.y>=-1e-5f && lo.y<.001f && hi.y<.695f && hi.y>.61f,"sole or tabletop height");
  check(lo.x>-.27f && hi.x<.20f && hi.z<.16f && lo.z>-.70f,"lower bounds");
  for (auto& v:m.v) {
    Vec3 a=v.p;
    check(a.z<-.22f || a.y>=kSeatTop-.0001f,"seat intersection");
    check(std::hypot(a.x,a.z+.60f)>.035f,"pedestal intersection");
    check(a.z<-.21f || a.y<.58f || a.y>.62f || std::fabs(a.x)<.19f,"armrest intersection");
  }
  size_t indices=0;
  for (int i=0;i<2;++i) {
    auto L=cut::leg(P.stature,posture,i);
    Geo cloth,shoe;
    if (D.robe) cut::robe(cloth,P,D,posture,lod);
    else cut::trousers(cloth,P,D,L,posture,i,lod);
    cut::shoe(shoe,P,D,L,posture,i,lod);
    closed(cloth.m); closed(shoe.m);
    indices+=shoe.m.i.size();
    if (!D.robe || !i) indices+=cloth.m.i.size();
    if (D.robe && !i) {
      float x=posture==1 ? -.10f : 0;
      check(inside(cloth.m,{0,.57f,-.13f}),"lap centre open");
      check(inside(cloth.m,{x,.36f,-.39f*P.stature}),"separated skirt");
    }
    Vec3 a,b;
    Geo::bounds(shoe.m,a,b);
    if (posture==1 && i) check(a.y>.08f && a.y<.18f,"crossed foot pitch");
    else {
      int contacts=0, tip=0;
      for (auto& v:shoe.m.v) {
        contacts+=v.p.y<.001f;
        tip+=v.p.z<a.z+.009f;
      }
      check(contacts>=4 && std::fabs(a.y)<1e-5f && b.z-a.z>.21f,"floating or short shoe");
      check(tip<=4 && b.x-a.x>.08f && b.x-a.x<.14f,"toe or shoe width");
    }
    int overlap=0;
    for (float x : {-.012f,0.f,.012f}) for (float y : {-.012f,0.f,.012f})
      for (float z : {-.040f,-.020f,0.f,.020f}) {
        Vec3 v=L.ankle+Vec3{x,y,z};
        overlap+=inside(shoe.m,v) && inside(cloth.m,v);
      }
    check(overlap>=2,"open ankle");
  }
  check(m.i.size()==indices,"unexpected overlapping leg geometry");
}

// Table and rattan chair envelopes in the chair frame (Quays.hpp).
static void furniture(const Mesh& m, Xf f) {
  geo_detail::Rot R(f.yaw,f.pitch,f.roll);
  for (const auto& vert:m.v) {
    Vec3 v=R(vert.p)+f.p;
    bool rail=std::fabs(v.x)>.19f && std::fabs(v.x)<.23f && std::fabs(v.z)<.21f && v.y>.58f && v.y<.62f;
    Vec3 seat=local(v,{{0,.71f,.215f},0,-.14f});
    bool back=std::fabs(seat.z)<.025f && std::fabs(seat.y)<.24f && std::fabs(seat.x)<.22f;
    bool over=std::hypot(v.x,v.z+.60f)<.382f || (v.z<-.26f && std::fabs(v.x)<.36f);
    check(!rail && !back,"chair intersection");
    check(!over || v.y>=kTableTop || v.y<=.695f,"sleeve intersects tabletop");
  }
}

static int poses;
static void upper(const Persona& P) {
  Mesh torso=gd::torso(P,lod), arm=gd::upperArm(P,lod);
  Geo fore;
  cut::foreSleeve(fore,P,1,lod);
  for (const Mesh* m : {&torso,&arm,&fore.m}) {
    auto err=Geo::validate(*m);
    check(err.empty(),err.c_str());
  }
  closed(arm); closed(fore.m);
  auto palm=gd::forearm(P,1,0,lod);
  Vec3 joint{0,-.007f,-gd::Lf(P)-.014f};
  check(inside(fore.m,joint) && inside(palm,joint,fore.m.i.size()),"cuff misses palm");
  for (posture=0;posture<int(postures().size());++posture)
    for (float turn : {-.173f,0.f,.173f}) for (float t : {0.f,1.f,2.f,2.25f,4.f,7.f,8.f,12.f,19.75f,21.25f,28.75f}) {
      if (lod && (turn!=0 || t!=0)) continue; // The far figure is baked once, facing straight ahead.
      Guest g;
      g.persona=persona; g.posture=posture; g.party=2; g.turn=turn;
      // Put the turned sitter close to the rattan back during the second cycle.
      if (t>=18.f && t<24.f) { g.hand=0; g.ph[3]=g.ph[5]=gd::PI*.5f; }
      PoseOut o=solve(g,t,lod ? 0.f : 1.f);
      ++poses;
      furniture(torso,o.torso);
      for (int i=0;i<2;++i) {
        furniture(arm,o.upper[i]); furniture(fore.m,o.fore[i]);
        Vec3 s=gd::shoulderL(P,i ? 1 : -1)+Vec3{i ? -.028f : .028f,-.010f,0};
        Vec3 w=gd::rot(s,o.torso.yaw,o.torso.pitch,o.torso.roll)+o.torso.p;
        check(inside(torso,s) && inside(arm,local(w,o.upper[i])),"open shoulder");
        for (Vec3 shift : {Vec3{.016f,0,0},Vec3{0,.016f,0},Vec3{0,0,-.016f}}) {
          Vec3 e=o.elbow[i]+shift;
          check(inside(arm,local(e,o.upper[i])) && inside(fore.m,local(e,o.fore[i])),"open elbow");
        }
      }
    }
}

int main() {
  for (lod=0;lod<2;++lod) for (persona=0;persona<int(personas().size());++persona) {
    auto& P=personas()[persona];
    for (posture=0;posture<3;++posture) legs(P);
    upper(P);
  }
  std::printf("check-guesttailoring: %d moving/rest poses, %d failures\n",poses,failures);
  return failures!=0;
}
