#pragma once
// West of the span only. Included inside roads_detail after MarsaPlaza.hpp.
// Coordinates are metres in the common bridge frame, +d towards the south.
namespace marsa::passage {
using marsa_span::point;
using marsa_span::station;
using marsa_span::lateral;
constexpr float west = -38.6f, ramp = -35.3f, stone = -31.4f, studs = -19.67f;
constexpr float halfBand = .70f, field = 5.30f, exit = marsa_span::start;
constexpr float starWest = studs + halfBand, starEast = -12.63f;
constexpr float offsets[] = {.45f, 1.35f, 2.23f, 3.10f, 3.98f, 4.75f};
constexpr Color basalt{.267f,.277f,.281f}, charcoal{.143f,.152f,.155f},
                ivory{.831f,.781f,.676f}, honey{.713f,.646f,.522f}, clay{.55f,.328f,.278f};

// The mapped lanes lie off centre. Only the shoulders widen. The stone
// design, the stud line and the bridge joint stay on the survey axis.
struct Section { float s, north, south; };
constexpr Section sections[] = {
    {west,6.55f,8.14f}, {ramp,5.42f,6.62f}, {-6.4f,5.42f,6.62f},
    {-4.5f,marsa_span::edge,marsa_span::edge}, {exit,marsa_span::edge,marsa_span::edge}
};
inline float width(Section q, float side) { return side<0 ? q.north : q.south; }

struct Opening {
    int south=-1, north=-1, arc=-1, southNode=-1, northNode=-1;
    Vec3 left{}, right{};
    bool active() const { return arc>=0; }
    bool arm(int ci) const { return active() && (ci==south || ci==north); }
    bool atMouth(int ci,int node) const {
        return arm(ci) && node==(ci==south ? southNode : northNode);
    }
    static Vec3 centre() { return point(west,1.83f); }
    void locate(const marsa_span::Span& span,const std::vector<Chain>& chains,const std::vector<Road>& roads) {
        if (!span.paired()) return;
        south=span.in.chain;
        north=span.back.chain;
        auto node = [&](int ci,int64_t id,Vec3 wanted) {
            const Chain& c=chains[ci];
            bool first=station(c.v.front().p)<station(c.v.back().p);
            const CV& end=first ? c.v.front() : c.v.back();
            bool found=std::any_of(c.v.begin(),c.v.end(),[&](const CV& v){return roads[v.r].w->id==id;});
            return found && dist2d(end.p,wanted)<.25f ? (first ? c.nodeA : c.nodeB) : -1;
        };
        southNode=node(south,kBridgeOut,point(-44.13f,5.39f));
        northNode=node(north,kBridgeIn,point(-43.69f,-2.17f));
        if (southNode<0 || northNode<0) return;
        for (int i=0;i<int(chains.size());++i) {
            const Chain& c=chains[i];
            if (((c.nodeA==southNode && c.nodeB==northNode) || (c.nodeB==southNode && c.nodeA==northNode))
                && roads[c.v.front().r].w->id==kRing && c.len<8) { arc=i; return; }
        }
    }
    // Keep the two original junctions and their shared short ring segment.
    // Both arm ends now meet at a single cross-section. The two straight
    // inner edges and the outside of the short arc bound one small fillet.
    void mouth(int ci,int node,Vec3& a,Vec3& b,Vec3& tangent) const {
        if (!atMouth(ci,node)) return;
        a=ci==north ? point(west,-sections[0].north) : centre();
        b=ci==south ? point(west, sections[0].south) : centre();
        tangent=marsa_span::axis;
    }
    bool openCorner(int ca,int cb,Vec3 a,Vec3 b) {
        if (ca==arc && arm(cb)) { left=a; return true; }
        if (cb==arc && arm(ca)) { right=b; return true; }
        return false;
    }
    bool atCorner(Vec3 p) const {
        return active() && std::abs(station(p)-west)<.001f &&
               std::abs(std::abs(lateral(p))-width(sections[0],lateral(p)))<.001f;
    }
    void addCover(Cover& cover) const {
        if (!active()) return;
        cover.addPoly({left,right,centre()},0);
        Poly ring;
        for (auto q:sections) ring.push_back(point(q.s,-q.north));
        for (auto i=std::size(sections);i>0;--i) ring.push_back(point(sections[i-1].s,sections[i-1].south));
        cover.addPoly(ring,0);
    }
    void build(Sink& detail,Sink& far,Sink& marks) const;
};

// Adjacent cut stones share positions, even where the inlay changes colour.
// The Tile atlas contains twenty courses. Keep the UV origin fixed across
// the whole floor, including the star, instead of resetting it per piece.
struct Cut { float s, d; };
struct Floor {
    Mesh& mesh;
    bool far;
    void vertex(Cut p,Color tint,Material mat=Tile,float h=0,Vec3 n=kUp) const {
        V(mesh,point(p.s,p.d,h),n,p.s/3.6f,p.d/3.6f,tint,mat);
    }
    void face(Cut a,Cut b,Cut c,Cut d,Color tint,Material mat=Tile) const {
        auto i=uint32_t(mesh.v.size());
        for (Cut p:{a,b,c,d}) vertex(p,tint,mat);
        Q(mesh,i,i+1,i+2,i+3);
    }
    void band(float s,float t,float a,float b,Color tint,Material mat=Tile) const {
        face({s,a},{s,b},{t,b},{t,a},tint,mat);
    }

    // Outside each bay the ribbons exchange places twice. Trace their two
    // edges, including where a triangular cut ends in the next ribbon.
    // Each row partitions [0,field]. Shared edges, no layers or overdraw.
    void ribbons(bool east) const {
        // West and east longitudinal cuts have separate registration
        // from the plan. The much brighter exit shares the transverse cuts.
        struct Slice { float street, bridge; float d[6]; };
        constexpr Slice cuts[]={
            {stone, exit, {1.24f,1.70f,4.12f,4.80f,5.30f,5.30f}},
            {-30.28f, -2.57f, {1.72f,2.19f,3.02f,3.72f,5.30f,5.30f}},
            {-29.73f, -3.21f, {1.91f,2.42f,2.42f,3.10f,5.30f,5.30f}},
            {-29.35f, -3.76f, {1.92f,2.32f,2.32f,2.68f,5.30f,5.30f}},
            {-28.38f, -4.86f, {1.01f,1.62f,2.58f,3.04f,5.30f,5.30f}},
            {-27.40f, -5.54f, {.25f,.87f,2.91f,3.34f,4.74f,5.30f}},
            {-27.07f, -5.89f, {0,.61f,3.03f,3.46f,4.43f,5.00f}},
            {-26.62f, -6.38f, {0,.34f,3.17f,3.61f,4.00f,4.56f}},
            {-26.28f, -6.65f, {0,.47f,3.23f,3.66f,3.66f,4.20f}},
            {-25.83f, -6.96f, {.14f,.66f,2.99f,3.35f,3.35f,3.78f}},
            {-24.11f, -8.60f, {.85f,1.25f,1.58f,2.10f,3.44f,3.83f}},
            {-23.79f, -8.91f, {.95f,1.35f,1.35f,1.82f,3.44f,3.83f}},
            {-23.26f, -9.44f, {.98f,1.20f,1.20f,1.55f,3.40f,3.78f}},
            {-22.01f, -10.70f, {.46f,.88f,1.18f,1.57f,3.04f,3.49f}},
            {-21.26f, -11.43f, {0,.39f,1.22f,1.64f,2.27f,2.86f}},
            {-20.99f, -11.82f, {0,0,1.29f,1.84f,1.84f,2.57f}},
            {studs-halfBand, starEast, {0,0,2.29f,2.74f,2.74f,3.29f}}
        };
        for (float sign:{-1.f,1.f}) for (size_t i=1;i<std::size(cuts);++i) {
            const Slice& a=cuts[i-1]; const Slice& b=cuts[i];
            auto edge=[&](const Slice& r,int j) {return Cut{east ? r.bridge : r.street,sign*(j==0 ? 0 : j==7 ? field : r.d[j-1])};};
            for (int j=0;j<7;++j) {
                Cut p=edge(a,j), q=edge(a,j+1), r=edge(b,j+1), t=edge(b,j);
                if (p.d==q.d && r.d==t.d) continue;
                // The octagons have a pale return, a slightly warmer
                // crossing stone and a quieter graphite border.
                Color c=j%2 ? (j==3 ? ivory*.93f : ivory) : (j==6 ? basalt*.91f : basalt);
                face(p,q,r,t,c);
            }
        }
    }

    // Quarter-turn symmetry. Sixteen mitred sections from the inner
    // eight-point star out to the flat sides of the octagonal surround.
    void star() const {
        constexpr float r=(starEast-starWest)*.5f, centre=starWest+r, k=.41421356f, diag=.70710678f;
        constexpr Cut oct[]={{1,0},{1,k},{diag,diag},{k,1},{0,1}};
        constexpr Cut box[]={{1,0},{1,k},{1,1},{k,1},{0,1}};
        for (float x:{-1.f,1.f}) for (float y:{-1.f,1.f}) {
            auto at=[&](Cut p,float size){return Cut{centre+x*p.s*size,y*p.d*size};};
            auto tip=[&](int i,float size){return at(oct[i],i%2 ? size*diag : size);};
            for (int i=0;i<4;++i) {
                int j=i+1;
                face({centre,0},tip(i,1.63f),tip(j,1.63f),{centre,0},basalt);
                face(tip(i,1.63f),tip(i,2.25f),tip(j,2.25f),tip(j,1.63f),ivory);
                face(tip(i,2.25f),at(oct[i],2.66f),at(oct[j],2.66f),tip(j,2.25f),basalt*.90f);
                face(at(oct[i],2.66f),at(oct[i],3.10f),at(oct[j],3.10f),at(oct[j],2.66f),ivory);
                face(at(oct[i],3.10f),at(oct[i],r),at(oct[j],r),at(oct[j],3.10f),honey);
                if (i==1 || i==2)
                    face(at(oct[i],r),at(box[i],r),at(box[j],r),at(oct[j],r),basalt);
            }
        }
        for (float side:{-1.f,1.f}) band(starWest,starEast,side*r,side*field,basalt*.91f);
    }

    // Divide the entire course halfway between neighbouring lights. Each
    // octagonal socket fills one cell out to the matching three vertices
    // of its neighbour, avoiding T-junctions alongside the bezels.
    void crossing() const {
        const float a=studs-halfBand, b=studs+halfBand;
        if (far) { band(a,b,-field,field,charcoal); return; }
        constexpr float k=.70710678f;
        constexpr Cut oct[]={{1,0},{k,k},{0,1},{-k,k},{-1,0},{-k,-k},{0,-1},{k,-k}};
        constexpr Cut frame[]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}};
        for (float sign:{-1.f,1.f}) {
            float lo=0;
            for (size_t slot=0;slot<std::size(offsets);++slot) {
                float d=offsets[slot];
                float hi=slot+1<std::size(offsets) ? (d+offsets[slot+1])*.5f : field;
                auto corner=[&](Cut p) {
                    return Cut{studs+p.s*halfBand,sign*(p.d<0 ? lo : p.d>0 ? hi : d)};
                };
                auto at=[&](Cut p,float r){return Cut{studs+r*p.s,sign*(d+r*p.d)};};
                for (int i=0;i<8;++i) {
                    int j=(i+1)%8;
                    Cut c=at(oct[i],.105f), e=at(oct[j],.105f);
                    Cut f=at(oct[i],.076f), g=at(oct[j],.076f);
                    face(corner(frame[i]),corner(frame[j]),e,c,charcoal);
                    face(c,e,g,f,Color{.38f,.415f,.427f}*(i%2 ? 1.12f : .82f),Metal);
                    // Only the jade lens rises above the stone. Its bevel
                    // keeps a luminous edge visible from either direction.
                    auto base=uint32_t(mesh.v.size());
                    constexpr Color jade{.014f,.925f,.73f}, core{.24f,1.f,.87f};
                    vertex(f,jade,Lamp);
                    vertex(g,jade,Lamp);
                    vertex(at(oct[j],.044f),core,Lamp,.011f);
                    vertex(at(oct[i],.044f),core,Lamp,.011f);
                    vertex({studs,sign*d},core,Lamp,.011f);
                    Q(mesh,base,base+1,base+2,base+3);
                    T(mesh,base+2,base+3,base+4);
                }
                lo=hi;
            }
        }
    }

    // Shallow table in the brick threshold. Both slopes are actual faces
    // of the road, terminating on grade. The marks use Roads' normal
    // drape pass, with each taper wholly on its own approach facet.
    void threshold(Sink& marks) const {
        constexpr float crest=.026f, end=-32.f, pitch=.85f;
        constexpr float stops[]={ramp,-33.86f,-33.44f,end};
        constexpr float heights[]={0,crest,crest,0};
        constexpr Color yellow{.968f,.732f,.134f};
        for (float side:{-1.f,1.f}) {
            auto edge=[&](float s) {
                float t=(s-west)/(ramp-west);
                return side*(width(sections[0],side)*(1-t)+width(sections[1],side)*t);
            };
            auto course=[&](float s,float t,Color c) {
                face({s,0},{s,edge(s)},{t,edge(t)},{t,0},c,Asphalt);
            };
            course(west,-37.68f,clay);
            course(-37.68f,-37.06f,charcoal*1.34f);
            course(-37.06f,ramp,clay);
            for (int j=0;j<3;++j) {
                float s=stops[j], t=stops[j+1], h=heights[j], k=heights[j+1];
                Vec3 n=unit(kUp-marsa_span::axis*((k-h)/(t-s)));
                auto panel=[&](float lo,float hi,Color c,bool outside=false) {
                    auto i=uint32_t(mesh.v.size());
                    vertex({s,side*lo},c,Asphalt,h,n);
                    vertex({s,side*hi},c,Asphalt,outside ? 0 : h,n);
                    vertex({t,side*hi},c,Asphalt,outside ? 0 : k,n);
                    vertex({t,side*lo},c,Asphalt,k,n);
                    Q(mesh,i,i+1,i+2,i+3);
                };
                if (far) panel(0,field,basalt);
                else {
                    for (int i=0;i<12;++i) {
                        float lo=i*pitch*.5f;
                        panel(lo,lo+pitch*.5f,(i%2 ? charcoal*1.35f : clay*.75f)*(j==1 ? 1.12f : 1.f));
                    }
                    panel(6*pitch,field,charcoal*1.35f);
                }
                panel(field,width(sections[1],side),basalt,true);
            }
            band(end,stone,0,edge(ramp),charcoal,Asphalt);
            if (far) continue;
            float base=side>0 ? ramp : end, tip=side>0 ? stops[1] : stops[2];
            Mesh& paint=marks.at(point(base,side*2.5f));
            for (int i=0;i<6;++i) {
                float d=(i+.5f)*pitch;
                Color c=yellow*((i==0 || i==5) ? 1.f : .88f);
                auto first=uint32_t(paint.v.size());
                for (float v:{d-.396f,d+.396f})
                    V(paint,point(base,side*v,kMarkY),kUp,0,0,c,RoadMark);
                V(paint,point(tip,side*d,crest+kMarkY),kUp,0,1,c*.93f,RoadMark);
                T(paint,first,first+1,first+2);
            }
        }
    }

    // The ring's two outside footways run down to the rail bases. The
    // bridge walk rises outside the arch, reaching its full height under
    // the return signal at s=-3.115, before the first bridge bollard.
    void shoulders() const {
        using namespace marsa_span;
        for (float side:{-1.f,1.f}) {
            auto row=[&](float s,float d,float h,float outer,bool street) {
                Vec3 n=across*side;
                Vec3 p=point(s,side*d), q=p+n*(street ? .015f : 0.f)+up*(street ? .12f : h*.75f);
                Vec3 a=p+n*.035f+up*(street ? .12f : h);
                Vec3 b=p+n*.24f+up*(street ? .124f : h);
                Vec3 c=point(s,side*outer,street ? .154f : h);
                auto v=[&](Vec3 pos,Vec3 norm,Color col,Material mat=Stone) {
                    return VX(pos,norm,s*.5f,lateral(pos)*.5f,col,mat);
                };
                Color tint=h>0 ? grey : basalt;
                return Row{v(p,-n,tint*.87f),v(q,-n,tint),
                           v(q,up,tint),v(a,up,tint),v(a,up,tint),v(b,up,tint),
                           v(b,up,walk,Pavers),v(c,up,walk,Pavers),v(c,n,shade),
                           v({c.x,-.25f,c.z},n,shade)};
            };
            float w=width(sections[0],side), d=width(sections[1],side);
            auto startRow=row(west,w,.12f,w+2.24f,true);
            auto entry=row(ramp,d,0,d+2.24f,false);
            auto corner=row(-6.4f,d,0,d+2.24f,false);
            auto toe=row(-4.5f,edge,0,outside,false);
            auto walkStart=row(-3.45f,edge,walkY,outside,false);
            auto joint=row(exit,edge,walkY,outside,false);
            // Keep all flat margins integral with the tile field.
            for (size_t i=2;i<std::size(sections);++i) {
                auto a=sections[i-1], b=sections[i];
                float s=std::max(stone,a.s);
                face({s,side*field},{s,side*width(a,side)},{b.s,side*width(b,side)},{b.s,side*field},basalt*.83f);
            }
            auto connect=[&](const Row& a,const Row& b) {
                for (size_t j=0;j<a.size();j+=2) {
                    auto i=uint32_t(mesh.v.size());
                    mesh.v.insert(mesh.v.end(),{a[j],a[j+1],b[j+1],b[j]});
                    Q(mesh,i,i+1,i+2,i+3);
                }
            };
            connect(startRow,entry);
            connect(entry,corner);
            connect(corner,toe);
            connect(toe,walkStart);
            connect(walkStart,joint);
        }
    }
};

inline void Opening::build(Sink& detail,Sink& far,Sink& marks) const {
    for (Sink* sink:{&detail,&far}) {
        Floor floor{sink->at(point(studs,0)),sink==&far};
        flatPoly(floor.mesh,{left,right,centre()},kUp,clay,Asphalt);
        floor.threshold(marks);
        floor.shoulders();
        floor.ribbons(false);
        floor.crossing();
        floor.star();
        floor.ribbons(true);
    }
}
} // namespace marsa::passage
