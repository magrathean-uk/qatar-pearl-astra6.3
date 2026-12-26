#!/bin/bash
# Portable gates for the lagoon plumes (docs/LagoonSpray.md): scene registration
# on the real map's terrain, synthetic rejections and the per-frame view gate.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d "${TMPDIR:-/tmp}/pearl-lagoonspray.XXXXXX")"
trap 'rm -rf "$out"' EXIT
cat > "$out/test.cpp" <<'EOF'
#include "LagoonSpray.hpp"
#include "World.hpp"
#include <cmath>
#include <cstdio>
using namespace pearl;
namespace ls=pearl::lagoonSpray;
static int bad=0;
static void check(bool ok,const char* why){ if(!ok){ std::fprintf(stderr,"lagoonspray: %s\n",why); ++bad; } }
static Mesh quad(float x0,float z0,float x1,float z1,float y,uint32_t mat=Water){
  Mesh m; for (auto [x,z]:{std::pair{x0,z0},{x1,z0},{x1,z1},{x0,z1}}) m.v.push_back({{x,y,z},{0,1,0},0,0,{.3f,.7f,.7f},mat});
  m.i={0,2,1,0,3,2}; return m;
}
int main(int,char** argv){
  Scene real; buildTerrain(real,loadMap(argv[1]));
  check(ls::registered(real),"real terrain lagoon not registered");
  Scene moved=real; for (auto& o:moved.objects) o.p.z+=9.f; check(!ls::registered(moved),"displaced scene registered");
  Scene low=real; for (auto& o:low.objects) o.p.y-=1.18f; check(!ls::registered(low),"sea-level copy registered");
  Scene tilt=real; for (auto& o:tilt.objects) o.pitch=.01f; check(!ls::registered(tilt),"pitched scene registered");
  check(!ls::registered(Scene{}),"empty scene registered");
  Scene slab; slab.objects.push_back({slab.add(quad(-1400,-400,-1000,0,ls::level))});
  check(!ls::registered(slab),"synthetic slab over the shore registered");
  Scene paint; paint.objects.push_back({paint.add(quad(-1400,-400,-1000,0,ls::level,Paint))});
  check(!ls::registered(paint),"non-water slab registered");
  Scene spun=real; for (auto& o:spun.objects) if (o.p.x==0 && o.p.z==0 && o.yaw==0) o.yaw=6.2831853f;
  check(ls::registered(spun),"full-turn yaw changed registration");
  const Vec3 r{1,0,0},u{0,1,0},f{0,0,-1};
  Vec3 near{ls::sites[1][0],1.6f,ls::sites[1][1]+60};
  check(ls::inView(near,r,u,f,.89f,.5f),"facing plume at 60 m culled");
  check(!ls::inView(near,r*-1.f,u,f*-1.f,.89f,.5f),"reverse view kept");
  check(!ls::inView({near.x,1.6f,near.z+300},r,u,f,.89f,.5f),"360 m view kept");
  check(!ls::inView({NAN,1.6f,near.z},r,u,f,.89f,.5f),"non-finite eye kept");
  check(!ls::inView(near,r,u,f,NAN,.5f),"non-finite tangent kept");
  std::printf("lagoonspray: %s (%zu objects)\n",bad?"FAIL":"ok",real.objects.size());
  return bad?1:0;
}
EOF
"${CXX:-c++}" -std=c++26 -O2 -Wall -Wextra -Werror -Isrc "$out/test.cpp" src/Terrain.cpp src/Roads.cpp src/Map.cpp -o "$out/test"
"$out/test" assets/pearl.map
