#pragma once
// Rendered kerb faces of Hayr Umm Al Shawaheen. The routing ways follow
// the driven line, which is off centre on both sides of the plaza.
#include "MarsaGrade.hpp"
#include <algorithm>

namespace pearl::street110 {
using marsa_span::point;
using marsa_span::station;
using marsa_span::lateral;
constexpr int64_t in=135192352, out=211254570, ring=135192319, crossStreet=658134284;
constexpr float west=-228.f, full=-219.f, bend=-143.f, square=-98.f;
constexpr float kerb=.14f, top=.124f;

inline bool approach(int64_t id) { return id==in || id==out; }
inline bool present(const MapData& map) {
    bool east=false, back=false, plaza=false;
    for (const auto& w:map.ways) {
        if (w.id==in && w.pts.size()==10) east=length(w.pts[6]-point(-150.61f,4.02f))<.2f;
        if (w.id==out && w.pts.size()==8) back=length(w.pts[2]-point(-87.83f,-2.46f))<.2f;
        if (w.id==ring && w.closed && w.pts.size()==20 && w.get("pearl")=="road")
            plaza=length(w.pts[6]-point(-44.13f,5.39f))<.2f;
    }
    return east && back && plaza;
}

struct Section { float inner, outer; };
inline Section section(float s,bool inbound) {
    // On the return the lane moves 2 m towards the palms. Take the
    // reduction on the median shoulder and keep a full outside verge.
    float t=std::clamp((s-bend)/(square-bend),0.f,1.f);
    return inbound ? Section{1.08f-.09f*t,7.36f+.68f*t}
                   : Section{-.96f+.44f*t,-7.24f+1.84f*t};
}

// Use the same section at both ends of a seam (ribbon and junction).
// Only the rendered frame changes. The way, chainage and lane offsets stay put.
inline void fit(int64_t id,Vec3& p,Vec3& tangent,float& hw) {
    float s=station(p);
    if (s<=west || s>-43) return;
    auto [a,b]=section(s,id==in);
    float t=std::clamp((s-west)/(full-west),0.f,1.f);
    Vec3 axis=dot(tangent,marsa_span::axis)>0 ? marsa_span::axis : -marsa_span::axis;
    tangent=unit(tangent*(1-t)+axis*t);
    p=p*(1-t)+point(s,(a+b)*.5f)*t;
    hw+=(std::abs(b-a)*.5f-hw)*t;
}
} // namespace pearl::street110
