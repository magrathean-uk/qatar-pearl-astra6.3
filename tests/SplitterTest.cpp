// Independent checks of the actual Gewan fork triangles and the driven road.
#include "Map.hpp"
#include "Motion.hpp"
#include "Roads.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace pearl;
namespace {
int failures = 0;
void check(bool ok, const char* why) {
  if (!ok) { ++failures; std::printf("FAIL %s\n",why); }
}
const Way& way(const MapData& map, int64_t id) {
  for (const auto& w : map.ways) if (w.id == id) return w;
  std::exit(2);
}
struct Face {
  Vec3 a, u, v;
  uint32_t mat;
  float det;
  float height(Vec3 p, float margin = -.0001f) const {
    if (std::abs(det) < 1e-6f) return NAN;
    Vec3 d = p-a;
    float b = (d.x*v.z - d.z*v.x)/det, c = (u.x*d.z - u.z*d.x)/det;
    return std::min({b,c,1-b-c}) >= margin ? a.y+b*u.y+c*v.y : NAN;
  }
  bool between(Vec3 eye, Vec3 target) const {
    Vec3 ray = target-eye, h = cross(ray,v), d = eye-a, q = cross(d,u);
    float denom = dot(u,h);
    if (std::abs(denom) < 1e-6f) return false;
    float b = dot(d,h)/denom, c = dot(ray,q)/denom, t = dot(v,q)/denom;
    return b >= 0 && c >= 0 && b+c <= 1 && t > 0 && t < 1;
  }
};
struct Surface {
  std::vector<Face> faces;
  explicit Surface(const Scene& scene) {
    for (const auto& o : scene.objects) {
      if (o.nearD > 0 || o.farD < 1000) continue; // structural mesh, excluding repairs and paint
      const Mesh& m = scene.meshes[o.mesh];
      for (size_t i = 0; i < m.i.size(); i += 3) {
        const auto& v0 = m.v[m.i[i]];
        Vec3 a = o.p+v0.p;
        if (a.x < -2090 || a.x > -1880 || a.z < -315 || a.z > -200) continue;
        Vec3 u = m.v[m.i[i+1]].p-v0.p, v = m.v[m.i[i+2]].p-v0.p;
        faces.push_back({a,u,v,v0.mat,u.x*v.z-u.z*v.x});
      }
    }
  }
  float top(Vec3 p, Material mat) const {
    float h = -100;
    for (const auto& f : faces) if (f.mat == mat) h = std::max(h,f.height(p));
    return h;
  }
  bool singleRoad(Vec3 p) const {
    int count = 0;
    for (const auto& f : faces) {
      float y = f.height(p,.0001f);
      if (!std::isfinite(y)) continue;
      if (f.mat == Asphalt) ++count;
      else if (y > p.y+.04f) return false;
    }
    return count <= 1 && std::abs(top(p,Asphalt)-p.y) < .03f;
  }
};
}

int main() {
  MapData map = loadMap("assets/pearl.map");
  const Way& street = way(map,abraj::safliya);
  const Way& entry = way(map,kGewanEntry);
  const Way& deck = way(map,kGewanDeck);
  const Vec3 blue{-1995.72f,0,-269.75f}, speed{-1993.09f,0,-260.98f};
  const Vec3 land{-1979.85f,0,-265.07f}, sea{-1982.08f,0,-256.82f};
  const Vec3 mid = (land+sea)*.5f, n = unit(sea-land), t{n.z,0,-n.x};
  check(length(entry.pts.front()-Vec3{-2038.92f,0,-287.77f}) < .01f &&
        std::any_of(street.pts.begin(),street.pts.end(),[&](Vec3 p){return length(p-entry.pts.front()) < .001f;}),
        "the earlier fork must share a through node");
  check(length(entry.pts.back()-deck.pts.front()) < .001f &&
        length(entry.pts.back()-Vec3{-1883.74f,0,-213.58f}) < .01f,"fixed deck join");
  float rail = 0;
  for (size_t i = 1; i < entry.pts.size(); ++i) {
    rail += length(entry.pts[i]-entry.pts[i-1]);
    if (length(entry.pts[i]-mid) < .01f) break;
  }
  float len = wayLength(entry);
  auto deckY = [&](float s) { return wayHeight(entry,rail+s,len); };
  check(std::abs(rail-64.34f) < .01f && std::abs(deckY(0)-.93f) < .01f, "rail section station and road level");
  Scene scene;
  buildRoads(scene,map);
  Surface surface(scene);
  RoadFootprint footprint(map);
  for (Vec3 p : {blue,speed}) {
    float h = surface.top(p,Pavers);
    std::printf("post %.2f %.2f paving %.3f\n",p.x,p.z,h);
    float base = deckY(dot(p-mid,t));
    check(h > base+.08f && h < base+.20f &&
          !footprint.onCarriageway(p.x,p.z,base), "post must stand on raised paving outside traffic");
  }
  for (Vec3 p : {land,sea}) {
    float h = surface.top(p+t*.20f,Stucco)-deckY(.2f);
    check(h > .80f && h < 1.25f, "both cream walls start at the reflector section");
  }
  int taperErrors = 0;
  for (float s = -15.8f; s < 0; s += .2f) {
    Vec3 edge = mid+t*s+n*(-2.65f+1.20f*s/15.8f);
    float a = surface.top(edge+n*.075f,Asphalt), b = surface.top(edge-n*.30f,Pavers);
    if (std::abs(a-deckY(s)) > .015f || b < a+.09f || b > a+.16f) ++taperErrors;
  }
  check(!taperErrors,"one continuous 15.8 m taper with a raised landward kerb");
  int bad = 0, samples = 0;
  for (float s = -17; s <= 3; s += .25f) {
    Vec3 p = mid + t*s;
    check(std::abs(abraj::lineAt(entry,p.x,0).z-p.z) < .08f, "lane parallel through the measured opening");
    for (float d : {-2.42f,-1.48f,0.f,1.48f,2.42f}) {
      Vec3 q = p+n*d; q.y = deckY(s);
      if (!surface.singleRoad(q) || !footprint.onCarriageway(q.x,q.z,q.y)) ++bad;
      ++samples;
    }
  }
  for (float x = -2045; x < -1940; x += .31f) {
    for (float d : {-.9f,1.65f,3.92f}) {
      auto p = abraj::lineAt(street,x,d);
      if (!surface.singleRoad(p)) ++bad;
      ++samples;
    }
  }
  // Sweep the entire approach from the inside of the flare to the new
  // centreline. Neither the old stub nor a second sheet may survive here.
  for (float x = -2038; x < -1999; x += .33f) {
    Vec3 a = abraj::lineAt(street,x,3.9f), b = abraj::lineAt(entry,x,0);
    for (float z = a.z; z < b.z+1.45f; z += .27f) {
      Vec3 p{x,abraj::bed(x),z};
      if (!surface.singleRoad(p) || !footprint.onCarriageway(x,z,p.y)) ++bad;
      ++samples;
    }
  }
  int yellow = 0, stray = 0;
  for (const auto& o : scene.objects) for (const auto& v : scene.meshes[o.mesh].v) {
    if (v.mat != RoadMark || v.c.z > .3f) continue;
    Vec3 p = o.p+v.p;
    if (p.x < -2045 || p.x > -1888 || p.z < -300 || p.z > -204) continue;
    ++yellow;
    float lift = p.y-surface.top(p,Asphalt);
    if (lift < .004f || lift > .025f || p.z < abraj::lineAt(street,p.x,4.f).z || dot(p-mid,t) < -16.5f) ++stray;
  }
  std::printf("yellow paint %d vertices, %d stray or off the bed\n",yellow,stray);
  check(yellow > 50 && !stray,"paint must lie on the exit only");
  std::printf("splitter road %d samples, %d gaps, overlaps or intrusions\n",samples,bad);
  check(!bad,"continuous separated carriageways");
  // At 3196 the driver has passed the island post. The wall screens the
  // climbing asphalt, while the through carriageway stays in plain sight.
  Vec3 eye{-1991.90f,1.47f,-275.50f};
  auto screened = [&](Vec3 p) {
    p.y = surface.top(p,Asphalt)+.03f;
    return std::any_of(surface.faces.begin(),surface.faces.end(),[&](const Face& f) {
      return f.mat == Stucco && f.between(eye,p);
    });
  };
  for (float x : {-1965.f,-1955.f,-1945.f,-1935.f,-1925.f,-1915.f,-1905.f}) {
    check(screened(abraj::lineAt(entry,x,0)), "ramp seen through the landward wall");
    check(!screened(abraj::lineAt(street,x,1.65f)), "wall across through road");
  }
  TerrainField terrain(map);
  for (Vec3 p : {entry.pts.front(), way(map,kGewanExit).pts.back()})
    for (float x : {-1.f,0.f,1.f}) for (float z : {-1.f,0.f,1.f})
      check(!terrain.water(p.x+x,p.z+z),"wet ramp landing");
  Motion m;
  m.setTrafficDensity(0);
  m.init(map);
  float arc = 0, maxGap = 0;
  int wet = 0, off = 0;
  for (size_t i = 1; i < entry.pts.size(); ++i) {
    Vec3 a = entry.pts[i-1], d = entry.pts[i]-a;
    Vec3 f = unit(d), r{-f.z,0,f.x};
    for (float s = .1f; s < length(d); s += .4f) {
      for (float lateral : {-1.4f,0.f,1.4f}) {
        Vec3 p = a+f*s+r*lateral;
        p.y = wayHeight(entry,arc+s,len);
        wet += terrain.water(p.x,p.z);
        off += !m.onRoad(p);
        maxGap = std::max(maxGap,std::abs(m.groundHeight(p,p.y)-p.y));
      }
    }
    arc += length(d);
  }
  std::printf("entry %.2f m, %d wet, %d off road, ground error %.4f m\n",arc,wet,off,maxGap);
  check(!wet && !off && maxGap < .03f,"entry grade and grip across the lane");
  // Start on the separated trajectory. AbrajTest drives the steering
  // manoeuvre from the through road. Continue here across both abutments
  // and all the way down through the far landing.
  Vec3 start = abraj::lineAt(entry,-2010,0);
  Vec3 d = abraj::lineAt(entry,-2009,0)-start;
  m.reset(start,std::atan2(d.x,-d.z));
  float jump = 0, peak = 0;
  int corners = 0, blocked = 0;
  auto body = [&](Pose pose, CarDims dims) {
    if (pose.p.x < -2007 || pose.p.x > -1940 || pose.p.z < abraj::lineAt(street,pose.p.x,-2.5f).z ||
        pose.p.z > abraj::lineAt(entry,pose.p.x,5.f).z) return;
    for (float f : {-.5f,.5f}) for (float r : {-.5f,.5f}) {
      Vec3 p = pose.p+forward(pose.yaw)*(f*dims.length)+right(pose.yaw)*(r*dims.width);
      ++corners;
      float h = surface.top(p,Asphalt);
      if (h < 0 || surface.top(p,Pavers) > h || surface.top(p,Stone) > h || surface.top(p,Stucco) > h)
        ++blocked;
    }
  };
  off = 0;
  for (int i = 0; i < 120*100 && m.player().p.z > -492; ++i) {
    float y = m.player().p.y;
    m.step(1.f/120,m.autopilot());
    auto p = m.player().p;
    if (i%12 == 0) body(m.player(),{4.95f,1.98f});
    off += !m.onRoad(p);
    peak = std::max(peak,p.y);
    jump = std::max(jump,std::abs(p.y-y));
  }
  auto end = m.player().p;
  std::printf("far landing %.2f %.2f %.2f, peak %.3f, step %.4f, %d hits, %d off road\n",
              end.x,end.y,end.z,peak,jump,m.telemetry().hits,off);
  check(end.z <= -492 && std::abs(end.y) < .03f && peak > 8.9f && peak < 9.f &&
        jump < .03f && !m.telemetry().hits && !off,"both landings by car");
  int rampCorners = corners;
  m.setTrafficDensity(1);
  auto through = m.spawnNear({-2110,0,-310},106.f*3.14159265f/180);
  m.reset(through.p,through.yaw);
  for (int i = 0; i < 120*40 && m.player().p.x < -1935; ++i) {
    m.step(1.f/120,m.autopilot());
    if (i%12) continue;
    body(m.player(),{4.95f,1.98f});
    for (const auto& car : m.traffic()) body(car.pose,carDims(car.style));
  }
  std::printf("vehicle corners %d on the ramp drive, %d on the through drive with traffic, %d blocked\n",
              rampCorners,corners-rampCorners,blocked);
  check(rampCorners > 100 && corners-rampCorners > 100 && !blocked,"vehicle body crossed an island or a wall");
  std::printf("Gewan splitter %d failures\n",failures);
  return failures ? 1 : 0;
}
