#pragma once
// Private to Districts.cpp. A span refits the existing ground bays between
// two new jambs. Its upper storeys, plot, bay choices and roof stay put.
#include "DistrictsRoofs.hpp"
#include <optional>

namespace pearl::districts::setbacks {

inline int bayCount(float width) {return std::max(1,int(std::round(width/6.55f)));}

struct Face { Vec3 a,b; float depth=1; };
struct Span {
    Vec3 wall;
    int first,count;
    Face target;
};

struct Plan {
    std::vector<Span> spans;
    std::vector<Face> returns,lintels;
    Ring soffit;

    std::optional<Face> fit(Vec3 wall,int bay) const {
        for (const auto& s:spans) {
            int i=bay-s.first;
            if (i<0 || i>=s.count || length(wall-s.wall)>.001f) continue;
            auto at=[&](int j){return s.target.a+(s.target.b-s.target.a)*(float(j)/s.count);};
            return Face{at(i),at(i+1),s.target.depth};
        }
        return {};
    }

    // Register on the surveyed corner and its two neighbours, independent
    // of ring start. Ignore other buildings and incompatible survey edits.
    Plan()=default;
    Plan(int64_t id,const Ring& ring) {
        struct Fix { int64_t id; Vec3 before,corner,after; };
        static constexpr Fix fixes[]{
            {489858906,{-1019.13f,0,533.48f},{-1029.65f,0,535.15f},{-1033.74f,0,553.94f}},
            {874818609,{-3275.33f,0,442.25f},{-3282.50f,0,451.55f},{-3260.63f,0,468.19f}},
            {613834497,{-613.49f,0,-894.66f},{-671.54f,0,-845.04f},{-658.96f,0,-830.48f}},
            {771295825,{-13.61f,0,473.37f},{-10.50f,0,468.24f},{-20.25f,0,458.39f}},
            {155286893,{-696.49f,0,764.06f},{-693.66f,0,775.19f},{-682.18f,0,773.32f}},
            {1319896352,{-1268.40f,0,-759.74f},{-1226.24f,0,-797.47f},{-1244.09f,0,-817.20f}},
            {876258851,{-454.19f,0,-352.19f},{-450.15f,0,-363.18f},{-471.88f,0,-371.10f}},
        };
        for (const auto& fix:fixes) if (id==fix.id) {
            size_t n=ring.size();
            for (size_t i=0;i<n;++i) {
                Vec3 a=ring[(i+n-1)%n], b=ring[i], c=ring[(i+1)%n];
                if (length(a-fix.before)>.02f || length(b-fix.corner)>.02f ||
                    length(c-fix.after)>.02f) continue;
                layout(id,ring,i);
                return;
            }
        }
    }

private:
    void layout(int64_t id,const Ring& ring,size_t i) {
        size_t n=ring.size();
        Vec3 a=ring[(i+n-1)%n], b=ring[i], c=ring[(i+1)%n];
        int left=bayCount(length(b-a)),right=bayCount(length(c-b));
        Vec3 last=b-(b-a)/float(left);
        if (id==489858906) {
            // The south chord of the roundabout cuts across the two
            // western arches. Splay the shop line into the return.
            Vec3 p=b+unit(c-b)*1.75f;
            Vec3 east=ring[(i+n-2)%n];
            if (length(east-Vec3{-1009.71f,0,526.60f})>.02f) return;
            spans.push_back({east,1,1,{(east+a)*.5f,a,.90f}});
            spans.push_back({a,0,left,{a,p,.38f}});
            spans.push_back({b,0,1,{p,b+(c-b)/float(right)}});
            soffit={a,b,p};
        } else if (id==874818609) {
            // A one-storey front on the outside of the bend. Keep
            // the end doors and recess only the central pair.
            Vec3 p=b+(c-b)*.25f, q=b+(c-b)*.75f+unit(c-b)*.42f;
            Vec3 d=cross(up,unit(c-b))*2.05f;
            spans.push_back({b,1,2,{p+d,q+d}});
            spans.push_back({b,3,1,{q,c}});
            returns={{p,p+d},{q+d,q}};
            lintels={{p,q}};
            soffit={p,q,q+d,p+d};
        } else if (id==613834497 || id==1319896352) {
            // Keep the shop row. Turn one display onto the longer
            // diagonal, finish the small chamfer in stone.
            bool small=id==613834497;
            Vec3 p=b+unit(a-b)*(small?.36f:1.48f);
            Vec3 q=b+unit(c-b)*(small?.36f:4.4f);
            spans.push_back({a,left-1,1,{last,p}});
            if (small) {
                spans.push_back({b,0,1,{q,b+(c-b)/float(right)}});
                returns.push_back({p,q});
            } else {
                spans.push_back({b,0,1,{p,q}});
                spans.push_back({b,1,right-1,{q,c}});
            }
            soffit={p,b,q};
        } else if (id==771295825) {
            // Cordoba Street. Both ends of the projecting arcade
            // land on short returns. Keep those returns connected.
            Vec3 d=ring[(i+2)%n];
            if (length(d-Vec3{-22.63f,0,461.38f})>.02f) return;
            Vec3 p=b+unit(a-b)*.96f, q=c+unit(d-c)*.83f;
            spans={{a,0,1,{a,p}},{b,0,right,{p,q,.52f}},{c,0,1,{q,d}}};
            soffit={p,b,c,q};
        } else if (id==876258851) {
            // The first two bays follow the flare into the aisle.
            Vec3 p=b+unit(a-b)*.95f, q=b+(c-b)*(2.f/right);
            spans={{a,left-1,1,{last,p}},{b,0,2,{p,q,.60f}}};
            lintels={{p,b},{b,q}};
            soffit={p,b,q};
        } else if (id==155286893) {
            // Parking 155286893. The aisle crosses the entire 11 m
            // projection. Return both shop rows into the opening,
            // leaving the facing storeys on a continuous soffit.
            Vec3 back=ring[(i+n-2)%n], side=ring[(i+n-3)%n];
            if (length(back-Vec3{-689.63f,0,762.80f})>.02f ||
                length(side-Vec3{-708.82f,0,655.74f})>.02f) return;
            int count=bayCount(length(back-side));
            Vec3 p=b+unit(c-b)*.46f, q=b+unit(c-b)*8.28f;
            Vec3 u=a+unit(back-a)*1.30f, v=back+unit(back-a)*.98f;
            Vec3 start=back-(back-side)*(2.f/count),shift=v-back;
            Vec3 west=unit(u-p)*2, east=unit(q-v)*2;
            spans={{side,count-2,2,{start+shift,v,.47f}},
                   {back,0,1,{p+west,u-west,.40f}},{b,0,1,{v+east,q-east,.42f}},
                   {b,1,1,{q,c,.50f}}};
            returns={{start,start+shift},{u,a},{b,p},{p,p+west},{u-west,u},{v,v+east},{q-east,q}};
            lintels={{p,q},{back,u},{start,back}};
            soffit={p,q,v,start+shift,start,back,u};
        }
    }
};

// Tower 15 already has a 1.76 m deep reveal. Seat just the four central
// entrances further into it, keeping the stone piers and galleries intact.
inline float entranceInset(int64_t id,Vec3 start,Vec3 end,int bay,int count) {
    if (id==548166255 && count==8 && bay>=2 && bay<6 &&
        length(start-Vec3{-412.41f,0,-433.07f})<.02f &&
        length(end-Vec3{-434.68f,0,-386.18f})<.02f) return 1.69f;
    return 1.11f;
}

} // namespace pearl::districts::setbacks
