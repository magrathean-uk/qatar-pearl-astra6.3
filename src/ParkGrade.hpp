#pragma once
// Street 201, either side of the garden driveway. Metres along the drive (u)
// and towards the crest (s), relative to its shared node with the walk.
#include "Street201Verge.hpp"
#include "MotionRoad.hpp"

namespace pearl::verge201 {
constexpr int64_t kDrive = 771916795, kThroat = 1301449579;
struct Grade {
  static constexpr float lawn = -.055f, stone = -.018f;
  static constexpr float start = -31, south = -5.5f, north = 5, end = 26, back = 14;
  static constexpr float westS = -1.8f, westN = .5f;
  bool ok = false;
  Vec3 centre{}, east{}, upStreet{}, before{}, beacon{}, bend{}, landing{};
  float roadY = 0;
  explicit Grade(const MapData& map) {
    const Way *walk = nullptr, *drive = nullptr, *garden = nullptr, *street = nullptr, *link = nullptr, *throat = nullptr;
    for (const auto& w : map.ways) {
      if (w.id == kDrive) drive = &w;
      if (w.id == kWalk) walk = &w;
      if (w.id == kPark) garden = &w;
      if (w.id == kRoad) street = &w;
      if (w.id == kCross) link = &w;
      if (w.id == kThroat) throat = &w;
    }
    if (!walk || !drive || !street || !garden || !link || walk->pts.size() < 5 || drive->pts.size() != 3 ||
        !throat || throat->pts.size()!=2 || street->pts.size()<5 || link->pts.size()!=2 ||
        !garden->closed || garden->pts.size()<3 || garden->get("leisure")!="garden" ||
        street->get("pearl")!="road" || drive->get("service")!="driveway" || walk->get("pearl")!="path" ||
        link->get("pearl")!="path" || throat->get("pearl")!="road" || drive->get("pearl")!="road" ||
        length(street->pts[2]-throat->pts.front())>.01f || length(throat->pts.back()-drive->pts[0])>.01f ||
        length(street->pts[3]-link->pts[0])>.01f || std::abs(roadHalfWidth(*drive)-2.9f)>.01f) return;
    centre = drive->pts[1];
    auto i = walk->pts.end() - 3;
    before = i[-2]; beacon = i[-1]; bend = i[1]; landing = i[2];
    if (length(centre - Vec3{-360.32f,0,-812.09f}) > .1f || length(*i-centre) > .01f ||
        length(beacon-link->pts.back()) > .01f || !inside(garden->pts,centre.x,centre.z)) return;
    east = unit(drive->pts[2]-centre);
    upStreet = {east.z,0,-east.x};
    roadY = wayHeight(*drive, length(centre-drive->pts[0]), wayLength(*drive));
    ok = std::abs(s(beacon)+24.43f)<.1f && std::abs(s(before)+43.93f)<.1f && std::abs(s(bend)-6.52f)<.1f &&
         std::abs(u(bend)+1.96f)<.1f && std::abs(u(drive->pts[2])-16.56f)<.1f &&
         std::abs(u(landing)+6.24f) < .1f && std::abs(s(landing)-9.90f) < .1f;
  }
  float u(Vec3 p) const { return dot(p-centre,east); }
  float s(Vec3 p) const { return dot(p-centre,upStreet); }
  Vec3 point(float x,float station,float y = 0) const {
    Vec3 p = centre + east*x + upStreet*station;
    p.y = y;
    return p;
  }
  static float smooth(float t) {
    t = std::clamp(t,0.f,1.f);
    return t*t*(3-2*t);
  }
  // Both layers use the same world-space UVs and colour across the joins.
  static Color tint(Vec3 p, Material mat) {
    float mottling=std::sin(.57f*p.x+.23f*p.z)*std::cos(.42f*p.z-.19f*p.x);
    return mat==Grass ? kLawn*(.99f+.05f*mottling) : kDust*(.98f+.02f*mottling);
  }
  // Centre and borders intersect a transverse section. Mitre the two changes
  // of bearing, so the path is 2 m wide perpendicular to each mapped segment.
  float walk(float station, float side=0) const {
    auto slope = [&](Vec3 a, Vec3 b) { return (u(b)-u(a))/(s(b)-s(a)); };
    bool first = station < 0;
    Vec3 joint = first ? beacon : bend;
    float a = first ? slope(before,beacon) : slope(centre,bend);
    float b = first ? slope(beacon,centre) : slope(bend,landing);
    float left = u(joint) + a*(station-s(joint)) + side*std::hypot(1.f,a);
    float right = u(joint) + b*(station-s(joint)) + side*std::hypot(1.f,b);
    return first ? std::max(left,right) : std::min(left,right);
  }
  float mitre(float side) const {
    float a=u(bend)/s(bend), b=(u(landing)-u(bend))/(s(landing)-s(bend));
    return s(bend)+side*(std::hypot(1.f,b)-std::hypot(1.f,a))/(a-b);
  }
  // Camber eases in over the last few metres. At the carriageway the walk
  // inherits the fall of the driveway, then turns up to the crest footway.
  float pathY(float x,float station) const {
    float drive = roadY - .05f*x;
    if (station <= 0) return stone + (drive-stone)*smooth((station+21.f)/18.f);
    float t = std::clamp((station-3.1f)/5.6f,0.f,1.f);
    return drive + (1.54f-drive)*t;
  }
  // The garden returns to the original lawn before the compound boundary.
  // Keep the deep side of the bank well clear of the quay and bridge.
  float ground(float x, float station) const {
    float fall = 1-smooth((x-1.5f)/12.5f);
    float y;
    if (station < 0) {
      float edge = walk(station,1), inner = walk(station,-1);
      float rise = smooth((station+21.f)/18.f);
      float blend = smooth((x-edge)/std::max(1.f,back-edge));
      y = pathY(std::clamp(x,inner,edge),station);
      float turf = smooth((std::abs(station-s(beacon))-kCrossHalf)/.8f);
      y += (lawn-stone)*(1-rise)*smooth(std::max(x-edge,(inner-x)*turf)/.55f);
      y += (lawn-y)*blend;
      // The nearest fan palm stands on the shoulder of the old verge.
      y += .17f*smooth((station-start)/1.7f)*(1-smooth((station+29)/3.f))*smooth((inner-x)/2.8f);
    } else {
      float h = .88f + .55f*smooth((station-4.5f)/6.f);
      y = lawn+(h-lawn)*fall*(1-smooth((station-14.f)/12.f));
    }
    // Along the drive the earth follows its sloping kerb, fading to turf at
    // the gate. The path through the two dropped sections stays flush.
    float f = smooth((7.5f-std::abs(station))/3.5f) * smooth((x-walk(station,1))/2.f);
    float drive = (roadY+.124f-.05f*x)*(1-smooth((x-10.f)/5.f));
    y+=(std::max(lawn,drive)-y)*f*(1-smooth((x-11.f)/3.f));
    // Shallow level shelf for the bench on the falling side of the walk.
    float seat=smooth((3.f-std::abs(x-5.6f))/1.5f)*smooth((2.7f-std::abs(station+7.7f))/1.4f);
    return y+(.38f-y)*seat;
  }
  // Rows across the lawn. Roads shares the first column and the two rows
  // nearest the driveway. The stone and sand are faces of this same mesh.
  std::vector<float> stations(bool farSide) const {
    std::vector<float> v;
    if (farSide) {
      for (float t=north; t<=end; t+=1) v.push_back(t);
    } else {
      float c = s(beacon);
      v = {start,-29,-27,c-1.55f,c-kCrossHalf,c-.1f,c+.1f,c+kCrossHalf,c+1.55f,-22};
      for (float t=-21; t<south; t+=1) v.push_back(t);
      v.push_back(south);
    }
    return v;
  }
  std::vector<Vec3> row(float t) const {
    std::vector<Vec3> r;
    auto add = [&](float x) { r.push_back(point(x,t,ground(x,t))); };
    if (t<0) {
      add(westS); add(walk(t,-1)-.55f); add(walk(t,-1)); add(walk(t,1)); add(walk(t,1)+.55f);
    } else {
      add(westN); add(1.5f); add(2.5f); add(3.5f);
    }
    for (float x=5; x<=back; x+=1) add(x);
    return r;
  }
  bool garden(Vec3 p) const {
    if (!ok || u(p)>back) return false;
    float t=s(p);
    return (u(p)>=westS && t>=start && t<=south) || (u(p)>=westN && t>=north && t<=end);
  }
  // Sample the same diagonal as Geo::quad4, including the fan-palm shoulder.
  float surface(Vec3 p) const {
    auto ts=stations(s(p)>0);
    size_t i=1;
    while (i+1<ts.size() && ts[i]<s(p)) ++i;
    auto a=row(ts[i-1]), b=row(ts[i]);
    for (size_t j=1; j<a.size(); ++j) {
      for (Vec3 m : {a[j],b[j-1]}) {
        Vec3 d=m-a[j-1], e=b[j]-a[j-1], r=p-a[j-1];
        float det=cross(d,e).y;
        float f=cross(r,e).y/det, h=cross(d,r).y/det;
        if (f>=-.0002f && h>=-.0002f && f+h<=1.0002f) return a[j-1].y+f*d.y+h*e.y;
      }
    }
    return ground(u(p),s(p));
  }
  // Use on the resampled StreetLife route, after interpolation in plan.
  Vec3 walkPoint(Vec3 p) const {
    if (ok && s(p)>=start && s(p)<=s(landing) && std::abs(u(p)-walk(s(p)))<=kWalkHalf) {
      p.y = garden(p) ? surface(p) : pathY(u(p),s(p));
      if (s(p)>8.7f) p.y+=.03f*(s(p)-8.7f);
    }
    return p;
  }
};
}  // namespace pearl::verge201
