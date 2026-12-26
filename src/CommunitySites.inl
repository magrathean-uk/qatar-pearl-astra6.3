// Local exceptions in the continuation building review. Included in
// Districts.cpp after Library and Segment. See docs/CommunitySites.md.
namespace community {

enum class Use { Ordinary, Terrace, Hall, Minaret, Club, Nursery, Station, Court };
constexpr int64_t hall=771941770, tower=771941771;

// Require the surveyed location, outline, use and fallback height.
// A later map with an explicit new height must be reviewed afresh.
Use fit(const Way& w,const Ring& r,Vec3 p,const Site& s,bool pair) {
    if (!w.closed || s.base!=0 || s.tower()) return Use::Ordinary;
    auto near=[&](float x,float z,size_t corners) {
        return r.size()==corners && std::abs(p.x-x)<.3f && std::abs(p.z-z)<.3f;
    };
    if (w.id==513596531 && r.size()==12 && s.top==7.8f &&
        w.get("power")=="substation" && w.get("building")=="industrial" &&
        std::abs(p.x)<40 && std::abs(p.z+88)<32) return Use::Court;
    if (s.top!=10 || w.get("building")!="yes" || !w.get("height").empty() ||
        !w.get("building:levels").empty()) return Use::Ordinary;
    if (w.id==hall && pair && near(325.53f,-503.23f,16) &&
        w.get("amenity")=="place_of_worship") return Use::Hall;
    if (w.id==tower && pair && near(340.81f,-517.20f,4) &&
        w.get("tower:type")=="minaret") return Use::Minaret;
    if (w.id==1051624773 && near(759.66f,-412.05f,4) &&
        w.get("leisure")=="sports_centre") return Use::Club;
    if (w.id==1041618363 && near(51.11f,-231.64f,26) &&
        w.get("craft")=="gardener") return Use::Nursery;
    if (w.id==771867667 && near(-3.36f,-89.65f,14) &&
        w.get("power")=="substation") return Use::Station;
    // Flat pale roofs in the Street 180, 182 and 183 rows. Leave the
    // three reddish roofs and the ambiguous plot at the bend alone.
    bool row=(w.id>=1430847980 && w.id<=1430847990) ||
             w.id==1430848010 || w.id==1430848011 ||
             (w.id>=1430847513 && w.id<=1430847519) ||
             (w.id>=1430847524 && w.id<=1430847529) ||
             w.id==1430847507 || w.id==1430847221 ||
             (w.id>=1430847230 && w.id<=1430847232);
    if (row && s.style==Style::Villas && (r.size()==4 || r.size()==6) &&
        p.x>375 && p.x<1220 && p.z> -510 && p.z< -150) return Use::Terrace;
    return Use::Ordinary;
}

// Keep many small returns, coping stones, posts and projecting shades
// as instances. The base geometry and cut surfaces stay in district tiles.
struct Kit {
    Library& lib;
    std::map<Material,uint32_t> boxMeshes;
    explicit Kit(Library& l):lib(l) {}
    void box(Vec3 p,Vec3 x,Vec3 size,Color c,Material mat,float limit=450.f) {
        auto [it,fresh]=boxMeshes.try_emplace(mat);
        if (fresh) {
            Geo g;
            g.box({},{1,1,1},{1,1,1},mat);
            it->second=g.finish(lib.scene);
        }
        lib.scene.objects.push_back({it->second,p,std::atan2(x.z,x.x),size,c,0,limit});
    }
    void trim(Segment e,float y,float wide,float deep,float setback,Color c,Material m) {
        if (e.length>.12f)
            box(e.at(.5f*e.length,y,setback),e.along,{e.length,wide,deep},c,m);
    }
    void parapet(const Ring& r,float top,float h) {
        for (size_t i=0;i<r.size();++i) {
            Segment e(r[i],r[(i+1)%r.size()]);
            trim(e,top+.5f*h,h,.195f,-.104f,limestone,Stucco);
            trim(e,top+h+.039f,.078f,.249f,-.101f,ivory,Stone);
        }
    }

    void terrace(const Ring& r,Vec3 p,float top) {
        RoofSite site(r,p);
        auto& g=lib.block(p);
        roofSlab(g,r,top,{.784f,.754f,.686f},Concrete);
        parapet(r,top,.55f);
        // Inset stair enclosure and a shaded service well, oriented
        // along the long side. Keep the whole cluster inside the ring.
        if (site.radius<2.65f) return;
        auto X=right(site.yaw), Z=cross(X,up);
        float a=std::min(6.2f,site.radius);
        auto at=[&](float x,float y,float z){return site.centre+X*(x*a)+Z*(z*a)+up*(top+y);};
        box(at(-.21f,.71f,.20f),X,{.89f*a,1.42f,.63f*a},limestone,Stucco);
        box(at(-.21f,1.47f,.20f),X,{.89f*a+.16f,.12f,.63f*a+.16f},ivory,Stone);
        box(at(.389f,.44f,.19f),X,{.29f*a,.88f,.55f*a},limestone,Concrete);
        box(at(.39f,.894f,.19f),X,{.24f*a,.031f,.46f*a},{.388f,.412f,.409f},Metal);
        box(at(-.02f,.44f,-.505f),X,{1.23f*a,.88f,.159f},limestone,Stucco);
        for (float x:{-.62f,.58f})
            box(at(x,.44f,-.26f),X,{.159f,.88f,.49f*a},ivory,Stone);
    }

    void minaret(const Ring& r,Vec3 p) {
        // The old generic roof had a 20 m lantern on the prayer hall.
        // Keep its silhouette at the separately mapped minaret instead.
        RoofSite cap(r,p);
        auto& g=lib.block(p);
        g.walls(r,-.25f,10.f,ivory,Stucco);
        roofSlab(g,r,10.f,limestone,Stone);
        for (size_t i=0;i<r.size();++i) {
            Segment e(r[i],r[(i+1)%r.size()]);
            trim(e,1.1f,2.20f,.10f,.016f,limestone,Stone);
            trim(e,9.78f,.40f,.28f,0,limestone,Stone);
            trim(e,9.88f,.11f,.39f,0,ivory,Stone);
            for (float h:{4.9f,8.f}) {
                box(e.at(.5f*e.length,h,.013f),e.along,{.475f,1.78f,.033f},bronze,Metal);
                box(e.at(.5f*e.length,h,.04f),e.along,{.28f,1.63f,.03f},pane,Glass);
            }
        }
        lib.cap(Head::Minaret,cap.centre+up*10,cap.yaw,std::min(1.f,cap.radius/1.73f));
    }

    void mosque(const Ring& r,Vec3 p) {
        auto& g=lib.block(p);
        auto& d=lib.detail(p);
        roofSlab(g,r,10,limestone,Stone);
        for (size_t i=0;i<r.size();++i) {
            Segment e(r[i],r[(i+1)%r.size()]);
            plaster(g,r[i],r[(i+1)%r.size()],-.25f,10.f,ivory,Stucco,.71f,1.f);
            trim(e,.515f,1.03f,.126f,0,limestone,Stone);
            trim(e,9.01f,.21f,.38f,0,limestone,Stone);
            trim(e,9.85f,.34f,.46f,0,ivory,Stone);
            if (e.length<5.f) continue;
            int count=std::max(1,int(std::round(e.length/3.55f)));
            for (int j=0;j<count;++j) {
                float mid=e.length*(j+.5f)/count;
                bool door=i==0 && j==count/2;
                float foot=door?.04f:1.52f, w=door?2.19f:1.36f;
                box(e.at(mid,4.15f,.052f),e.along,{w+.39f,5.8f,.15f},limestone,Stone);
                box(e.at(mid,(foot+6.24f)*.5f,.138f),e.along,{w,6.24f-foot,.055f},
                    door?bronze:pane,door?Wood:Glass);
                box(e.at(mid,6.90f,.19f),e.along,{w+.57f,.23f,.41f},ivory,Stone);
                for (float f:{-.25f,0.f,.25f})
                    d.beam(e.at(mid+f*w,foot,.185f),e.at(mid+f*w,6.26f,.185f),.045f,.045f,bronze,Metal);
                for (float h:{3.2f,4.70f,5.39f,6.11f})
                    d.beam(e.at(mid-w*.5f,h,.185f),e.at(mid+w*.5f,h,.185f),.043f,.043f,bronze,Metal);
                if (door) box(e.at(mid,4.48f,.80f),e.along,{3.15f,.32f,1.66f},limestone,Stone);
            }
        }
        // Dark rectangular roof light between pale flat wings.
        Vec3 X=unit(Vec3{1,0,-.31f}), Z=cross(X,up);
        Vec3 centre{331.04f,10.42f,-503.91f};
        box(centre,X,{6.83f,.84f,11.47f},ivory,Stone);
        box(centre+up*.46f,X,{6.39f,.10f,11.02f},{.205f,.284f,.32f},Glass);
        for (int i=-2;i<=2;++i)
            box(centre+up*.54f+Z*(i*1.84f),X,{6.42f,.08f,.115f},bronze,Metal);
    }


    void nursery(const Ring& r,Vec3 p) {
        // The shade house has a dark, continuous mesh canopy with a
        // regular grid of supports. Clip every cable to the mapped curve.
        const Color net{.247f,.314f,.274f},shade{.195f,.281f,.244f};
        auto& g=lib.block(p);
        g.walls(r,-.25f,.34f,{.599f,.584f,.517f},Concrete);
        roofSlab(g,r,3.66f,net,Cloth);
        for (size_t i=0;i<r.size();++i) {
            Segment e(r[i],r[(i+1)%r.size()]);
            int count=1+int(e.length/4.2f);
            for (int k=0;k<count;++k) {
                float x=e.length*k/count;
                auto a=e.at(x),b=e.at(e.length*(k+1)/count);
                plaster(g,a,b,.34f,3.66f,k%2?net:shade,Cloth,.57f,1.f);
                box(e.at(x,1.94f,0),e.along,{.095f,3.59f,.095f},iron,Metal,275);
            }
            trim(e,3.67f,.124f,.135f,0,iron,Metal);
        }
        Vec3 X=unit(Vec3{1,0,.182f});
        for (Vec3 A:{X,cross(X,up)}) {
            Vec3 D=cross(A,up);
            for (int i=-8;i<=8;++i) {
                Vec3 base=p+D*(i*6.8f);
                std::vector<float> knots;
                for (size_t k=0;k<r.size();++k) {
                    Vec3 a=r[k]-base,b=r[(k+1)%r.size()]-base;
                    float va=dot(a,D),vb=dot(b,D);
                    if ((va>0)==(vb>0)) continue;
                    knots.push_back(dot(a+(b-a)*(va/(va-vb)),A));
                }
                std::sort(knots.begin(),knots.end());
                for (size_t j=1;j<knots.size();j+=2) {
                    float width=knots[j]-knots[j-1];
                    if (width>.25f) box(base+up*3.706f+A*(.5f*(knots[j]+knots[j-1])),
                                          A,{width,.097f,.114f},iron,Metal,375);
                }
            }
        }
    }

    void utility(const Ring& r,Vec3 p,bool court) {
        // The long, low plant building and its taller nested strip have
        // distinct footprints and eave lines. No apartments or arcades.
        auto& g=lib.block(p);
        float h=court?7.8f:10.f;
        const Color stone{.791f,.712f,.631f},screen{.448f,.437f,.422f};
        roofSlab(g,r,h,court?limestone:clay,court?Concrete:Tile);
        for (size_t i=0;i<r.size();++i) {
            Segment e(r[i],r[(i+1)%r.size()]);
            plaster(g,r[i],r[(i+1)%r.size()],-.25f,h,stone,Stucco,.774f,1.f);
            trim(e,h-.22f,.45f,.27f,0,ivory,Stone);
            if (court) trim(e,.39f,.78f,.14f,0,limestone,Stone);
            if (e.length<3) continue;
            int count=std::max(1,int(e.length/6.1f));
            float w=e.length/count;
            for (int k=0;k<count;++k) {
                float x=w*(k+.5f);
                box(e.at(x+w*.42f,h*.5f,.011f),e.along,{.35f,h-.41f,.23f},limestone,Stone);
                if (court && k%4==1) {
                    box(e.at(x,2.08f,.032f),e.along,{3.45f,4.16f,.095f},screen,Metal);
                    box(e.at(x,4.28f,.14f),e.along,{3.68f,.23f,.405f},ivory,Stone);
                }
                box(e.at(x,h-1.82f,.026f),e.along,{w*.57f,1.58f,.108f},screen,Metal);
                for (int n=0;n<5;++n) {
                    float y=h-2.34f+n*.27f;
                    auto a=e.at(x-.282f*w,y,.085f),b=e.at(x+.282f*w,y,.085f);
                    plaster(g,a,b,0,.121f,limestone,Metal);
                }
            }
        }
        if (!court) return;
        Vec3 X=unit(Vec3{1,0,-.29f}),Z=cross(X,up);
        for (int i=-2;i<=2;++i) {
            Vec3 q=p+X*13.5f+Z*(i*12.3f);
            if (pointInRing(r,q.x,q.z))
                box(q+up*8.04f,X,{3.21f,.49f,4.03f},screen,Metal);
        }
    }

    void club(const Ring& r,Vec3 p) {
        // Street 182. A long blue playing surface at the north end,
        // ochre roof to the south, and a narrow gallery down the west.
        auto& g=lib.block(p);
        auto& detail=lib.detail(p);
        Vec3 X=unit(Vec3{1,0,.174f}),Z=cross(X,up);
        constexpr float deck=6.52f;
        auto at=[&](float x,float y,float z){return p+X*x+Z*z+up*(deck+y);};
        g.walls(r,-.25f,deck,limestone,Stucco);
        roofSlab(g,r,deck,ivory,Stone);
        parapet(r,deck,.72f);
        for (size_t i=0;i<r.size();++i) {
            Segment e(r[i],r[(i+1)%r.size()]);
            trim(e,6.26f,.52f,.41f,0,ivory,Stucco);
            trim(e,.41f,.82f,.19f,0,limestone,Stone);
            int count=std::max(1,int(e.length/3.69f));
            for (int j=0;j<count;++j) {
                float x=e.length*(j+.5f)/count;
                bool door=j==count/2 && e.out.z>.84f;
                float sill=door?.06f:1.41f;
                box(e.at(x,3.25f,.03f),e.along,{2.985f,4.57f,.18f},ivory,Stone);
                box(e.at(x,(5.22f+sill)*.5f,.111f),e.along,{2.62f,5.22f-sill,.063f},pane,Glass);
                box(e.at(x,5.368f,.19f),e.along,{3.02f,.191f,.559f},limestone,Stone);
                box(e.at(x,(5.22f+sill)*.5f,.158f),e.along,{.067f,5.22f-sill,.071f},bronze,Metal);
            }
        }
        box(at(1.25f,1.41f,11.11f),X,{17.35f,2.82f,11.86f},limestone,Stucco);
        box(at(1.25f,2.91f,11.11f),X,{17.83f,.237f,12.38f},clay,Tile);
        box(at(-8.95f,.65f,0),X,{2.11f,1.31f,31.f},ivory,Stucco);
        box(at(1.15f,.065f,-6.49f),X,{16.21f,.12f,21.98f},{.196f,.318f,.49f},Concrete);
        auto line=[&](float x,float z,float w,float h) {
            box(at(x,.143f,z),X,{w,.023f,h},chalk,Concrete,225.f);
        };
        for (float side:{-1.f,1.f}) {
            line(1.15f+side*5.f,-6.49f,.079f,20);
            line(1.15f,-6.49f+side*10,10,.079f);
            line(1.15f,-6.49f+side*6.94f,10,.079f);
        }
        line(1.15f,-6.49f,.070f,13.86f);
        for (float x:{-6.91f,9.21f}) {
            for (int i=0;i<=6;++i) {
                float z=-17.43f+i*3.63f;
                box(at(x,1.83f,z),X,{.102f,3.51f,.102f},iron,Metal,360);
            }
            box(at(x,3.55f,-6.54f),X,{.081f,.082f,21.82f},iron,Metal,360);
            for (int j=1;j<=4;++j)
                detail.beam(at(x,j*.71f,-17.43f),at(x,j*.71f,4.35f),.024f,.024f,iron,Metal);
        }
        box(at(1.15f,.571f,-6.49f),X,{10.7f,.86f,.043f},iron,Cloth,250);
        box(at(1.15f,1.01f,-6.49f),X,{10.7f,.048f,.051f},chalk,Cloth,250);
    }
};
} // namespace community
