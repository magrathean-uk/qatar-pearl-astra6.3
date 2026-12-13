#pragma once
// Included inside Landscape.cpp after the shared kit. See docs/AlhambraGarden.md.
namespace alhambra {

bool present(const MapData& map) {
  bool pool=false, north=false, south=false, east=false, west=false;
  for (const Way& w:map.ways) {
    auto at=[&](size_t i,float x,float z) {
      return i<w.pts.size() && length(w.pts[i]-Vec3{x,0,z})<.03f;
    };
    auto road=[&](float half) {
      return !w.closed && w.get("pearl")=="road" && isDrivable(w) && !isBridge(w) && !isTunnel(w) &&
             std::abs(roadHalfWidth(w)-half)<.001f;
    };
    auto path=[&] {
      return !w.closed && w.get("pearl")=="path" && w.get("highway")=="footway" &&
             std::abs(tagFloat(w,"pearl:width",0)-2)<.001f;
    };
    switch (w.id) {
      case 10704110:
        pool=w.closed && w.get("pearl")=="water" && w.get("amenity")=="fountain" && w.pts.size()==11 &&
             at(0,135.94f,69.86f) && at(1,138.21f,71.41f) && at(2,142.49f,72.39f) && at(3,145.60f,71.23f) &&
             at(4,146.43f,69.50f) && at(5,144.87f,67.46f) && at(6,143.17f,66.59f) && at(7,139.53f,65.97f) &&
             at(8,137.06f,66.52f) && at(9,136.29f,67.23f) && at(10,135.71f,68.13f);
        break;
      case 251387765:
        north=road(1.55f) && at(5,154.01f,58.38f) && at(6,146.04f,56.95f) && at(7,133.41f,54.96f);
        break;
      case 251387767:
        south=road(3.1f) && at(5,130.50f,77.11f) && at(6,140.65f,78.73f) && at(7,149.14f,80.43f);
        break;
      case 771833691:
        east=path() && w.pts.size()==3 && at(0,149.39f,76.36f) && at(1,150.80f,70.54f) && at(2,152.37f,64.45f);
        break;
      case 771833692:
        west=path() && w.pts.size()==2 && at(0,131.89f,70.72f) && at(1,133.49f,61.89f);
        break;
    }
  }
  return pool && north && south && east && west;
}

constexpr float paving=-.105f, optical=2.52f, drop=.465f;
constexpr Color iron{.125f,.132f,.149f}, opal{.872f,.851f,.815f};
constexpr Vec3 up{0,1,0};

// One luminous mesh per standard, so NightLights centres a single pool
// between the two drops. No UV seam or duplicate vertices at the poles.
Mesh globes() {
  Geo g;
  constexpr int sides=10;
  for (float x:{-drop,drop}) {
    Vec3 centre{x,optical,0};
    constexpr float r=.19f, h=.139f;
    uint32_t lower=g.vtx(centre-up*h,-up,0,0,opal,Lamp);
    for (int j=-2;j<=2;++j) {
      float phi=j*PI/6;
      uint32_t ring=uint32_t(g.m.v.size());
      for (int k=0;k<sides;++k) {
        // Stagger the latitudes by half a facet to round the silhouette.
        Vec3 d=right(PI*(2*k-j)/sides)*std::cos(phi);
        g.vtx(centre+d*r+up*(h*std::sin(phi)),unit(d/r+up*(std::sin(phi)/h)),0,0,opal,Lamp);
      }
      for (int k=0;k<sides;++k) {
        auto a=ring+k,b=ring+(k+1)%sides;
        if (j==-2) g.tri3(lower,a,b);
        else g.quad4(a-sides,a,b,b-sides);
      }
    }
    uint32_t top=g.vtx(centre+up*h,up,0,0,opal,Lamp);
    for (int k=0;k<sides;++k) g.tri3(top,top-sides+(k+1)%sides,top-sides+k);
  }
  return std::move(g.m);
}

// Q_0464 shows a bowed arm with a smaller iron curl under the arch.
// The return tapers to a point. Both ends of the main bow enter collars.
Mesh bracket() {
  Geo g;
  auto plain=[](int,int){return 1.f;};
  kit::taper(g,{{.019f,2.655f,0},{.074f,2.739f,0},{.157f,2.796f,0},{.263f,2.820f,0},
                {.361f,2.804f,0},{.434f,2.757f,0},{.462f,2.704f,0},{drop,2.665f,0}},
             {.022f,.019f,.018f,.018f,.018f,.018f,.017f,.022f},3,iron,Metal,1,1,plain);
  kit::taper(g,{{.280f,2.817f,0},{.198f,2.768f,0},{.206f,2.711f,0},{.268f,2.691f,0},
                {.317f,2.731f,0},{.285f,2.766f,0},{.249f,2.737f,0}},
             {.015f,.014f,.014f,.014f,.013f,.012f,.002f},3,iron,Metal,1,1,plain);
  return std::move(g.m);
}

bool clear(const Ctx& c,V2 p) {
  return !c.carNear(p) && c.groundOk(p,.8f,-1,2.f,.35f) && c.w.crossDist(p)>1.65f &&
         std::none_of(c.solids.begin(),c.solids.end(),[&](const LandscapeSolid& s) {
           return len2(xz(s.p)-p)<1.4f;
         });
}

void standards(Ctx& c, Scene& sc) {
  Geo g;
  g.lathe({},up,{{.158f,-.01f},{.158f,.104f},{.097f,.163f},{.090f,.414f},
                 {.044f,.587f},{.033f,2.395f},{.026f,2.916f}},iron,Metal,6,false,155);
  const auto shaft=g.finish(sc), arm=sc.add(bracket()), pair=sc.add(globes());
  // Reuse the turned bead at different proportions for the pedestal,
  // ferrules, finial and the little bell above each opal shade.
  g.lathe({},up,{{0,-.049f},{.062f,-.011f},{.058f,.009f},{0,.046f}},iron*1.2f,Metal,6,false,155);
  const auto bead=g.finish(sc);
  struct Post { V2 foot; float height, yaw; };
  // Arm axis is almost south. The east base steps out from the hedge
  // along the viewing ray to allow for the flared iron plinth.
  constexpr Post posts[]={{{133.64f,71.44f},3.30f,1.828f},{{147.27f,73.86f},3.17f,1.738f}};
  for (auto [p,y,yaw]:posts) {
    if (!clear(c,p)) continue;
    Vec3 foot{p.x,paving,p.z};
    float sy=(y-paving)/optical;
    auto put=[&](uint32_t mesh,float angle) {
      sc.objects.push_back({mesh,foot,angle,{1,sy,1},{1,1,1},0,360});
    };
    auto ring=[&](float level,float width,float height,float x=0) {
      Vec3 q=foot+up*(level*sy)+right(yaw)*x;
      sc.objects.push_back({bead,q,yaw,{width,height*sy,width},{1,1,1},0,95});
    };
    put(shaft,yaw);
    put(pair,yaw);
    for (float side:{-1.f,1.f}) {
      put(arm,yaw+(side<0 ? PI : 0));
      ring(2.670f,1.20f,.87f,side*drop);
    }
    ring(.167f,2.06f,1.03f);
    ring(.398f,1.86f,.97f);
    ring(.515f,1.48f,2.32f);
    ring(.610f,1.19f,.81f);
    ring(1.289f,.92f,.52f);
    ring(2.420f,1.09f,.67f);
    ring(2.644f,.97f,.65f);
    ring(2.829f,.95f,.65f);
    ring(2.916f,.78f,1.06f);
    c.solids.push_back({foot,.158f,LandscapeSolidKind::Lamp});
    ++c.st.lamps;
  }
}

void build(Ctx& c, Scene& sc, size_t first) {
  if (!present(c.w.map)) return;

  // Replace only the two overlapping stock placements and their contacts.
  // The east palm keeps its old seat and the existing skyline proxy beyond
  // the three kit bands. No edit to any shared or horizon mesh.
  auto replace=[&](V2 p,const auto& stock,LandscapeSolidKind kind,size_t& count) {
    auto match=[&](Vec3 q) { return len2(xz(q)-p)<.03f; };
    auto end=std::remove_if(sc.objects.begin()+first,sc.objects.end(),[&](const Instance& obj) {
      return match(obj.p) && std::find(std::begin(stock),std::end(stock),obj.mesh)!=std::end(stock);
    });
    if (end==sc.objects.end()) return;
    sc.objects.erase(end,sc.objects.end());
    count-=std::erase_if(c.solids,[&](const LandscapeSolid& s){return s.kind==kind && match(s.p);});
  };
  replace({128.048f,65.265f},c.kit.lamp[2],LandscapeSolidKind::Lamp,c.st.lamps);
  replace({154.698f,70.015f},c.kit.palm[4],LandscapeSolidKind::PalmTrunk,c.st.palms);
  standards(c,sc);

  struct Plant { V2 foot; float top, width, yaw; int stock; Color tint; };
  auto plant=[&](Plant t,bool fan) {
    auto p=t.foot;
    if (!clear(c,p)) return;
    const auto& ids=fan ? c.kit.palm[t.stock] : c.kit.tree[t.stock];
    Vec3 lo,hi;
    Geo::bounds(sc.meshes[ids[0]],lo,hi);
    float sy=(t.top-paving)/hi.y;
    if (!c.canopyClear((fan ? c.palmReach : c.treeReach)[t.stock],p,t.yaw,t.width,sy)) return;
    Vec3 base{p.x,paving,p.z};
    auto put=[&](int lod,float from,float to) {
      sc.objects.push_back({ids[lod],base,t.yaw,{t.width,sy,t.width},t.tint,from,to});
    };
    put(0,0,fan ? 43 : 36);
    put(1,fan ? 38 : 31,145);
    put(2,135,680);
    float radius=fan ? .26f : 1.1f*c.kit.treeSpec[t.stock].trunkR;
    c.solids.push_back({base,radius*t.width,fan ? LandscapeSolidKind::PalmTrunk : LandscapeSolidKind::Trunk});
    if (fan) ++c.st.palms; else ++c.st.trees;
  };
  // Q_1644 and Q_1690 separate the two stems at the back of each walk.
  // Stagger the front fans against the lower round crowns in Q_0478.
  constexpr Plant palms[]={
    {{131.00f,64.60f},8.95f,.54f,3.927f,2,{1.12f,1.07f,.94f}},
    {{130.43f,61.85f},7.65f,.54f,1.963f,3,{1.09f,1.05f,.90f}},
    {{128.40f,66.03f},8.28f,.61f,2.83f,3,{1.05f,1.02f,.93f}},
    {{129.05f,69.10f},7.78f,.65f, .32f,2,{1.08f,1.04f,.92f}},
    {{154.97f,64.06f},7.65f,.59f,3.142f,3,{1.02f,1.03f,.96f}},
    {{153.46f,66.48f},8.95f,.64f,1.963f,2,{1.06f,1.03f,.92f}},
    {{154.698f,70.015f},8.48f,.65f,5.81f,2,{1.13f,1.07f,.93f}},
    {{154.36f,73.90f},7.72f,.55f,4.10f,3,{1.07f,1.03f,.94f}}
  };
  constexpr Plant figs[]={
    {{125.44f,61.54f},5.68f,.87f,1.05f,5,{.79f,.88f,.78f}},
    {{125.02f,67.81f},5.39f,.84f,3.53f,4,{.83f,.89f,.79f}},
    {{158.70f,67.10f},5.95f,.82f,5.49f,6,{.82f,.91f,.86f}},
    {{157.40f,73.70f},5.75f,.89f,2.82f,5,{.78f,.89f,.80f}}
  };
  for (auto t:palms) plant(t,true);
  for (auto t:figs) plant(t,false);
}
} // namespace alhambra
