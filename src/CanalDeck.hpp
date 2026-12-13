#pragma once
// Contact uses the original road stations, independent of the smoothed
// lanes used for steering and traffic. See docs/CanalDeck.md.
#include "MotionRoad.hpp"

namespace pearl::canaldeck {
inline bool crossing(const Way& w) {
  return isQanatCrest(w) || (w.id == 256498983 && isBridge(w));
}
inline bool driveway(const Way& w) {
  return w.id == 1301449579 || w.id == 1301449674;
}
inline int panels(float length) {
  return std::max(1, int(std::ceil(length / 3.f)));
}

// Each span covers one straight map segment. A height query interpolates
// the same pair of transverse rows as the detailed road ribbon.
struct Span {
  Vec3 a, b, along;
  float len, half;
  std::vector<float> y;
  Vec3 first, last;
  float pitch() const { return len/float(y.size()-1); }
  bool sample(Vec3 p, float& height) const {
    Vec3 d = p-a;
    float s = dot(d,along);
    if (std::abs(d.x*along.z-d.z*along.x) > half) return false;
    // At a bend the two ribbons meet on a shared transverse line. Use
    // signed distances to that line to avoid a wedge of missing contacts.
    float lo = dot(d,first), hi = dot(b-p,last);
    if (lo < 0 || hi < 0) return false;
    float step=pitch(), row=s/step;
    if (y.size()==2) row=lo/(lo+hi);
    else if (s<step) row=lo/(lo+step-s);
    else if (s>len-step) row=float(y.size()-1)-hi/(hi+step-(len-s));
    int k = std::min(int(row), int(y.size())-2);
    height = std::lerp(y[k], y[k+1], row-k);
    return true;
  }
};
struct Surface {
  std::vector<Span> spans;
  void add(const Way& w) {
    if (!crossing(w)) return;
    float s = 0, total = wayLength(w);
    for (size_t i=1; i<w.pts.size(); ++i) {
      Vec3 a=w.pts[i-1], b=w.pts[i];
      a.y=b.y=0;
      float len=std::hypot(b.x-a.x,b.z-a.z);
      if (len<1.e-4f) continue;
      Vec3 t=(b-a)/len;
      Span span{a,b,t,len,roadHalfWidth(w),{},t,t};
      int n=panels(len);
      for (int j=0; j<=n; ++j) span.y.push_back(wayHeight(w,s+len*(float(j)/n),total));
      if (std::any_of(span.y.begin(),span.y.end(),[](float h){ return h!=0; })) {
        for (Span& prev:spans) {
          if (length(prev.b-a)<.001f) prev.last=span.first=unit(prev.along*prev.pitch()+t*span.pitch());
          if (length(prev.a-b)<.001f) prev.first=span.last=unit(prev.along*prev.pitch()+t*span.pitch());
        }
        spans.push_back(std::move(span));
      }
      s+=len;
    }
  }
  float height(Vec3 p, float fallback) const {
    float h;
    for (const Span& span:spans) if (span.sample(p,h)) return h;
    return fallback;
  }
};
}
