// Sign and roadside fitting templates (Signs worker). Local frame: ground at y=0, face towards +z. See Signs.hpp.
#include "Geo.hpp"
#include "BoulevardSigns.hpp"
#include "EastSpeed.hpp"
#include "GewanSplitter.hpp"
#include "MarinaGate.hpp"
#include "MedinaHeads.hpp"
#include "ParkMarker.hpp"
#include "ParkTow.hpp"
#include "FashtPanel.hpp"
#include "SafliyaArch.hpp"
#define PEARL_ENTRYPOSTS_MESH
#include "EntryPosts.hpp"
#include "Signs.hpp"
#include "SignsAtlas.hpp"
#include "TeatroPosts.hpp"
#include "VivaPointers.hpp"
#include <cmath>
#include <cstdlib>
#include <cstring>
namespace pearl::signs {
namespace {
constexpr float kPi = 3.14159265f;
const Color kBlackPaint{0.045f, 0.045f, 0.05f}, kGalv{0.86f, 0.87f, 0.88f}, kBack{0.80f, 0.81f, 0.82f}, kWhite{0.94f, 0.94f, 0.92f};
const Color kRed{0.78f, 0.07f, 0.12f}, kAmber{0.95f, 0.56f, 0.05f};

const AtlasPanel* findPanel(const std::string& n) {
  for (const AtlasPanel& p : kAtlas) if (n == p.name) return &p;
  return nullptr;
}
// Pixel (px,py inside the panel) -> atlas UV (u = 2 + x/size, v = y/size).
void uvPx(const AtlasPanel& p, float px, float py, float& u, float& v) { u = 2.f + (float(p.x) + px) / kAtlasSize; v = (float(p.y) + py) / kAtlasSize; }

// Solid (untextured) sign colour: Material Sign with u = v = 0.5 (CONTRACT: untextured Sign stays in [0,1]).
void solidTri(Geo& g, Vec3 a, Vec3 b, Vec3 c, Color col, Vec3 n) {
  uint32_t i0 = g.vtx(a, n, .5f, .5f, col, Sign), i1 = g.vtx(b, n, .5f, .5f, col, Sign), i2 = g.vtx(c, n, .5f, .5f, col, Sign);
  g.tri3(i0, i1, i2);
}
// Textured quad (text panel): centre, right axis, up axis (right x up = normal toward the viewer), size, atlas panel.
void texQuad(Geo& g, Vec3 c, Vec3 right, Vec3 up, float w, float h, const AtlasPanel& p, bool mirrorU = false, float inset = 4.f) {
  Vec3 n = unit(cross(right, up)), r = right * (w * 0.5f), u = up * (h * 0.5f);
  float u0, v0, u1, v1;
  uvPx(p, inset, inset, u0, v0); uvPx(p, float(p.w) - inset, float(p.h) - inset, u1, v1);
  if (mirrorU) std::swap(u0, u1);
  const float uv[4][2] = {{u0, v1}, {u1, v1}, {u1, v0}, {u0, v0}};
  g.face(c - r - u, c + r - u, c + r + u, c - r + u, n, uv, Color{1, 1, 1}, Sign);
}
// Textured triangle sign facing +z in the plane z=zf, apex up (warning) with side S. Base y0.
void texTriangle(Geo& g, const AtlasPanel& p, float x, float y0, float S, float zf) {
  float k = S / (2 * kTriHalf), H = (kTriBaseY - kTriApexY) * k, cx = float(p.w) * 0.5f;
  Vec3 n{0, 0, 1}, bl{x - S / 2, y0, zf}, br{x + S / 2, y0, zf}, ap{x, y0 + H, zf};
  float ul, vl, ur, vr, ua, va;
  uvPx(p, cx - kTriHalf + 1.5f, kTriBaseY - 1.5f, ul, vl); uvPx(p, cx + kTriHalf - 1.5f, kTriBaseY - 1.5f, ur, vr); uvPx(p, cx, kTriApexY + 3.f, ua, va);
  uint32_t a = g.vtx(bl, n, ul, vl, Color{1, 1, 1}, Sign), b = g.vtx(br, n, ur, vr, Color{1, 1, 1}, Sign), c = g.vtx(ap, n, ua, va, Color{1, 1, 1}, Sign);
  g.tri3(a, b, c);
}
// Textured regular n-gon / disc facing +z. The tile's own circle (radius = half width, less 2 px) maps onto the polygon.
void texDisc(Geo& g, const AtlasPanel& p, Vec3 c, float R, int sides, float phase) {
  Vec3 n{0, 0, 1};
  float cu, cv; uvPx(p, p.w * 0.5f, p.h * 0.5f, cu, cv);
  uint32_t ic = g.vtx(c, n, cu, cv, Color{1, 1, 1}, Sign), prev = 0;
  float rpx = p.w * 0.5f - 2.f;
  for (int k = 0; k <= sides; k++) {
    float t = phase + 2 * kPi * float(k % sides) / float(sides);
    float u, v; uvPx(p, p.w * 0.5f + rpx * std::cos(t), p.h * 0.5f - rpx * std::sin(t), u, v);
    uint32_t i = g.vtx(c + Vec3{R * std::cos(t), R * std::sin(t), 0}, n, u, v, Color{1, 1, 1}, Sign);
    if (k) g.tri3(ic, prev, i);
    prev = i;
  }
}
void backDisc(Geo& g, Vec3 c, float R, int sides, Color col) { g.disc(c, R, Vec3{0, 0, -1}, col, Metal, sides); }
void post(Geo& g, float x, float z, float h, float r, Color col, Material m = Paint) {
  g.tube({x, -0.15f, z}, {x, h, z}, r, col, m, 10);
  g.cone({x, -0.15f, z}, {x, 0.32f, z}, r * 2.0f, r * 1.12f, col, m, 10);                 // flared base
  g.torus({x, 0.34f, z}, {0, 1, 0}, r * 1.35f, r * 0.34f, col, m, 10, 5);                   // collar
}
float num(const std::string& s, size_t from) { return float(std::atof(s.c_str() + from)); }

// ---- individual templates -------------------------------------------------------------------------------------------
void pedPost(Geo& g, bool lamp) {
  const AtlasPanel& p = *findPanel("warn_ped");
  float S = 1.0f, y0 = 2.15f, H = S * 0.866f;
  post(g, 0, -0.05f, y0 + H * 0.55f, 0.05f, kBlackPaint);
  texTriangle(g, p, 0, y0, S, 0.0f);
  solidTri(g, {-S / 2, y0, -0.014f}, {0, y0 + H, -0.014f}, {S / 2, y0, -0.014f}, kBack, {0, 0, -1});   // plain back
  for (int e = 0; e < 3; e++) {   // sheet-metal rim so the sign has thickness
    Vec3 pts[3] = {{-S / 2, y0, 0}, {S / 2, y0, 0}, {0, y0 + H, 0}};
    Vec3 a = pts[e], b = pts[(e + 1) % 3];
    Vec3 d = unit(b - a), nrm = {d.y, -d.x, 0};
    g.quad(a, b, b + Vec3{0, 0, -0.014f}, a + Vec3{0, 0, -0.014f}, kBack, Metal);
    (void)nrm;
  }
  if (lamp) {   // black signal head with one amber lens, hood above it (q294, q310)
    g.box({0, 1.66f, 0.02f}, {0.30f, 0.56f, 0.17f}, kBlackPaint, Paint);
    g.box({0, 1.96f, 0.11f}, {0.26f, 0.03f, 0.13f}, kBlackPaint, Paint);                       // visor
    g.disc({0, 1.79f, 0.1065f}, 0.095f, {0, 0, 1}, kAmber, Lamp, 20);
    g.disc({0, 1.79f, 0.1055f}, 0.112f, {0, 0, 1}, kBlackPaint, Paint, 20);                    // bezel
    g.disc({0, 1.52f, 0.1065f}, 0.06f, {0, 0, 1}, Color{0.10f, 0.07f, 0.03f}, Paint, 12);      // dead lower lens
    g.box({0, 1.66f, -0.045f}, {0.14f, 0.5f, 0.05f}, kBlackPaint, Paint);                      // clamp to the post
  }
}
void roundPost(Geo& g) {
  const AtlasPanel& p = *findPanel("warn_round");
  float S = 0.9f, y0 = 2.0f, H = S * 0.866f;
  post(g, 0, -0.05f, y0 + H * 0.5f, 0.04f, kGalv, Metal);
  texTriangle(g, p, 0, y0, S, 0.0f);
  solidTri(g, {-S / 2, y0, -0.014f}, {0, y0 + H, -0.014f}, {S / 2, y0, -0.014f}, kBack, {0, 0, -1});
}
namespace park {
using namespace parkmarker;
using Loop = std::vector<geo_detail::D2>;
constexpr Vec3 up{0,1,0}, front{0,0,1};
constexpr Color iron{.105f,.114f,.119f}, blue{.028f,.308f,.692f};

// Cut the lettering, stripe and pictogram into the face. All inks share one
// depth, including the small blue counter in the unit, even at grazing angles.
void print(Geo& g, const Loop& outline, Color colour, const std::vector<Loop>& holes={}) {
  Loop pts=outline;
  std::vector<size_t> cuts;
  for (const auto& h:holes) {
    cuts.push_back(pts.size());
    pts.insert(pts.end(),h.begin(),h.end());
  }
  uint32_t base=uint32_t(g.m.v.size());
  for (auto p:pts) g.vtx({float(p.x),float(p.y),face},front,.5f,.5f,colour,Sign);
  for (auto i:geo_detail::earClip(pts,outline.size(),cuts)) g.m.i.push_back(base+i);
}
void backing(Geo& g, const Loop& sheet) {
  constexpr float rear=face-.022f;
  auto at = [](geo_detail::D2 p) { return Vec3{float(p.x),float(p.y),rear}; };
  for (size_t i=0; i<sheet.size(); ++i) {
    Vec3 a=at(sheet[i]), b=at(sheet[(i+1)%sheet.size()]);
    g.quad(a,b,b+front*.022f,a+front*.022f,iron,Metal);
    if (i>0 && i+1<sheet.size()) g.tri(at(sheet.front()),b,a,kBack,Metal);
  }
}
geo_detail::D2 radial(double x, double y, double r, double degrees) {
  double a=degrees*kPi/180.;
  return {x+r*std::cos(a),y+r*std::sin(a)};
}
void arc(Loop& loop, double x, double y, double r, int start, int span, int n) {
  for (int i=0; i<=n; ++i) loop.push_back(radial(x,y,r,start+span*double(i)/n));
}
void countdown(Geo& g) {
  // Black turned post and spear finial visible above the red edge in Q_4142.
  g.lathe({},up,{{0,-.08f},{.142f,-.08f},{.142f,.055f},{.112f,.085f},{.083f,.155f},
      {.071f,.39f},{.088f,.424f},{.083f,.46f},{.051f,.51f},{.044f,apex+.09f},
      {.057f,apex+.102f},{.057f,apex+.129f},{.039f,apex+.14f},{.049f,apex+.184f},
      {.028f,apex+.239f},{0,finial}},iron,Paint,10);
  for (float y:{panelLow+.21f,panelLow+1.29f,apex-.60f,apex-.32f})
    g.box({0,y,.048f},{y<apex-.7f ? .54f:.29f,.045f,.044f},{.42f,.45f,.46f},Metal);

  const float high=panelLow+1.5f;
  auto rectangle = [&](double radius) {
    Loop q;
    arc(q,-.33,panelLow+.045,radius,180,90,3);
    arc(q, .33,panelLow+.045,radius,270,90,3);
    arc(q, .33,high-.045,radius,0,90,3);
    arc(q,-.33,high-.045,radius,90,90,3);
    return q;
  };
  Loop rim=rectangle(.045), field=rectangle(.019);
  backing(g,rim);
  print(g,rim,kWhite,{field});
  // Only ١٠٠ م. From the driver's left: isolated meem, one, two tilted dots.
  Loop meem{{-.241,high-.251},{-.219,high-.179},{-.203,high-.162},{-.179,high-.158},
            {-.154,high-.167},{-.114,high-.212},{-.121,high-.246},{-.215,high-.248},
            {-.218,high-.329},{-.225,high-.357},{-.232,high-.350},{-.244,high-.284}};
  Loop counter{{-.207,high-.215},{-.195,high-.196},{-.179,high-.197},{-.154,high-.214}};
  Loop one{{.013,high-.102},{.025,high-.067},{.035,high-.075},{.067,high-.158},
           {.071,high-.195},{.063,high-.236},{.055,high-.211},{.041,high-.163}};
  auto zero = [&](double x) {
    return Loop{{x-.022,high-.123},{x+.032,high-.139},{x+.022,high-.182},{x-.032,high-.166}};
  };
  Loop stripe{{-.286,panelLow+.273},{-.237,panelLow+.184},
              {.288,panelLow+.463},{.239,panelLow+.552}};
  std::vector<Loop> marks{meem,one,zero(.132),zero(.225),stripe};
  print(g,field,blue,marks);
  print(g,meem,kWhite,{counter});
  print(g,counter,blue);
  for (size_t i=1; i<marks.size(); ++i) print(g,marks[i],kWhite);

  // The photographed warning is shallower than the generic atlas triangle,
  // with radiused outside corners and a much wider red band at the base.
  const float low=apex-.76f;
  auto triangle = [&](double radius) {
    Loop q;
    arc(q,-.396,low+.054,radius,150,120,4);
    arc(q, .396,low+.054,radius,270,120,4);
    arc(q,0,apex-.054,radius,30,120,4);
    return q;
  };
  Loop warning=triangle(.054), red=triangle(.049);
  Loop white{{-.342,low+.091},{.342,low+.091},{0,apex-.107}};
  backing(g,warning);
  print(g,warning,iron,{red});
  print(g,red,{.827f,.042f,.13f},{white});
  std::vector<Loop> arrows;
  for (int a:{-17,103,223}) {
    Loop q;
    arc(q,0,low+.29,.172,a,84,7);
    q.push_back(radial(0,low+.29,.182,a+84));
    q.push_back(radial(0,low+.29,.143,a+104));
    q.push_back(radial(0,low+.29,.104,a+84));
    arc(q,0,low+.29,.114,a+84,-84,7);
    q.push_back(radial(0,low+.29,.143,a+7));
    print(g,q,kBlackPaint);
    arrows.push_back(q);
  }
  print(g,white,kWhite,arrows);
}

void screen(Geo& g) {
  constexpr Color olive{.365f,.411f,.272f}, rail{.19f,.21f,.192f}, yellow{.986f,.738f,.086f};
  // The bank by the drive drops from turf onto the lower paving datum.
  // Run the skirt under both surfaces. Close each fold to the same ridge
  // and underside so the enclosure also holds up from above and behind.
  constexpr Vec3 ridge{1.26f,2.88f,-3.5f}, foot{1.26f,-.105f,-3.5f};
  for (size_t i=0; i<wrap.size(); ++i) {
    Vec3 a=wrap[i].top, b=wrap[(i+1)%wrap.size()].top;
    Vec3 outward=unit(cross(up,b-a)), across=cross(outward,up);
    int bays=wrap[i].bays;
    float width=length(b-a);
    for (int bay=0; bay<bays; ++bay) {
      float bias=std::sin(7.f*i+2.37f*bay);
      constexpr int rows=6;
      uint32_t prev=0;
      for (float t:{0.f,.035f,.26f,.5f,.76f,.965f,1.f}) {
        float f=(bay+t)/bays, slack=4*t*(1-t);
        Vec3 q=f==1 ? b : a+(b-a)*f;
        q.y-=(.029f+.006f*bias)*slack;
        // Doubled hems, a slight belly between fixings and a narrow seam.
        float height[rows]={foot.y,.085f,.78f,2.19f,q.y-.041f,q.y};
        float bow[rows]={0,.006f,.024f+.007f*bias,.014f,.006f,0};
        float shade[rows]={.67f,.83f,.974f,1.f,1.034f,.933f};
        uint32_t col=uint32_t(g.m.v.size());
        for (int row=0; row<rows; ++row) {
          Vec3 v=Vec3{q.x,height[row],q.z}+outward*(bow[row]*slack);
          float light=shade[row]*(slack==0 ? .904f : 1.f+.023f*bias+.013f*std::sin(13*t+row));
          Vec3 n=unit(outward-across*(bow[row]*4*(1-2*t)*bays/width));
          auto k=g.vtx(v,n,f*width,height[row],olive*light,Cloth);
          if (t>0 && row) g.quad4(prev+row-1,prev+row,k,k-1);
        }
        if (t>0) {
          g.tri(ridge,q,g.m.v[prev+rows-1].p,olive*.89f,Cloth);
          g.tri(foot,g.m.v[prev].p,g.m.v[col].p,olive*.63f,Cloth);
        }
        prev=col;
      }
    }
  }

  // A low tubular stay follows the chamfer, with both ends set in the lawn.
  Vec3 railA{-.085f,.684f,-1.17f}, bend{-.136f,.684f,.026f};
  Vec3 bend2{.646f,.684f,1.755f}, railC{1.884f,.684f,2.027f};
  g.pipe({railA,bend,bend2,railC},.037f,rail,Metal,8);
  for (Vec3 v:{railA,bend,bend2,railC}) g.tube({v.x,-.09f,v.z},v,.032f,rail,Metal,6);

  // Two yellow box-section uprights with inward raking straps, Q_4148.
  auto spar = [&](Vec3 top, Vec3 rake) {
    Vec3 root{top.x,2.72f,top.z};
    g.beam(root,top,.074f,.069f,yellow,Paint);
    g.beam(root+rake,top-up*.068f,.043f,.047f,yellow,Paint);
  };
  spar({.381f,3.908f-grass,-7.887f},{.40f,0,.48f});
  spar({2.025f,3.731f-grass,-1.115f},{-.38f,0,-.41f});
}
} // namespace park
// Same 22 mm enamelled sheet and flush inlay as the park countdown.
void boulevardPost(Geo& g,const std::string& key) {
  namespace bs=boulevardsigns;
  bs::standard(g,key);
  auto panel=key==bs::limit ? bs::dualLimit() : bs::warning(key==bs::left);
  park::backing(g,panel.edge);
  park::print(g,panel.edge,park::iron,{panel.rim});
  park::print(g,panel.rim,{.87f,.04f,.095f},{panel.field});
  std::vector<bs::Loop> outlines;
  for (const auto& mark:panel.marks) {
    park::print(g,mark.outline,kBlackPaint,mark.holes);
    for (const auto& opening:mark.holes) park::print(g,opening,kWhite);
    outlines.push_back(mark.outline);
  }
  park::print(g,panel.field,kWhite,outlines);
}
// Drive 23 Q_8664: the 0.92 m 80 / 60 disc on a black cast standard, the
// dark back of a plate facing the other carriageway, a white and dark
// roadside column and two striped pins. See docs/EastSpeed.md.
namespace east {
namespace es=eastspeed;
namespace bs=boulevardsigns;
constexpr Color iron{.05f,.052f,.058f}, strap{.34f,.38f,.42f}, plate{.075f,.08f,.085f}, rim{.14f,.15f,.155f};
constexpr Color white{.92f,.92f,.9f}, yellow{.95f,.74f,.05f}, housing{.09f,.095f,.1f}, lens{.06f,.07f,.1f};

// The Q_8004 plate has the same layout (car beside 80 over lorry beside
// 60). Scale it about its centre to the measured 0.92 m and raise it.
bs::Loop fit(bs::Loop q) {
  const double k=double(es::radius)/bs::radius;
  for (auto& v:q) { v.x*=k; v.y=(v.y-bs::centre)*k+es::centre; }
  return q;
}
void disc(Geo& g) {
  const float c=es::centre, top=c+es::radius;
  // Flared cast foot, ring, fluted lower shaft, turned collar, slim column, acorn finial.
  g.lathe({},{0,1,0},{{0,-.04f},{es::foot,-.04f},{es::foot,.035f},{.15f,.085f},{.118f,.13f},
      {.096f,.19f},{.082f,.30f},{.096f,.335f},{.074f,.37f},{.068f,.56f},{.088f,.60f},{.064f,.66f},
      {.039f,.75f},{.039f,top+.02f},{.052f,top+.045f},{.03f,top+.085f},{.037f,top+.14f},{.016f,top+.23f},
      {0,es::finial}},iron,Paint,10);
  for (float h:{c-.17f,c+.17f}) g.box({0,h,.045f},{h>c ? .22f : .40f,.04f,.038f},strap,Metal);
  auto panel=bs::dualLimit();
  bs::Loop edge=fit(panel.edge), ring=fit(panel.rim), field=fit(panel.field);
  park::backing(g,edge);
  park::print(g,edge,park::iron,{ring});
  park::print(g,ring,{.87f,.04f,.095f},{field});
  std::vector<bs::Loop> outlines;
  for (const auto& mark:panel.marks) {
    bs::Loop outline=fit(mark.outline);
    std::vector<bs::Loop> holes;
    for (const auto& h:mark.holes) holes.push_back(fit(h));
    park::print(g,outline,kBlackPaint,holes);
    for (const auto& opening:holes) park::print(g,opening,kWhite);
    outlines.push_back(outline);
  }
  park::print(g,field,kWhite,outlines);
  // Dark plate behind the standard, seen from the east as a framed back.
  const float y=es::plateY, w=es::plateW, h=es::plateH;
  g.box({0,y,-.06f},{w,h,.02f},plate,Paint);
  for (float s:{-1.f,1.f}) {
    // Inset 1 mm so no frame face shares a plane with the plate edge.
    g.box({0,y+s*(h*.5f-.016f),-.047f},{w-.002f,.03f,.01f},rim,Paint);
    g.box({s*(w*.5f-.016f),y,-.047f},{.03f,h-.064f,.01f},rim,Paint);
    g.box({0,y+s*.12f,-.036f},{.10f,.04f,.032f},strap,Metal);
  }
}
void column(Geo& g) {
  std::vector<Vec3> ring;
  for (int i=0;i<=10;++i) {
    float a=kPi*float(i)/10.f;
    ring.push_back({es::columnHalfW*std::cos(a),0,es::columnFront*std::sin(a)});
  }
  ring.push_back({-es::columnHalfW,0,-es::columnBack});
  ring.push_back({es::columnHalfW,0,-es::columnBack});
  g.prism(ring,{},-.04f,es::columnH+.04f,iron,Paint);
  std::vector<Vec3> lid;
  for (Vec3 p:ring) lid.push_back(p*1.04f);
  g.prism(lid,{},es::columnH,.02f,iron,Paint);
  // White side panels from the plinth to just under the cap.
  for (float s:{-1.f,1.f})
    g.box({s*(es::columnHalfW+.004f),1.86f,-.105f},{.016f,2.40f,.21f},white,Paint);
  // Two dark housings and a slotted grille on the face to oncoming traffic.
  g.box({0,2.52f,.19f},{.17f,.15f,.07f},housing,Paint);
  g.disc({0,2.52f,.2255f},.035f,{0,0,1},lens,Glass,12);
  g.box({0,2.08f,.185f},{.20f,.15f,.07f},housing,Paint);
  g.quad({-.08f,2.03f,.2205f},{.08f,2.03f,.2205f},{.08f,2.13f,.2205f},{-.08f,2.13f,.2205f},lens,Glass);
  for (int i=0;i<4;++i) g.box({-.045f+.03f*float(i),2.95f,.195f},{.012f,.12f,.02f},kBlackPaint,Paint);
}
void pin(Geo& g) {
  const float r=es::pinR;
  const float bands[]={-.03f,.24f,.38f,.54f,.68f,.84f};
  for (int i=0;i+1<6;++i)
    g.lathe({},{0,1,0},{{r,bands[i]},{r,bands[i+1]}},i%2 ? kBlackPaint : yellow,Paint,12);
  g.lathe({},{0,1,0},{{r,.84f},{r,.93f},{.085f,.97f},{.05f,.993f},{0,es::pinH}},kBlackPaint,Paint,12);
}
void model(Geo& g,const std::string& key) {
  if (key==es::disc) disc(g);
  else if (key==es::column) column(g);
  else pin(g);
}
}  // namespace east
// Street 100, Beach Centrale (Q_9102 to Q_9114): the small black cast post
// with its fluted plinth, bulb and finial, the 0.63 m blue no-parking disc
// with one red rising stroke, the cream bilingual panel and the white tow
// plaque. Faces look along +z at the eastbound driver. See docs/ParkTow.md.
namespace tow {
namespace pt=parktow;
constexpr Color iron{.035f,.036f,.04f}, backing{.06f,.062f,.066f};
constexpr Color red{.80f,.06f,.09f}, blue{.04f,.20f,.62f};
// Sixteen shallow flutes on a tapering cast plinth, outward normals.
void fluted(Geo& g,float y0,float y1,float r0,float r1) {
  constexpr int n=32;
  auto at=[&](int k,float y,float r) {
    float a=2*kPi*float(k)/n, s=(k%2) ? .88f : 1.f;
    return Vec3{r*s*std::cos(a),y,r*s*std::sin(a)};
  };
  for (int k=0;k<n;++k)
    g.quad(at(k+1,y0,r0),at(k,y0,r0),at(k,y1,r1),at(k+1,y1,r1),iron,Paint);
}
void flatDisc(Geo& g,Vec3 c,float r,Color colour,float z) {
  auto start=g.mark();
  g.disc({c.x,c.y,z},r,{0,0,1},colour,Sign,48);
  for (size_t i=start.v;i<g.m.v.size();++i) g.m.v[i].u=g.m.v[i].v=.5f;
}
void model(Geo& g) {
  const float c=pt::centre, top=c+pt::discR;
  // Cast standard: foot ring, fluted plinth, collar, bulb, slim shaft, finial.
  g.lathe({},{0,1,0},{{0,-.03f},{pt::foot,-.03f},{pt::foot,.02f}},iron,Paint,32);
  fluted(g,.02f,.30f,.145f,.072f);
  g.lathe({},{0,1,0},{{.072f,.30f},{.088f,.32f},{.088f,.345f},{.06f,.37f},{.075f,.43f},{.088f,.50f},{.08f,.56f},
      {.055f,.61f},{.046f,.64f},{.058f,.66f},{.058f,.685f},{pt::shaftR,.70f},{pt::shaftR,top+.015f},{.052f,top+.03f},
      {.052f,top+.05f},{.03f,top+.065f},{.034f,top+.09f},{.022f,top+.13f},{0,pt::finial}},iron,Paint,16);
  // Disc: dark back and rolled edge, red field, blue centre, one rising stroke.
  const float z=pt::face;
  g.tube({0,c,z-.008f},{0,c,z-.0005f},pt::discR,backing,Metal,48);
  flatDisc(g,{0,c,0},pt::discR,red,z);
  flatDisc(g,{0,c,0},pt::discR*.77f,blue,z+.0015f);
  {
    const float h=pt::discR*.77f*.985f, w=.072f*.5f;    // lower left to upper right, seen from the road
    Vec3 d=Vec3{1,1,0}*(1/std::sqrt(2.f)), n{-d.y,d.x,0};
    Vec3 a=Vec3{0,c,z+.003f}-d*h, b=Vec3{0,c,z+.003f}+d*h;
    // Square ends stay inside the blue field: corner radius sqrt(h*h+w*w) < 0.77 R.
    g.quadUV(a-n*w,b-n*w,b+n*w,a+n*w,red,Sign,.5f,.5f,.5f,.5f);
  }
  for (float h:{c-.13f,c+.13f}) g.box({0,h,.024f},{.10f,.035f,.02f},backing,Metal);
  // Cream bilingual panel and white tow plaque on black plates, clamped to the shaft.
  struct Board { const char* panel; float w,y; };
  for (Board b:{Board{"tow_no_parking",pt::panelW,pt::panelY},Board{"tow_plaque",pt::plaqueW,pt::plaqueY}}) {
    const AtlasPanel* p=findPanel(b.panel);
    if (!p) continue;
    float h=b.w*float(p->h)/float(p->w);
    g.box({0,b.y,.034f},{b.w+.012f,h+.012f,.016f},backing,Metal);
    texQuad(g,{0,b.y,.0435f},{1,0,0},{0,1,0},b.w,h,*p);
    for (float s:{-1.f,1.f}) g.box({0,b.y+s*h*.3f,.017f},{.11f,.03f,.014f},backing,Metal);
  }
}
}  // namespace tow
void yieldPost(Geo& g) {
  float S = 0.9f, H = S * 0.866f, top = 2.55f, bot = top - H;
  post(g, 0, -0.05f, top - 0.18f, 0.04f, kGalv, Metal);
  solidTri(g, {0, bot, 0.0f}, {S / 2, top, 0.0f}, {-S / 2, top, 0.0f}, kRed, {0, 0, 1});
  float k = 0.56f; Vec3 c{0, bot + H * 2 / 3.f, 0};
  auto sc = [&](Vec3 q) { return Vec3{c.x + (q.x - c.x) * k, c.y + (q.y - c.y) * k, 0.006f}; };
  solidTri(g, sc({0, bot, 0}), sc({S / 2, top, 0}), sc({-S / 2, top, 0}), kWhite, {0, 0, 1});
  solidTri(g, {0, bot, -0.014f}, {-S / 2, top, -0.014f}, {S / 2, top, -0.014f}, kBack, {0, 0, -1});
}
void discPost(Geo& g, const std::string& panel, float D, float h, Color postCol, Material pm) {
  const AtlasPanel& p = *findPanel(panel);
  post(g, 0, -0.05f, h - D * 0.45f, 0.045f, postCol, pm);
  texDisc(g, p, {0, h, 0}, D * 0.5f, 40, 0);
  backDisc(g, {0, h, -0.014f}, D * 0.5f, 40, kBack);
  g.tube({0, h - D * 0.5f - 0.01f, -0.014f}, {0, h + D * 0.5f + 0.01f, -0.014f}, 0.012f, kBack, Metal, 6);
}
void bladePost(Geo& g, const std::string& panel) {
  const AtlasPanel& p = *findPanel(panel);
  float W = 1.02f, H = W * float(p.h) / float(p.w), y = 2.55f;
  post(g, 0, -0.06f, y + H * 0.5f + 0.1f, 0.045f, kBlackPaint);
  g.box({0, y, -0.02f}, {W + 0.04f, H + 0.04f, 0.028f}, kBack, Metal);                          // plate
  texQuad(g, {0, y, 0.0f}, {1, 0, 0}, {0, 1, 0}, W, H, p);                                    // front
  texQuad(g, {0, y, -0.0405f}, {-1, 0, 0}, {0, 1, 0}, W, H, p);                               // back reads correctly from behind
  g.box({0, y + H * 0.5f - 0.03f, -0.06f}, {0.1f, 0.06f, 0.04f}, kBlackPaint, Paint);
  g.box({0, y - H * 0.5f + 0.03f, -0.06f}, {0.1f, 0.06f, 0.04f}, kBlackPaint, Paint);
}
void arrowPost(Geo& g, const std::string& panel) { discPost(g, panel, 0.65f, 2.3f, kGalv, Metal); }

namespace gewan {
// Face artwork in the driver's XY plane. Keep it on Sign's untextured
// path, including the narrow strokes, so it gets the same sampling as 30.
constexpr Vec3 front{0,0,1};
constexpr Color ink{.035f,.037f,.05f}, red{.84f,.055f,.075f}, blue{.025f,.16f,.69f};
constexpr Color silver{.66f,.70f,.74f}, steel{.34f,.38f,.42f}, yellow{1.f,.745f,.022f};
void shape(Geo& g, Vec3 c, Color colour, std::initializer_list<GeoPt> outline) {
  std::vector<Vec3> ring;
  uint32_t base = uint32_t(g.m.v.size());
  for (auto [x,y] : outline) {
    ring.push_back({x,0,-y});
    g.vtx(c+Vec3{x,y,0},front,.5f,.5f,colour,Sign);
  }
  for (auto i : Geo::triangulate(ring)) g.m.i.push_back(base+i);
}
void circle(Geo& g, Vec3 c, float r, Color colour, int sides = 40) {
  auto start = g.mark();
  g.disc(c,r,front,colour,Sign,sides);
  for (size_t i = start.v; i < g.m.v.size(); ++i) g.m.v[i].u = g.m.v[i].v = .5f;
}
void stroke(Geo& g, Vec3 a, Vec3 b, float width, Color colour) {
  Vec3 d = unit(b-a)*(width*.5f), n{-d.y,d.x,0};
  g.quadUV(a-d-n,b+d-n,b+d+n,a-d+n,colour,Sign,.5f,.5f,.5f,.5f);
}
void legend(Geo& g) {
  // Seven condensed capitals. Coordinates run from baseline 0 to cap 10.
  auto letter = [&](float x, std::initializer_list<GeoPt> path) {
    auto at = [x](GeoPt p) { return Vec3{(x+p.x)*.01f,1.595f+p.y*.01f,.101f}; };
    for (auto i = path.begin()+1; i != path.end(); ++i) stroke(g,at(i[-1]),at(*i),.016f,ink);
  };
  letter(-29,{{0,0},{0,10},{5,0},{5,10}});                                       // N
  letter(-21,{{0,2},{0,8},{1.5,10},{4,10},{5.5,8},{5.5,2},{4,0},{1.5,0},{0,2}});  // O
  letter(-10,{{0,10},{6,10}}); letter(-10,{{3,10},{3,0}});                        // T
  letter(-1,{{0,0},{0,10},{4,10},{5,9},{5,6},{4,5},{0,5}});                       // R
  letter(-1,{{2,5},{5.5,0}});
  letter(7,{{0,10},{0,1.5},{1.5,0},{4,0},{5.5,1.5},{5.5,10}});                   // U
  letter(15.5,{{5,8.5},{4,10},{1.5,10},{0,8.5},{0,1.5},{1.5,0},{4,0},{5,1.5}});   // C
  letter(24,{{0,10},{0,0}}); letter(24,{{0,4},{5,10}}); letter(24,{{2,6},{5,0}}); // K
}
void noTruck(Geo& g, Vec3 c, float radius) {
  circle(g,c,radius,red);
  circle(g,c+front*.003f,radius*.79f,kWhite);
  // Left-facing cab, windscreen, separate box body, chassis and wheels.
  auto start = g.mark();
  shape(g,{0,0,.006f},ink,{{-.65f,-.16f},{-.65f,.025f},{-.54f,.20f},{-.27f,.20f},
                           {-.27f,-.075f},{.65f,-.075f},{.65f,-.16f}});
  shape(g,{0,0,.006f},ink,{{-.22f,-.04f},{.65f,-.04f},{.65f,.31f},{-.22f,.31f}});
  shape(g,{0,0,.009f},kWhite,{{-.59f,.02f},{-.51f,.15f},{-.36f,.15f},{-.36f,.02f}});
  for (float x : {-.46f,.26f,.48f}) {
    circle(g,{x,-.18f,.008f},.102f,ink,12);
    circle(g,{x,-.18f,.011f},.036f,kWhite,8);
  }
  stroke(g,{-.56f,.61f,.014f},{.56f,-.61f,.014f},.145f,red);
  g.transform(start,c,0,0,0,{radius,radius,1});
}
void ironPost(Geo& g) {
  // Turned plinth, mouldings, shaft and tapered bud above the board.
  g.lathe({},{0,1,0},{{0,-.025f},{.145f,-.025f},{.145f,.034f},{.128f,.055f},{.12f,.095f},
      {.092f,.124f},{.078f,.168f},{.066f,.355f},{.082f,.38f},{.082f,.416f},{.061f,.43f},
      {.048f,.49f},{.039f,2.865f},{.056f,2.89f},{.056f,2.92f},{.033f,2.94f},
      {.045f,2.994f},{.032f,3.044f},{0,3.07f}},kBlackPaint,Paint,12);
  for (int i = 0; i < 12; ++i) {
    Vec3 radial = right(i*kPi/6);
    g.beam(radial*.078f+Vec3{0,.157f,0},radial*.066f+Vec3{0,.363f,0},
           .015f,.015f,{.115f,.12f,.135f},Paint);
  }
}
void clamps(Geo& g, float y, float span, float separation) {
  for (float h : {y-separation,y+separation})
    g.box({0,h,.047f},{span,.045f,.04f},steel,Metal);
}
void discBack(Geo& g, float y, float r) {
  clamps(g,y,1.32f*r,.44f*r);
  g.lathe({0,y,0},front,{{0,.066f},{r,.066f},{r,.091f},{r-.009f,.097f}},silver,Metal,40);
}
void island(Geo& g) {
  ironPost(g);
  clamps(g,2.13f,.57f,.52f);
  const std::initializer_list<GeoPt> outline{{-.349f,-.715f},{.349f,-.715f},{.375f,-.689f},{.375f,.689f},
                                              {.349f,.715f},{-.349f,.715f},{-.375f,.689f},{-.375f,-.689f}};
  g.sweep({{0,2.13f,.095f},{0,2.13f,.065f}},outline,silver,Metal,false,true,true);
  shape(g,{0,2.13f,.097f},ink,outline);
  shape(g,{0,2.13f,.099f},kWhite,{{-.351f,-.691f},{.351f,-.691f},{.351f,.691f},{-.351f,.691f}});
  noTruck(g,{0,2.38f,.101f},.321f);
  legend(g);
  discBack(g,1.01f,.31f);
  circle(g,{0,1.01f,.097f},.301f,blue);
  // One joined stem with two complete arrowheads, as in Q_12781.
  shape(g,{0,1.01f,.101f},kWhite,{{-.118f,-.223f},{-.047f,-.223f},{.135f,.012f},{.183f,-.031f},
      {.2f,.132f},{.044f,.105f},{.086f,.06f},{-.047f,-.099f},{-.047f,.11f},
      {.013f,.11f},{-.083f,.243f},{-.179f,.11f},{-.118f,.11f}});
}
void promenade(Geo& g) {
  ironPost(g);
  discBack(g,2.32f,.368f);
  noTruck(g,{0,2.32f,.097f},.359f);
  discBack(g,1.53f,.31f);
  texDisc(g,*findPanel("speed_30"),{0,1.53f,.097f},.301f,40,0);
}
void terminal(Geo& g) {
  // The wall starts at z=0 and occupies |x| <= .16 behind the plate.
  // Leave its coping clear. The last promenade baluster is at z=.081.
  g.box({0,.545f,.03f},{.76f,.54f,.044f},steel,Metal);
  shape(g,{0,.545f,.055f},yellow,{{-.355f,-.225f},{.355f,-.225f},{.355f,.225f},{-.355f,.225f}});
  g.box({0,.034f,.017f},{.32f,.066f,.038f},steel,Metal);
  auto side = g.mark();
  solidTri(g,{.15f,.399f,.059f},{.321f,.545f,.059f},{.15f,.691f,.059f},kWhite,front);
  g.box({.119f,.144f,.026f},{.065f,.329f,.042f},steel,Metal);
  g.box({.119f,.012f,.029f},{.095f,.044f,.055f},silver,Metal);
  // Three pressed ribs in one folded section, tapered against the wall.
  // The open spaces below are separated by short wall-mounted brackets.
  constexpr float run = 1.62f;
  std::vector<GeoPt> fold{{0,-.267f}};
  for (float y : {-.176f,0.f,.176f})
    for (GeoPt p : {GeoPt{.032f,-.082f},{.113f,-.031f},{.113f,.031f},{.032f,.082f}})
      fold.push_back({p.x,p.y+y});
  fold.push_back({0,.267f});
  g.sweep({{.264f,.545f,.02f},{.19f,.545f+run*splitter::railGrade,-run}},
          fold,silver,Metal,false,true,true,15.f);
  for (float s : {.08f,.55f,1.02f,1.5f}) {
    float w = .264f-.074f*s/run-.16f;
    g.box({.16f+w*.5f,.38f+s*splitter::railGrade,-s},{w+.012f,.59f,.075f},steel,Metal);
    g.box({.168f,.38f+s*splitter::railGrade,-s},{.022f,.67f,.126f},silver,Metal);
  }
  g.mirrorCopyX(side);
}
void unitBack(Geo& g) {
  // Only the back and folded hood are visible in the approach sequence.
  g.box({0,.008f,0},{.35f,.048f,.29f},steel,Metal);
  g.tube({0,.02f,0},{0,2.13f,0},.034f,{.88f,.60f,.09f},Paint,10);
  g.tube({0,.035f,0},{0,.31f,0},.046f,{.78f,.49f,.09f},Paint,10);
  g.box({0,2.375f,0},{.52f,.79f,.22f},steel,Metal);
  g.box({0,2.35f,.115f},{.478f,.68f,.022f},{.46f,.47f,.48f},Paint);
  g.box({0,2.76f,-.108f},{.546f,.04f,.46f},ink,Paint);
  for (float side : {-.26f,.26f})
    g.obox({side,2.48f,-.216f},{.024f,.526f,.252f},steel,Metal,0,.16f,0);
}
} // namespace gewan

// Pearl Boulevard portal truss (docs/PortalTruss.md, Q_12720..12730): twin round grey posts each side on a concrete plinth,
// an open rectangular frame of verticals between two pairs of chords with dark lane-signal boxes inset in its lower bay,
// both brown prints raised upright above the frame, a top rail on the right and a caged maintenance ladder outboard of
// the right support. Nothing between the posts is lower than kLow - 0.08 m. Thin members are two-sided strips.
namespace truss {
const Color kSteel{0.64f, 0.66f, 0.68f}, kDark{0.07f, 0.075f, 0.08f}, kLens{0.17f, 0.17f, 0.15f}, kPlinth{0.62f, 0.60f, 0.56f};
constexpr float kPZ = .45f, kPR = .17f, kLow = 5.75f, kTop = 6.9f, kMid = 6.3f;   // stock templates stay under 8.6 m
// Surveyed truss (portalFid36): steel underside 8.05 m, top 10.22 m; prints {centre x, width, height}, left then right.
constexpr float kSurveyLow = 8.05f, kSurveyTop = 10.22f;
constexpr float kSurveyPrint[2][3] = {{-.85f, 5.5f, 3.4f}, {5.15f, 3.8f, 3.5f}};
void strip(Geo& g, Vec3 p0, Vec3 p1, Vec3 n, float w, Color col = kSteel, Material m = Metal) {   // band p0 -> p1 facing n
  Vec3 s = unit(cross(p1 - p0, n)) * (w * .5f); g.quad(p0 - s, p0 + s, p1 + s, p1 - s, col, m);
}
void both(Geo& g, Vec3 p0, Vec3 p1, float w) {   // the same band on the front (+z) and back (-z) faces of the frame
  strip(g, p0 + Vec3{0, 0, kPZ}, p1 + Vec3{0, 0, kPZ}, {0, 0, 1}, w); strip(g, p0 - Vec3{0, 0, kPZ}, p1 - Vec3{0, 0, kPZ}, {0, 0, -1}, w);
}
void pipe(Geo& g, float x, float z, float y0, float y1, float r, int n = 10) {   // smooth round post, open ends (capped by plates)
  uint32_t b0 = uint32_t(g.m.v.size());
  for (int k = 0; k <= n; k++) {
    float a = 2 * kPi * float(k) / float(n); Vec3 nr{std::cos(a), 0, std::sin(a)};
    g.vtx({x + r * nr.x, y0, z + r * nr.z}, nr, float(k) / float(n), y0, kSteel, Metal);
    g.vtx({x + r * nr.x, y1, z + r * nr.z}, nr, float(k) / float(n), y1, kSteel, Metal);
  }
  for (uint32_t k = 0; k < uint32_t(n); k++) g.quad4(b0 + 2 * k + 2, b0 + 2 * k, b0 + 2 * k + 1, b0 + 2 * k + 3);
}
}  // namespace truss
void gantry(Geo& g, float span) {
  using namespace truss;
  const AtlasPanel& pl = *findPanel("gantry_pearl"); const AtlasPanel& pr = *findPanel("gantry_porto");
  const float hx = span * 0.5f;
  // The surveyed span (gantry_233, docs/PortalTruss.md) is the taller filmed truss: steel from 8.05 m to 10.22 m, three
  // full-height lane indicators, a plated underside and the two prints at their measured sizes. Every other span is the
  // stock template, unchanged and under 8.6 m.
  const bool surveyed = std::fabs(span - 23.3f) < .01f;
  const float ch = surveyed ? .2f : .16f;                                   // chord section
  const float yB = surveyed ? kSurveyLow + ch * .5f : kLow, yT = surveyed ? kSurveyTop - ch * .5f : kTop;   // chord centres
  const float seat = surveyed ? kSurveyTop : kTop + .08f;                  // where posts and rails above the frame start
  for (float s : {-1.f, 1.f}) {
    const float x = s * hx; const Vec3 out{s, 0, 0};
    g.box({x, -0.02f, 0}, {1.5f, 0.3f, 1.8f}, kPlinth, Concrete);
    for (float z : {-kPZ, kPZ}) pipe(g, x, z, 0.f, yT + .1f, kPR);
    g.box({x, yT + .14f, 0}, {.5f, .08f, 2 * kPZ + .3f}, kSteel, Metal);                      // cap plate over the pair
    for (float y : {2.2f, 4.4f}) strip(g, {x, y, -kPZ}, {x, y, kPZ}, out, .1f);                // ties between the twin posts
    strip(g, {x, 2.2f, -kPZ}, {x, 4.4f, kPZ}, out, .07f); strip(g, {x, 4.4f, kPZ}, {x, yB, -kPZ}, out, .07f);
  }
  for (float y : {yB, yT}) for (float z : {-kPZ, kPZ}) g.beam({-hx - .3f, y, z}, {hx + .3f, y, z}, ch, ch, kSteel);   // chords
  const int bays = std::max(3, int(std::lround(span / 1.17f)));
  const float vw = surveyed ? .13f : .08f;                                  // verticals read as steel sections on the survey
  for (int k = 1; k < bays; k++) { float x = -hx + span * float(k) / float(bays); both(g, {x, yB + ch * .5f, 0}, {x, yT - ch * .5f, 0}, vw); }
  const float pw[2] = {surveyed ? kSurveyPrint[0][1] : 4.9f, surveyed ? kSurveyPrint[1][1] : 4.9f};
  const float ph[2] = {surveyed ? kSurveyPrint[0][2] : pw[0] * float(pl.h) / float(pl.w), surveyed ? kSurveyPrint[1][2] : pw[1] * float(pr.h) / float(pr.w)};
  const float cx[2] = {surveyed ? kSurveyPrint[0][0] : -std::max(2.6f, .446f * hx), surveyed ? kSurveyPrint[1][0] : std::max(2.6f, .258f * hx)};
  const float base = (surveyed ? kSurveyTop : kTop) + .2f;                  // bottom edge of both prints
  if (surveyed) {
    // Plated underside a hair above the chord soffit, dark under the frame, and three square lane indicators filling the
    // frame between the chords, one over each 3.4 m lane of the 10.2 m carriageway (centre d 0 is local x -0.97).
    g.box({0, kSurveyLow + .035f, 0}, {span - 1.8f, .05f, 2 * kPZ + .1f}, Color{0.33f, 0.34f, 0.36f}, Metal);
    const float yc = (kSurveyLow + kSurveyTop) * .5f, sq = (kSurveyTop - kSurveyLow) - 2 * ch - .06f;
    for (float x : {-4.37f, -.97f, 2.43f}) {
      g.box({x, yc, 0}, {sq, sq, .7f}, kDark, Paint);
      g.quad({x - .55f, yc - .55f, .356f}, {x + .55f, yc - .55f, .356f}, {x + .55f, yc + .55f, .356f}, {x - .55f, yc + .55f, .356f}, kLens, Paint);
    }
  } else {
    both(g, {-hx, kMid, 0}, {hx, kMid, 0}, .06f);                                              // mid rail over the signal bay
    // up to seven lane-signal boxes in the bays nearest the middle of the two prints
    const float xm = (cx[0] + cx[1]) * .5f; std::vector<std::pair<float, float>> bay;
    for (int k = 1; k + 1 < bays; k++) { float x = -hx + span * (float(k) + .5f) / float(bays); bay.push_back({std::fabs(x - xm), x}); }
    std::sort(bay.begin(), bay.end()); bay.resize(std::min<size_t>(bay.size(), 7));
    for (auto [d, x] : bay) {
      (void)d; const float y0 = kLow + .1f, y1 = kMid - .07f, w = .3f, z = .3f;
      g.quad({x - w, y0, z}, {x + w, y0, z}, {x + w, y1, z}, {x - w, y1, z}, kDark, Paint);
      g.quad({x + w, y0, -z}, {x - w, y0, -z}, {x - w, y1, -z}, {x + w, y1, -z}, kDark, Paint);
      strip(g, {x, y0, -z}, {x, y0, z}, {0, -1, 0}, 2 * w, kDark, Paint);
      const float yc = (y0 + y1) * .5f; g.quad({x - .11f, yc - .11f, z + .005f}, {x + .11f, yc - .11f, z + .005f}, {x + .11f, yc + .11f, z + .005f}, {x - .11f, yc + .11f, z + .005f}, kLens, Paint);
    }
  }
  const AtlasPanel* ps[2] = {&pl, &pr};
  for (int i = 0; i < 2; i++) {   // the two existing prints, upright, frontmost, on two posts each above the top chord
    const float cy = base + ph[i] * .5f;
    g.box({cx[i], cy, .58f}, {pw[i] + .1f, ph[i] + .1f, .07f}, Color{0.55f, 0.35f, 0.18f}, Metal);
    texQuad(g, {cx[i], cy, .6165f}, {1, 0, 0}, {0, 1, 0}, pw[i], ph[i], *ps[i], false, 3.f);
    for (float o : {-pw[i] * .4f, pw[i] * .4f}) strip(g, {cx[i] + o, seat, .5f}, {cx[i] + o, cy + ph[i] * .5f - .05f, .5f}, {0, 0, 1}, .09f);
  }
  {   // top rail on the walkway, right of the right print to the right support
    const float x0 = cx[1] - pw[1] * .5f, y0 = seat, top = seat - .08f; const int n = std::max(2, int(std::lround((hx - x0) / 1.2f)));
    for (float y : {top + .55f, top + 1.05f}) strip(g, {x0, y, -.2f}, {hx, y, -.2f}, {0, 0, 1}, .05f);
    for (int k = 0; k <= n; k++) { float x = x0 + (hx - x0) * float(k) / float(n); strip(g, {x, y0, -.2f}, {x, top + 1.08f, -.2f}, {0, 0, 1}, .045f); }
  }
  {   // caged ladder outboard of the right support (plane x = hx + .32, cage out to hx + .95)
    const float xl = hx + .32f, xo = hx + .95f, zl = .2f, zc = .35f, yL = yT + .1f;
    for (float z : {-zl, zl}) strip(g, {xl, .13f, z}, {xl, yL, z}, {0, 0, 1}, .05f);
    for (float y = .45f; y < yL - .1f; y += .45f) strip(g, {xl, y, -zl}, {xl, y, zl}, {1, 0, 0}, .035f);
    for (float y = 2.5f; y < yL; y += 1.f) {
      strip(g, {xo, y, -zc}, {xo, y, zc}, {1, 0, 0}, .05f);
      for (float z : {-zc, zc}) strip(g, {xl, y, z}, {xo, y, z}, {0, 0, z > 0 ? 1.f : -1.f}, .05f);
    }
    strip(g, {xo, 2.5f, 0}, {xo, yL, 0}, {1, 0, 0}, .05f);
    for (float z : {-zc, zc}) strip(g, {xo, 2.5f, z}, {xo, yL, z}, {0, 0, z > 0 ? 1.f : -1.f}, .05f);
  }
}
void shelter(Geo& g) {   // bus shelter, open front towards +z (the carriageway), bench and a bilingual stop sign beside it
  const Color frame{0.24f, 0.25f, 0.27f}, roof{0.30f, 0.33f, 0.36f};
  float W = 3.2f, D = 1.45f, H = 2.5f;
  for (float x : {-W / 2, W / 2}) for (float z : {-D / 2, D / 2}) g.tube({x, 0, z}, {x, H, z}, 0.045f, frame, Metal, 8);
  g.box({0, H + 0.07f, 0.05f}, {W + 0.5f, 0.1f, D + 0.5f}, roof, Metal);
  g.box({0, H + 0.14f, 0.05f}, {W + 0.5f, 0.04f, 0.12f}, kBlackPaint, Paint);
  g.box({0, 1.2f, -D / 2}, {W - 0.1f, 2.1f, 0.03f}, Color{0.55f, 0.72f, 0.78f}, Glass);
  g.box({-W / 2, 1.2f, 0}, {0.03f, 2.1f, D - 0.1f}, Color{0.55f, 0.72f, 0.78f}, Glass);
  g.box({W / 2, 1.2f, 0}, {0.03f, 2.1f, D - 0.1f}, Color{0.55f, 0.72f, 0.78f}, Glass);
  g.box({0, 0.47f, -0.45f}, {2.2f, 0.05f, 0.42f}, Color{0.44f, 0.32f, 0.20f}, Wood);
  for (float x : {-0.95f, 0.95f}) g.box({x, 0.22f, -0.45f}, {0.05f, 0.44f, 0.36f}, frame, Metal);
  g.box({0, -0.05f, 0}, {W + 0.4f, 0.14f, D + 0.4f}, Color{0.62f, 0.60f, 0.56f}, Concrete);     // pad
  const AtlasPanel& bs = *findPanel("bus_stop");
  float x = W / 2 + 0.55f;
  post(g, x, 0.1f, 2.3f, 0.04f, kGalv, Metal);
  float w = 0.6f, h = w * float(bs.h) / float(bs.w);
  g.box({x, 2.4f, 0.075f}, {w + 0.03f, h + 0.03f, 0.025f}, kBack, Metal);
  texQuad(g, {x, 2.4f, 0.0885f}, {1, 0, 0}, {0, 1, 0}, w, h, bs);
}
void signal(Geo& g, int on) {   // lens on: 0 red, 1 amber, 2 green, -1 none
  post(g, 0, -0.05f, 3.35f, 0.06f, kBlackPaint);
  struct L { float y; Color on, off; };
  const L lens[3] = {{2.99f, {0.85f, 0.08f, 0.06f}, {0.20f, 0.03f, 0.03f}}, {2.74f, {0.95f, 0.58f, 0.05f}, {0.22f, 0.13f, 0.02f}}, {2.49f, {0.1f, 0.85f, 0.35f}, {0.03f, 0.16f, 0.07f}}};
  g.box({0, 2.74f, 0.02f}, {0.34f, 0.96f, 0.26f}, kBlackPaint, Paint);
  g.box({0, 2.74f, -0.1f}, {0.5f, 1.1f, 0.03f}, kBlackPaint, Paint);                          // backing board
  for (int i = 0; i < 3; i++) {
    bool lit = i == on;
    g.disc({0, lens[i].y, 0.1505f}, 0.095f, {0, 0, 1}, lit ? lens[i].on : lens[i].off, lit ? Lamp : Paint, 16);
    g.box({0, lens[i].y + 0.105f, 0.19f}, {0.22f, 0.025f, 0.12f}, kBlackPaint, Paint);        // visor
  }
  g.box({0.075f, 1.2f, 0.07f}, {0.13f, 0.18f, 0.06f}, Color{0.85f, 0.75f, 0.1f}, Paint);     // pedestrian push button
}
void stripedArm(Geo& g, Vec3 a, Vec3 b, float seg) {   // red and white barrier arm between two points, alternating segments
  Vec3 d = b - a; float L = length(d); int n = std::max(1, int(std::ceil(L / seg)));
  for (int i = 0; i < n; i++) {
    float t0 = float(i) / n, t1 = float(i + 1) / n;
    g.beam(a + d * t0, a + d * t1, 0.1f, 0.075f, (i & 1) ? kWhite : Color{0.78f, 0.07f, 0.10f}, Paint);
  }
}
void raisedGate(Geo& g, float width) {
  float x0 = width * 0.5f + 0.95f, a = 78.f * kPi / 180.f;
  g.box({x0, 0.55f, 0.1f}, {0.36f, 1.1f, 0.42f}, Color{0.80f, 0.30f, 0.08f}, Paint);
  g.box({x0, 1.12f, 0.1f}, {0.40f, 0.05f, 0.46f}, kBlackPaint, Paint);
  g.box({x0, -0.05f, 0.1f}, {0.7f, 0.12f, 0.8f}, Color{0.62f, 0.60f, 0.56f}, Concrete);
  Vec3 pivot{x0 - 0.2f, 1.0f, 0.2f}, tip = pivot + Vec3{-std::cos(a), std::sin(a), 0} * (width + 1.0f);
  stripedArm(g, pivot, tip, 0.8f);
}

// W_2082. Both cabinets sit beyond the kerb. The two reflector strips and
// the little STOP octagons are clamped directly to the closed booms.
void marinaGate(Geo& g, float width) {
  using namespace marina;
  const Color red{.935f,.146f,.115f}, gasket{.16f,.16f,.15f};
  const float end=motorOffset(width), tip=.085f, root=end-.226f;
  const AtlasPanel& stripe=*findPanel("marina_stripe");
  const int n=std::max(1,int(std::round((root-tip)/.227f)));
  const float repeat=(root-tip)/n;
  for (float side:{-1.f,1.f}) {
    float x=side*end;
    g.box({x,.007f,0},{.455f,.098f,.475f},{.71f,.68f,.62f},Concrete);
    // Folded red enamel, slightly chamfered corners and an aluminium lid.
    auto start=g.mark();
    g.extrude({{x-.166f,0,.202f},{x+.166f,0,.202f},{x+.19f,0,.178f},{x+.19f,0,-.178f},
               {x+.166f,0,-.202f},{x-.166f,0,-.202f},{x-.19f,0,-.178f},{x-.19f,0,.178f}},
              .056f,1.142f,red,Sign);
    for (size_t j=start.v;j<g.m.v.size();++j) g.m.v[j].u=g.m.v[j].v=.5f;
    g.box({x,1.205f,0},{.386f,.014f,.408f},gasket,Paint);
    g.box({x,1.253f,0},{.397f,.082f,.416f},{.77f,.76f,.70f},Metal);
    g.box({x,1.093f,.205f},{.119f,.042f,.009f},{.79f,.66f,.43f},Metal);
    g.box({x-side*.191f,.693f,.094f},{.009f,.09f,.022f},gasket,Paint);
    g.box({x-side*.208f,boomY,0},{.036f,.147f,.129f},gasket,Paint);
    g.box({side*(root+tip)/2,boomY,0},{root-tip,.098f,.076f},kWhite,Metal);
    g.box({side*(root+tip)/2,boomY-.053f,0},{root-tip,.008f,.05f},gasket,Paint);
    g.box({side*(tip-.012f),boomY,0},{.024f,.105f,.08f},kBack,Metal);
    for (int k=0;k<n;++k) {
      float cx=side*(tip+(k+.5f)*repeat);
      texQuad(g,{cx,boomY,.040f},{1,0,0},{0,1,0},repeat,.098f,stripe,side>0);
    }
    Vec3 centre{side*stopOffset(width),boomY,discZ};
    auto rim=g.mark();
    g.tube({0,0,-.016f},{0,0,-.002f},.163f,kBack,Metal,8);
    g.transform(rim,centre,0,0,kPi/8);
    texDisc(g,*findPanel("stop"),centre,.162f,8,kPi/8);
  }
}
void marinaBoard(Geo& g) {
  const Color green{.092f,.207f,.151f}, bronze{.61f,.48f,.305f}, ivory{.97f,.97f,.95f};
  auto mark=g.mark();
  // W_2081: broad stepped feet, turned metal finials and inset corners.
  for (float x:{-.464f,.464f}) {
    g.lathe({x,0,0},{0,1,0},{{.115f,-1.745f},{.115f,-1.613f},{.084f,-1.613f},
        {.084f,-1.58f},{.052f,-1.563f}},bronze,Metal,8);
    g.tube({x,-1.57f,0},{x,.399f,0},.037f,green,Paint,8);
    g.lathe({x,.399f,0},{0,1,0},{{.026f,0},{.011f,.046f},{.018f,.056f},
        {.012f,.09f},{.024f,.11f},{.017f,.131f},{0,.138f}},bronze,Metal,6);
  }
  auto plate=g.mark();
  g.box({0,0,0},{.86f,.786f,.048f},ivory,Sign);
  for (size_t j=plate.v;j<g.m.v.size();++j) g.m.v[j].u=g.m.v[j].v=.5f;
  texQuad(g,{0,0,.026f},{1,0,0},{0,1,0},.79f,.308f,*findPanel("marina_quartier"));
  for (float s:{-1.f,1.f}) {
    g.quad({-.37f,s*.358f-.004f,.026f},{.37f,s*.358f-.004f,.026f},
           {.37f,s*.358f+.004f,.026f},{-.37f,s*.358f+.004f,.026f},green,Paint);
    g.quad({s*.401f-.004f,-.327f,.026f},{s*.401f+.004f,-.327f,.026f},
           {s*.401f+.004f,.327f,.026f},{s*.401f-.004f,.327f,.026f},green,Paint);
    for (float t:{-1.f,1.f}) {
      Vec3 a{s*.401f,t*.326f,.026f}, b{s*.369f,t*.358f,.026f};
      Vec3 edge=unit(cross({0,0,1},b-a))*.0045f;
      g.quad(a-edge,b-edge,b+edge,a+edge,green,Paint);
    }
  }
  g.transform(mark,marina::board);
}

void marinaServices(Geo& g) {
  using namespace marina;
  constexpr Color porcelain{.90f,.90f,.863f}, trim{.73f,.726f,.69f}, cable{.16f,.16f,.15f};
  // Plinth behind the lawn. Keep the service box and pipework outside
  // the existing stone skirt (77 mm) and left pilaster (115 mm).
  g.box({-.60f,.04f,.456f},{1.93f,.36f,.75f},{.759f,.724f,.64f},Concrete);
  for (float x:{-.827f,.026f}) g.box({x,.242f,.408f},{.101f,.044f,.412f},cable,Tyre);
  g.box({-.395f,.659f,.403f},{1.069f,.79f,.422f},porcelain,Paint);
  g.box({-.395f,1.066f,.403f},{1.083f,.024f,.434f},trim,Metal);
  g.box({-.395f,.292f,.616f},{1.06f,.046f,.009f},trim,Paint);
  g.box({-.57f,.66f,.618f},{.584f,.584f,.008f},trim,Paint);
  texQuad(g,fan,{1,0,0},{0,1,0},.564f,.564f,*findPanel("marina_fan"));
  g.lathe(fan,{0,0,1},{{.27f,-.004f},{.27f,.009f},{.257f,.009f}},porcelain,Metal,20);
  g.box({-.064f,.886f,.616f},{.15f,.038f,.009f},{.29f,.34f,.31f},Paint);
  g.box({-.05f,.808f,.616f},{.080f,.018f,.009f},cable,Paint);
  // Narrow return vents are visible through the turn.
  for (int i=0;i<14;++i) {
    float y=.365f+.046f*i;
    g.quad({-.932f,y,.277f},{-.932f,y,.565f},{-.932f,y+.023f,.565f},{-.932f,y+.023f,.277f},cable,Metal);
  }
  g.box({-1.338f,.676f,.271f},{.082f,.912f,.09f},trim,Metal);
  g.box({-1.338f,1.139f,.291f},{.215f,.192f,.153f},porcelain,Paint);
  g.box({-1.338f,1.139f,.373f},{.18f,.157f,.015f},cable,Paint);
  g.pipe({{-1.32f,1.05f,.32f},{-1.265f,.743f,.355f},{-1.212f,.63f,.382f},
          {-1.12f,.59f,.401f},{-.92f,.59f,.401f}},.013f,cable,Tyre,5);
  g.pipe({{-.921f,.535f,.368f},{-1.171f,.535f,.368f},{-1.248f,.484f,.341f},
          {-1.248f,.369f,.201f},{-1.248f,.369f,0}},.025f,trim,Metal,6);
  g.box({notice.x,notice.y,.012f},{.542f,.713f,.024f},porcelain,Paint);
  texQuad(g,notice,{1,0,0},{0,1,0},.53f,.705f,*findPanel("marina_notice"));
}

void marinaParasol(Geo& g) {
  using namespace marina;
  constexpr Color canvas{.98f,.961f,.897f}, rail{.79f,.775f,.707f};
  auto mark=g.mark();
  // A shallow chamfered seat with a gusseted mast socket, sunk into the grass.
  g.extrude({{-.83f,0,.72f},{-.74f,0,.81f},{.74f,0,.81f},{.83f,0,.72f},
             {.83f,0,-.72f},{.74f,0,-.81f},{-.74f,0,-.81f},{-.83f,0,-.72f}},
             -.21f,.21f,{.78f,.74f,.649f},Concrete);
  g.box({0,.013f,0},{.47f,.026f,.47f},rail,Metal);
  g.lathe({0,0,0},{0,1,0},{{.132f,.026f},{.073f,.225f},{.073f,2.066f},
          {.115f,2.077f},{.115f,2.169f},{.052f,2.185f},{.052f,3.751f},{0,3.786f}},canvas,Paint,10);
  for (float s:{-1.f,1.f}) for (float t:{-1.f,1.f})
    g.beam({s*.151f,.036f,t*.151f},{s*.043f,.297f,t*.043f},.022f,.058f,rail,Metal);

  // Eight tensioned gores. The cloth bows in between the ribs and kicks
  // upward along each free edge. The rib tips project just beyond the hem.
  auto spoke=[](int k) {
    float angle=.30f+(k%8)*kPi/4;
    return Vec3{std::cos(angle),0,std::sin(angle)};
  };
  for (int k=0;k<8;++k) {
    Vec3 a=spoke(k), b=spoke(k+1);
    g.beam({0,2.13f,0},a*2.04f+Vec3{0,1.918f,0},.043f,.046f,rail,Paint);
    auto cloth=[&](float u,float r) {
      float bow=4*u*(1-u);
      float y=1.94f+1.77f*std::pow(1-r,1.47f)+.09f*bow*r*r;
      return (a*(1-u)+b*u)*(2.01f*r*(1-.032f*bow))+Vec3{0,y,0};
    };
    // Share the weave normals within a gore, leaving a crease at each seam.
    uint32_t prev[5];
    std::fill_n(prev,5,g.vtx(cloth(.5f,0),unit(a+b+Vec3{0,1.4f,0}),0,0,canvas,Cloth));
    for (int j=1;j<=4;++j) {
      float r=j*.25f;
      uint32_t row[5];
      for (int i=0;i<=4;++i) {
        float u=i*.25f;
        Vec3 du=cloth(u+.01f,r)-cloth(u-.01f,r);
        Vec3 dr=cloth(u,std::min(1.f,r+.01f))-cloth(u,r-.01f);
        row[i]=g.vtx(cloth(u,r),unit(cross(du,dr)),u*r,r,canvas,Cloth);
        if (i) {
          if (j>1) g.tri3(prev[i-1],prev[i],row[i]);
          g.tri3(prev[i-1],row[i],row[i-1]);
        }
      }
      std::copy_n(row,5,prev);
    }
    for (int i=0;i<4;++i) {
      float u=i*.25f,v=(i+1)*.25f;
      Vec3 p=cloth(u,1),q=cloth(v,1),hem{0,-.025f,0};
      g.quad(p,q,q+hem,p+hem,canvas*.91f,Cloth);
    }
  }
  g.transform(mark,shade);
}

void marinaForecourt(Geo& g) {
  auto mark=g.mark();
  marinaBoard(g);
  marinaServices(g);
  marinaParasol(g);
  auto hedge=g.mark();
  g.extrude({{2.38f,0,.85f},{2.49f,0,.96f},{4.62f,0,.96f},{4.73f,0,.85f},
             {4.73f,0,.27f},{2.38f,0,.27f}},-.132f,.767f,{.22f,.344f,.13f},Leaves);
  g.box({4.402f,.21f,-1.02f},{.656f,.684f,2.58f},{.235f,.366f,.144f},Leaves);
  for (size_t j=hedge.v;j<g.m.v.size();++j) {
    g.m.v[j].u=.5f;
    g.m.v[j].v=-65536.f; // solid clipped leaf tile, CONTRACT.md
  }
  g.transform(mark,marina::wallOriginInKit());
}

#include "BlueBooth.hpp"   // twin Abraj arrival booths, booth(Geo&, bool); docs/BlueBooth.md
void flagpole(Geo& g) {
  const AtlasPanel& fl = *findPanel("flag_qatar");
  const Color pole{0.30f, 0.31f, 0.34f};
  g.box({0, 0.1f, 0}, {0.5f, 0.35f, 0.5f}, kBlackPaint, Paint);
  g.cone({0, 0.2f, 0}, {0, 3.5f, 0}, 0.115f, 0.07f, pole, Metal, 12);
  g.cone({0, 3.5f, 0}, {0, 8.0f, 0}, 0.07f, 0.04f, pole, Metal, 12);
  g.sphere({0, 8.06f, 0}, {0.06f, 0.06f, 0.06f}, Color{0.9f, 0.75f, 0.2f}, Chrome, 8, 5);
  g.tube({0, 7.1f, 0}, {0.06f, 7.1f, 0}, 0.012f, kGalv, Metal, 6);
  // cloth: 8 strips with a gentle ripple, 2.0 x 0.8 m, hoist on the pole
  const int N = 8; float L = 2.0f, Hh = 0.8f, y1 = 7.8f;
  float u0, v0, u1, v1; uvPx(fl, 3, 3, u0, v0); uvPx(fl, fl.w - 3.f, fl.h - 3.f, u1, v1);
  for (int side = 0; side < 2; side++) {
    std::vector<uint32_t> top, bot;
    for (int k = 0; k <= N; k++) {
      float t = float(k) / N, x = 0.06f + L * t, z = 0.09f * std::sin(t * 5.0f) * t * (side ? -1.f : 1.f) * 0.0f + 0.07f * std::sin(t * 6.0f) * t;
      float dz = 0.07f * (6.0f * std::cos(t * 6.0f) * t + std::sin(t * 6.0f)) / L; Vec3 nn = unit(Vec3{-dz, 0, 1}) * (side ? -1.f : 1.f);
      float u = side ? u0 + (u1 - u0) * (1 - t) : u0 + (u1 - u0) * t;   // back face mirrored so the hoist stays at the pole
      float zz = z + (side ? -0.004f : 0.004f);
      top.push_back(g.vtx({x, y1, zz}, nn, u, v0, Color{1, 1, 1}, Sign));
      bot.push_back(g.vtx({x, y1 - Hh, zz}, nn, u, v1, Color{1, 1, 1}, Sign));
    }
    for (int k = 0; k < N; k++) { if (!side) { g.tri3(bot[k], bot[k + 1], top[k + 1]); g.tri3(bot[k], top[k + 1], top[k]); } else { g.tri3(bot[k], top[k + 1], bot[k + 1]); g.tri3(bot[k], top[k], top[k + 1]); } }
  }
}
void pennantPost(Geo& g) {
  const Color pole{0.30f, 0.31f, 0.34f}, maroon{0.54f, 0.08f, 0.22f};
  g.box({0, 0.1f, 0}, {0.4f, 0.3f, 0.4f}, kBlackPaint, Paint);
  g.cone({0, 0.2f, 0}, {0, 4.6f, 0}, 0.09f, 0.045f, pole, Metal, 10);
  g.beam({-0.05f, 4.45f, 0}, {1.9f, 4.45f, 0}, 0.025f, 0.025f, kGalv, Metal);
  g.beam({-0.05f, 4.45f, 0}, {-1.9f, 4.45f, 0}, 0.025f, 0.025f, kGalv, Metal);
  for (int i = 0; i < 12; i++) {   // 12 swallow-tail pennants, maroon and white, double sided (Sign, u = v = 0.5)
    float side = (i < 6) ? 1.f : -1.f; int j = i % 6; float x = side * (0.22f + 0.3f * j);
    Color c = (j & 1) ? kWhite : maroon;
    for (int f = 0; f < 2; f++) {
      float zf = f ? -0.003f : 0.003f; Vec3 nn{0, 0, f ? -1.f : 1.f};
      Vec3 a{x - 0.1f, 4.45f, zf}, b{x + 0.1f, 4.45f, zf}, t{x, 3.98f, zf};
      if (f) solidTri(g, a, b, t, c, nn); else solidTri(g, a, t, b, c, nn);
    }
  }
}
void camera(Geo& g) {   // enforcement camera on a pole facing the driver
  const Color pole{0.62f, 0.63f, 0.66f};
  g.cone({0, 0, 0}, {0, 5.4f, 0}, 0.11f, 0.07f, pole, Metal, 10);
  g.box({0, 5.45f, 0.18f}, {0.5f, 0.32f, 0.5f}, Color{0.90f, 0.90f, 0.88f}, Paint);
  g.box({0, 5.45f, 0.44f}, {0.2f, 0.18f, 0.06f}, kBlackPaint, Paint);
  g.disc({0, 5.45f, 0.475f}, 0.065f, {0, 0, 1}, Color{0.06f, 0.07f, 0.12f}, Glass, 12);
  g.box({0, 5.72f, 0.18f}, {0.56f, 0.03f, 0.56f}, kBlackPaint, Paint);
}
}  // namespace

bool panelUV(const std::string& name, float& u0, float& v0, float& u1, float& v1, float inset) {
  const AtlasPanel* p = findPanel(name);
  if (!p) return false;
  uvPx(*p, inset, inset, u0, v0); uvPx(*p, float(p->w) - inset, float(p->h) - inset, u1, v1);
  return true;
}

Mesh makeTemplate(const std::string& key) {
  Geo g;
  auto has = [&](const char* pre) { return key.rfind(pre, 0) == 0; };
  if (key == "ped_post") pedPost(g, true);
  else if (key == "ped_plain") pedPost(g, false);
  else if (key == "round_post") roundPost(g);
  else if (vivapointers::owns(key)) return vivapointers::model(key);
  else if (boulevardsigns::owns(key)) boulevardPost(g,key);
  else if (eastspeed::owns(key)) east::model(g,key);
  else if (parktow::owns(key)) tow::model(g);
  else if (fashtpanel::owns(key)) return fashtpanel::model();
  else if (safliyaarch::owns(key)) return safliyaarch::model(key);
  else if (entryposts::owns(key)) return entryposts::model(key);
  else if (medinaheads::owns(std::string_view(key))) return medinaheads::mastMesh(key);
  else if (has("teatro_")) teatroposts::model(g,key);
  else if (key == "park_round_100") park::countdown(g);
  else if (key == "park_screen") park::screen(g);
  else if (key == "gewan_fork") gewan::island(g);
  else if (key == "gewan_30") gewan::promenade(g);
  else if (key == "gewan_end") gewan::terminal(g);
  else if (key == "gewan_unit") gewan::unitBack(g);
  else if (key == "yield") yieldPost(g);
  else if (has("speed_")) { if (!findPanel(key)) return Mesh{}; discPost(g, key, 0.7f, 2.35f, kGalv, Metal); }
  else if (has("blade_")) { if (!findPanel(key)) return Mesh{}; bladePost(g, key); }
  else if (key == "arrow_left" || key == "arrow_right") arrowPost(g, key);
  else if (has("gantry_")) gantry(g, num(key, 7) / 10.f);
  else if (key == "shelter") shelter(g);
  else if (key == "signal_off") signal(g, -1);
  else if (key == "signal_r") signal(g, 0);
  else if (key == "signal_g") signal(g, 2);
  else if (has("gate_closed_")) marinaGate(g, num(key, 12) / 10.f);
  else if (has("gate_open_")) raisedGate(g, num(key, 10) / 10.f);
  else if (key == "booth_L") booth(g, true);
  else if (key == "booth_R") booth(g, false);
  else if (key == "flagpole") flagpole(g);
  else if (key == "pennant") pennantPost(g);
  else if (key == "camera") camera(g);
  else if (key == "marina_quartier") marinaForecourt(g);
  return std::move(g.m);
}
}  // namespace pearl::signs
