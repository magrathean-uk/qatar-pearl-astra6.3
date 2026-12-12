// StreetLife mesh templates: articulated pedestrians in Qatar day wear, motor yachts, speedboats, launches and
// street furniture. Portable C++20, Geo.hpp only.
#include "StreetLifeKit.hpp"
#include "MarinaFleet.hpp"
#include "PersonHead.hpp"
#include <algorithm>
#include <array>
#include <cmath>
namespace pearl::streetlife::kit {
namespace {
Color C(float r, float g, float b) { return {r, g, b}; }
struct Outfit { Color top, bottom, sleeve, skin, shoe, head; bool robe, headcloth, coverall; };
Outfit outfit(int o) {
  switch (o) {
    case 0: return {C(.94f, .94f, .92f), C(.94f, .94f, .92f), C(.94f, .94f, .92f), C(.62f, .44f, .32f), C(.36f, .24f, .16f), C(.96f, .96f, .95f), true, true, false};
    case 1: return {C(.88f, .84f, .76f), C(.88f, .84f, .76f), C(.88f, .84f, .76f), C(.55f, .38f, .27f), C(.22f, .16f, .12f), C(.95f, .95f, .94f), true, true, false};
    case 2: return {C(.05f, .05f, .06f), C(.05f, .05f, .06f), C(.05f, .05f, .06f), C(.66f, .48f, .37f), C(.08f, .08f, .08f), C(.05f, .05f, .06f), true, false, false};
    case 3: return {C(.95f, .95f, .95f), C(.16f, .17f, .2f), C(.95f, .95f, .95f), C(.36f, .24f, .17f), C(.92f, .92f, .9f), C(.07f, .06f, .05f), false, false, false};
    case 4: return {C(.12f, .17f, .3f), C(.3f, .4f, .55f), C(.12f, .17f, .3f), C(.7f, .52f, .4f), C(.3f, .2f, .14f), C(.12f, .09f, .07f), false, false, false};
    default: return {C(.13f, .3f, .62f), C(.13f, .3f, .62f), C(.13f, .3f, .62f), C(.45f, .3f, .2f), C(.15f, .13f, .12f), C(.93f, .93f, .9f), false, false, true};
  }
}
// elliptical lathe: build round, squash depth
void ell(Geo& g, Vec3 base, const std::vector<GeoPt>& prof, Color c, Material m, float depth, int sides = 12) {
  auto mk = g.mark();
  g.lathe({0, 0, 0}, {0, 1, 0}, prof, c, m, sides, false, 50);
  g.transform(mk, base, 0, 0, 0, {1, 1, depth});
}
}  // namespace
// Walker heads (src/PersonHead.hpp, docs/Faces.md): centre 0.115 above the head base, radii 0.088 x 0.115 x 0.1.
personhead::Spec walkerHead(int oi, int q) {
  Outfit o = outfit(oi); personhead::Spec h; h.skin = o.skin; h.q = q; h.size = {0.088f / 0.077f, 0.115f / 0.108f, 0.1f / 0.096f};
  h.hair = {0.05f, 0.04f, 0.035f}; h.beardC = h.hair;
  if (o.headcloth) { h.wear = 1; h.hair_ = 0; h.cover = o.head; h.band = C(.04f, .04f, .04f); h.drop = 0.285f; h.dropR = {0.19f, 0, 0.171f}; h.beard = oi == 0 ? 1 : 5; }
  else if (o.robe) { h.wear = 2; h.hair_ = 0; h.cover = o.head; h.female = true; h.drop = 0.235f; h.dropR = {0.17f, 0, 0.153f}; }
  else if (o.coverall) { h.wear = 3; h.hair_ = 4; h.cover = o.head; h.beard = 4; }
  else { h.hair = o.head; h.beardC = o.head; h.hair_ = oi == 3 ? 1 : 2; h.beard = oi == 3 ? 4 : 0; h.glasses = oi == 4; }
  return h;
}
Vec3 walkerHeadCentre() { return {0, kShoulderY + 0.05f + 0.02f + 0.115f, 0.005f}; }
namespace {
void head(Geo& g, const Outfit& o, float y, int oi, int q) { (void)o; personhead::build(g, walkerHead(oi, q), {0, y + 0.115f, 0.005f}); }
void torso(Geo& g, const Outfit& o, int oi, int q = 0) {
  float neck = kShoulderY + 0.05f;
  if (o.robe) {
    float hem = -(kThigh + kShin + kAnkle) + 0.10f;
    ell(g, {0, hem, 0}, {{0.29f, 0}, {0.245f, 0.25f}, {0.195f, 0.62f}, {0.17f, 0.8f}, {0.19f, 1.05f}, {0.215f, 1.25f},
                         {0.2f, 1.33f}, {0.12f, 1.38f}, {0.06f, neck - hem + 0.02f}}, o.top, Cloth, 0.86f, 14);
    if (!o.headcloth) g.box({0, 0.1f, -0.02f}, {0.005f, 0.6f, 0.005f}, o.top * 0.8f, Cloth);
  } else {
    ell(g, {0, -0.10f, 0}, {{0.165f, 0}, {0.175f, 0.12f}, {0.16f, 0.2f}}, o.bottom, Cloth, 0.72f, 12);
    ell(g, {0, 0.08f, 0}, {{0.165f, 0}, {0.155f, 0.18f}, {0.18f, 0.34f}, {0.205f, 0.43f}, {0.17f, 0.48f}, {0.07f, 0.5f}},
        o.top, Cloth, 0.62f, 14);
    g.box({0, 0.095f, 0}, {0.30f, 0.025f, 0.2f}, o.coverall ? o.top * 0.7f : C(.1f, .08f, .06f), Cloth);   // belt
  }
  g.tube({0, neck - 0.07f, 0.005f}, {0, neck + 0.04f, 0.005f}, 0.048f, o.robe && !o.headcloth ? o.top : o.skin, Cloth, 10);
  head(g, o, neck + 0.02f, oi, q);
}
void thigh(Geo& g, const Outfit& o) { g.cone({0, 0.02f, 0}, {0, -kThigh - 0.01f, 0}, 0.085f, 0.06f, o.bottom, Cloth, 10); }
void shin(Geo& g, const Outfit& o) {
  if (o.robe) { g.cone({0, -kShin + 0.16f, 0}, {0, -kShin + 0.01f, 0}, 0.047f, 0.042f, o.headcloth ? o.top : o.skin, Cloth, 8); return; }  // only the ankle shows under the hem
  g.cone({0, 0.01f, 0}, {0, -kShin + 0.01f, 0}, 0.058f, 0.042f, o.bottom, Cloth, 10);
}
void foot(Geo& g, const Outfit& o) {
  g.roundedBox({0, -kAnkle * 0.55f, -0.045f}, {0.095f, kAnkle * 1.05f, 0.255f}, 0.03f, o.shoe, Cloth, 0, 1);
  g.sphere({0, -0.01f, 0}, {0.04f, 0.045f, 0.045f}, o.robe ? o.skin : o.bottom, Cloth, 8, 5);
}
void upper(Geo& g, const Outfit& o) {
  g.sphere({0, -0.01f, 0}, {0.06f, 0.06f, 0.06f}, o.sleeve, Cloth, 8, 5);
  bool shortSleeve = !o.robe && !o.coverall;
  if (shortSleeve) { g.cone({0, 0, 0}, {0, -0.15f, 0}, 0.058f, 0.05f, o.sleeve, Cloth, 10); g.cone({0, -0.15f, 0}, {0, -kUpper, 0}, 0.04f, 0.036f, o.skin, Cloth, 8); }
  else g.cone({0, 0, 0}, {0, -kUpper, 0}, o.robe ? 0.062f : 0.05f, o.robe ? 0.052f : 0.042f, o.sleeve, Cloth, 10);
}
void fore(Geo& g, const Outfit& o) {
  bool longSleeve = o.robe || o.coverall;
  g.cone({0, 0.01f, 0}, {0, -kFore + 0.02f, 0}, longSleeve ? (o.robe ? 0.05f : 0.04f) : 0.036f, longSleeve ? 0.042f : 0.03f, longSleeve ? o.sleeve : o.skin, Cloth, 8);
  g.roundedBox({0, -kFore - 0.035f, -0.005f}, {0.035f, 0.1f, 0.075f}, 0.016f, o.skin, Cloth, 0, 1);
}
}  // namespace

bool robed(int o) { return outfit(o).robe; }

Mesh personPart(int oi, Part p) {
  Outfit o = outfit(oi);
  Geo g;
  switch (p) {
    case Torso: torso(g, o, oi); break;
    case Thigh: thigh(g, o); break;
    case Shin: shin(g, o); break;
    case Foot: foot(g, o); break;
    case UpperArm: upper(g, o); break;
    case Forearm: fore(g, o); break;
    default: {  // far LOD: mid-stride figure from the same parts, coarse
      float drop = kThigh + kShin + kAnkle;
      auto put = [&](auto fn, Vec3 at, float pitch) { Geo q; fn(q, o); g.append(q.m, at, 0, {1, 1, 1}, {1, 1, 1}, pitch, 0); };
      Geo t; torso(t, o, oi, 1); g.append(t.m, {0, drop, 0});
      for (int s = -1; s <= 1; s += 2) {
        float a = 0.22f * s;
        Vec3 hip{s * kHipX, drop, 0};
        Vec3 knee = hip + Vec3{0, -kThigh * std::cos(a), -kThigh * std::sin(a)};
        Vec3 ank = knee + Vec3{0, -kShin * std::cos(a), -kShin * std::sin(a)};
        if (!o.robe) put(thigh, hip, a);
        put(shin, knee, a); put(foot, ank, 0);
        Vec3 sh{s * kShoulderX, drop + kShoulderY, 0};
        put(upper, sh, -a * 0.8f);
        put(fore, sh + Vec3{0, -kUpper * std::cos(a * .8f), kUpper * std::sin(a * .8f)}, -a * 0.8f + 0.25f);
      }
    }
  }
  return std::move(g.m);
}

// ---------------------------------------------------------------- boats
BoatDim boatDim(int t) {  // the representative design of each class (src/MarinaFleet.hpp)
  const fleet::Design& d = fleet::design(fleet::first(std::clamp(t, 0, kBoatTypes - 1)));
  return {d.len, d.beam};
}
namespace {
using fleet::Design;
enum Kind { Tiered, Fly, Coupe, Dhow, Express, Console, Launch, Rib };
struct Spec {
  Design d; Kind kind; float D, draft, sheer;
  Color top, boot, bottom, house, accent;   // topside, boot stripe, antifouling, superstructure, trim (canvas, tubes)
  int decks, domes; bool fly, hullWin, mast, canvas; int outboards;
};
const Color kWhite = C(.95f, .95f, .94f), kIvory = C(.93f, .91f, .85f), kNavy = C(.07f, .1f, .19f), kAnti = C(.18f, .2f, .26f),
            kChar = C(.2f, .21f, .23f), kSilver = C(.6f, .62f, .64f), kGlass = C(.05f, .07f, .09f), kTint = C(.16f, .19f, .22f),
            kSteel = C(.82f, .84f, .86f), kTeak = C(.6f, .43f, .28f), kCanvasN = C(.13f, .17f, .27f), kCanvasB = C(.78f, .73f, .62f);
const Spec& spec(int i) {
  static const Spec s[fleet::kDesigns] = {
    {{"tri-deck 42", 0, 42.f, 8.4f, 2100}, Tiered, 2.7f, 2.1f, 1.0f, kWhite, kNavy, kAnti, kWhite, kCanvasB, 3, 2, true, true, true, false, 0},
    {{"navy tri-deck 36", 0, 36.f, 7.6f, 2100}, Tiered, 2.5f, 1.9f, 0.9f, kNavy, kSilver, kAnti, kWhite, kCanvasB, 2, 2, true, true, true, false, 0},
    {{"raised pilothouse 30", 0, 30.f, 6.9f, 2100}, Tiered, 2.3f, 1.7f, 0.8f, kWhite, kChar, kAnti, kWhite, kCanvasN, 2, 1, true, true, true, true, 0},
    {{"silver explorer 33", 0, 33.f, 7.4f, 2100}, Tiered, 2.6f, 1.9f, 1.3f, kSilver, kChar, kAnti, kWhite, kCanvasB, 2, 2, false, true, true, false, 0},
    {{"dhow 26", 0, 26.f, 7.0f, 2100}, Dhow, 2.2f, 1.6f, 1.6f, C(.42f, .27f, .15f), C(.25f, .16f, .09f), C(.2f, .16f, .12f), C(.5f, .34f, .2f), C(.3f, .2f, .12f), 2, 0, false, false, false, false, 0},
    {{"flybridge 24", 1, 24.f, 6.0f, 1900}, Fly, 1.95f, 1.4f, 0.6f, kWhite, kNavy, kAnti, kWhite, kCanvasN, 1, 1, true, true, true, false, 0},
    {{"charcoal flybridge 21", 1, 21.f, 5.5f, 1900}, Fly, 1.8f, 1.3f, 0.55f, kChar, kSilver, kAnti, kWhite, kCanvasB, 1, 1, true, true, true, true, 0},
    {{"sport coupe 20", 1, 20.f, 5.2f, 1900}, Coupe, 1.6f, 1.2f, 0.5f, kWhite, kTint, kAnti, kTint, kCanvasN, 1, 0, false, true, false, false, 0},
    {{"ivory flybridge 18", 1, 18.f, 5.0f, 1900}, Fly, 1.6f, 1.1f, 0.5f, kIvory, C(.12f, .32f, .42f), kAnti, kIvory, kCanvasB, 1, 0, true, false, true, true, 0},
    {{"express cruiser 13", 2, 13.f, 3.9f, 1700}, Express, 1.2f, 0.75f, 0.35f, kWhite, kNavy, kAnti, kWhite, kCanvasN, 0, 0, false, false, false, false, 0},
    {{"centre console 11", 2, 11.f, 3.3f, 1700}, Console, 1.0f, 0.6f, 0.3f, kWhite, C(.1f, .3f, .55f), kAnti, kWhite, kCanvasN, 0, 0, false, false, false, false, 2},
    {{"grey walkaround 12", 2, 12.f, 3.6f, 1700}, Express, 1.1f, 0.7f, 0.32f, C(.34f, .36f, .39f), kWhite, kAnti, kWhite, kCanvasN, 0, 0, false, false, false, true, 2},
    {{"sport cruiser 12.5", 2, 12.5f, 3.8f, 1700}, Express, 1.15f, 0.7f, 0.35f, kWhite, kChar, kAnti, kTint, kCanvasB, 0, 0, false, true, false, true, 0},
    {{"launch 8", 3, 8.f, 2.7f, 1600}, Launch, 0.85f, 0.45f, 0.22f, kWhite, kNavy, kAnti, kWhite, kCanvasN, 0, 0, false, false, false, true, 1},
    {{"teal bowrider 7.5", 3, 7.5f, 2.6f, 1600}, Launch, 0.8f, 0.42f, 0.2f, C(.32f, .72f, .7f), kWhite, kAnti, kWhite, kCanvasB, 0, 0, false, false, false, false, 1},
    {{"rib 7", 3, 7.f, 2.6f, 1600}, Rib, 0.7f, 0.4f, 0.15f, C(.36f, .38f, .41f), C(.2f, .2f, .22f), kAnti, kWhite, C(.3f, .32f, .35f), 0, 0, false, false, false, false, 1},
    {{"open launch 6.5", 3, 6.5f, 2.3f, 1600}, Launch, 0.72f, 0.42f, 0.2f, kWhite, C(.15f, .35f, .45f), kAnti, kWhite, kCanvasN, 0, 0, false, false, false, false, 1},
    {{"navy tender 8.5", 3, 8.5f, 2.8f, 1600}, Console, 0.85f, 0.45f, 0.22f, kNavy, kWhite, kAnti, kWhite, kCanvasN, 0, 0, false, false, false, false, 1},
  };
  return s[std::clamp(i, 0, fleet::kDesigns - 1)];
}

struct HullSpec {
  float L, B, D, draft, sheer, bowRake, setback;
};
HullSpec lines(const Spec& s) {
  float L = s.d.len;
  HullSpec h{L,s.d.beam,s.D,s.draft,s.sheer,L*.091f,.12f};
  if (s.kind == Dhow) { h.bowRake = 2.8f; h.setback = .3f; }
  else if (s.d.cls <= 1) {
    h.bowRake = L * (s.fly ? .07f : .045f);
    h.setback = std::min(2.15f, L * .065f);
  }
  return h;
}
void quadSafe(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Color col, Material mat) {
  float A1 = length(cross(b - a, c - a)), A2 = length(cross(c - a, d - a));
  if (A1 > 1e-5f && A2 > 1e-5f) { g.quad(a, b, c, d, col, mat); return; }
  if (A1 > 1e-5f) g.tri(a, b, c, col, mat);
  if (A2 > 1e-5f) g.tri(a, c, d, col, mat);
}
Vec3 port(Vec3 p) { return {-p.x, p.y, p.z}; }
Vec3 mix(Vec3 a, Vec3 b, float f) { return a + (b - a) * f; }
// t runs from the top of the raked transom to the stem. The run narrows aft
// and the forward sections draw to a point, with a finer entry at the chine.
Vec3 deckAt(const HullSpec& h, float t, float side) {
  float u = (t - .4f) / .6f;
  float b = t < .4f ? 1 - .155f * (1 - t/.4f) * (1 - t/.4f) : (1 - u*u) * (1 + .25f*u*u);
  return {side * .5f * h.B * b, h.D + h.sheer * std::pow(t, 2.4f), h.L * (.5f - t) - h.setback * (1 - t)};
}
Vec3 chineAt(const HullSpec& h, float t) {
  Vec3 p = deckAt(h, t, 1);
  p.x *= .93f - .13f * t * t;
  p.y = .13f;
  p.z += h.setback * std::pow(1 - t, 4.f) + h.bowRake * std::pow(t, 4.f);
  return p;
}
// Sew an open strip on each side. The stem is shared and buried undersides
// are omitted outside the moving detail band.
void sides(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Color col, Material mat) {
  quadSafe(g, a, b, c, d, col, mat);
  quadSafe(g, port(a), port(d), port(c), port(b), col, mat);
}
void hull(Geo& g, const HullSpec& h, const Spec& s, int lod) {
  bool motor = s.d.cls <= 1 && s.kind != Dhow;
  int n = lod == 0 ? 12 : lod == 1 ? (motor ? 8 : 6) : lod == 2 ? (motor ? 6 : 4) : (motor ? 4 : 3);
  std::vector<Vec3> rail;
  Vec3 prev, chine, foot, keel;
  for (int i = 0; i <= n; i++) {
    float t = float(i) / n;
    Vec3 p = deckAt(h, t, 1), q = chineAt(h, t);
    Vec3 bottom{q.x * .97f, -.16f, q.z};
    Vec3 k{0, -h.draft + (h.draft - .21f) * t * t * t, q.z};
    if (i == 0) {
      Vec3 low = lod < 2 ? q : bottom;
      g.quad(port(low), low, p, port(p), s.top, Paint);
      if (lod < 2) g.quad(port(bottom), bottom, q, port(q), s.boot, Paint);
      g.tri(port(bottom), k, bottom, s.bottom, Paint);
    } else {
      if (!lod) sides(g, keel, k, bottom, foot, s.bottom, Paint);
      if (lod < 2) {
        sides(g, foot, bottom, q, chine, s.boot, Paint);
        sides(g, chine, q, p, prev, s.top, Paint);
      } else sides(g, foot, bottom, p, prev, s.top, Paint);
      // Keep the break between teak and white deck in the same place when
      // switching station counts, especially in overhead views of the cockpit.
      constexpr float join = .125f;
      if (motor && t > join && (i-1) < join*n) {
        Vec3 end = mix(prev,p,join*n-(i-1));
        g.quad(port(prev),prev,end,port(end),kTeak,Wood);
        prev = end;
      }
      bool teak = (motor && t <= join) || s.kind == Dhow;
      Color deck = teak ? kTeak : s.kind == Rib ? s.accent : kWhite;
      quadSafe(g, port(prev), prev, p, port(p), deck, teak ? Wood : Paint);
    }
    // Return the rub rail just inside the stem so its end cap cannot shift the bounds.
    if (!lod) rail.push_back(p + Vec3{.014f, -.024f, i == n ? .03f : 0.f});
    prev = p; chine = q; foot = bottom; keel = k;
  }
  if (!lod) {
    g.pipe(rail, .029f, kSteel, Chrome, 4);
    for (Vec3& p : rail) p = port(p);
    g.pipe(rail, .029f, kSteel, Chrome, 4);
  }
}

// Bow rail with stanchions from t0 to t1 on both sides, height hgt above deck edge, inset.
void rails(Geo& g, const HullSpec& h, float t0, float t1, float hgt, float inset) {
  Color st = C(.82f, .84f, .86f);
  for (int side = -1; side <= 1; side += 2) {
    std::vector<Vec3> path;
    int n = std::max(4, int((t1 - t0) * h.L / 0.8f));
    for (int i = 0; i <= n; i++) {
      float t = t0 + (t1 - t0) * i / n;
      Vec3 p = deckAt(h, t, float(side)); p.x -= side * std::min(inset, std::fabs(p.x) * 0.6f); p.y += hgt; path.push_back(p);
    }
    g.pipe(path, 0.018f, st, Chrome, 5);
    for (int i = 0; i <= n; i += 2) { Vec3 top = path[i]; g.tube({top.x, top.y - hgt, top.z}, top, 0.013f, st, Chrome, 5); }
  }
}

void fender(Geo& g, Vec3 p, Color c) { g.lathe(p - Vec3{0, 0.32f, 0}, {0, 1, 0}, {{0.0f, 0}, {0.11f, 0.15f}, {0.11f, 0.5f}, {0.0f, 0.65f}}, c, Paint, 5); }
void cleat(Geo& g, Vec3 p) { g.box(p + Vec3{0, 0.03f, 0}, {0.06f, 0.06f, 0.26f}, C(.85f, .86f, .88f), Chrome); }
Vec3 deckCleat(const Spec& s, bool bow, int side) {
  bool small = s.d.cls > 1;
  float t = bow ? (small ? .9f : .92f) : (small ? .06f : .025f);
  Vec3 p = deckAt(lines(s), t, float(side));
  p.x -= side * (small ? .15f : .2f);
  if (s.kind == Dhow && !bow) {
    p.x = side * s.d.beam * .365f;
    p.y = s.D + 1.06f;
    p.z = s.d.len * .457f;
  }
  return p;
}

void flag(Geo& g, Vec3 staff, float h) {  // Qatar ensign on a raked stern staff, maroon fly with white hoist
  Vec3 top = staff + Vec3{0, h, 0.35f};
  g.tube(staff, top, 0.02f, kSteel, Chrome, 4);
  Vec3 a = top - Vec3{0, 0.04f, 0}, b = a + Vec3{0, -0.5f, 0.04f}, w = Vec3{0, 0, 0.22f}, f = Vec3{0.03f, -0.06f, 0.78f};
  g.quad(a, a + w, b + w, b, C(.97f, .97f, .96f), Cloth);
  g.quad(a + w, a + f, b + f, b + w, C(.45f, .07f, .16f), Cloth);
}

// A clipped plan loft. The two long sides are straight for the swept pillars.
// Rounded shoulders and aft corners give way to a six-point plan, then four.
struct Section { float y, w, bow, aft; };  // half beam, fore and aft z
struct Ring {
  Vec3 p[10];
  int n = 0;
  Ring(Section a, int lod) {
    float r = std::min(a.w * .82f, (a.aft - a.bow) * .27f);
    if (lod < 2) p[n++] = {.82f * a.w, a.y, a.aft};
    p[n++] = {a.w, a.y, a.aft - (lod < 2 ? r * .25f : 0)};
    p[n++] = {a.w, a.y, a.bow + (lod == 3 ? 0 : r)};
    if (lod < 2) p[n++] = {a.w * .78f, a.y, a.bow + r * .32f};
    if (lod < 3) p[n++] = {a.w * .48f, a.y, a.bow};
    for (int i = n - 1; i >= 0; --i) p[n++] = port(p[i]);
  }
  void cap(Geo& g, Color c, Material m, bool underneath = false) const {
    for (int i = 0; i + 1 < n / 2; i++) {
      if (underneath) g.quad(p[i], p[n-1-i], p[n-2-i], p[i+1], c, m);
      else g.quad(p[i], p[i+1], p[n-2-i], p[n-1-i], c, m);
    }
  }
  void to(Geo& g, const Ring& top, Color c, Material m) const {
    for (int i = 0; i < n; i++) {
      int j = (i+1) % n;
      g.quad(p[i], p[j], top.p[j], top.p[i], c, m);
    }
  }
};
// Shallow, projecting eyebrows. Underneath the overhang is shaded even beyond
// the last shadow cascade. At long range only the edge and upper skin remain.
void visor(Geo& g, Section a, float thickness, Color c, Material mat, int lod) {
  Ring top(a, a.w > 1.8f ? std::min(lod, 2) : lod);
  top.cap(g, c, mat);
  if (lod == 3) {
    Vec3 drop{0,thickness,0}, aft = top.p[0], shoulder = top.p[1];
    sides(g,aft-drop,shoulder-drop,shoulder,aft,c,mat);
    g.quad(port(aft)-drop,aft-drop,aft,port(aft),c,mat);
    return;
  }
  if (mat == Cloth && lod >= 2) return;
  Section b{a.y - thickness, a.w * .96f, a.bow + thickness * .8f, a.aft - thickness * .55f};
  Ring low(b, lod);
  low.to(g, top, c, mat);
  if (lod < 2) low.cap(g, c * .68f, mat, true);
}
// The windshield and saloon glazing run continuously between the sill and roof.
void saloon(Geo& g, Section base, float height, float rake, float gallery, Color body,
            int lod, bool sport = false, bool timber = false) {
  float span = base.aft - base.bow;
  float brow = std::min(.29f, .13f * height);
  Material m = timber ? Wood : Paint;
  Section sill{base.y + height * (sport ? .22f : .30f), base.w * .98f,
               base.bow + .26f * rake, base.aft - .02f * span};
  Section crown{base.y + height - (lod == 3 ? 0 : brow), base.w * (sport ? .80f : .9f),
                base.bow + rake, base.aft - .05f * span};
  // Keep a tapered plan on the larger yachts even in the aerial silhouette.
  int shape = base.w > 1.8f ? std::min(lod, 2) : lod;
  Ring(base, shape).to(g, Ring(sill, shape), body, m);
  Ring(sill, shape).to(g, Ring(crown, shape), timber ? C(.12f,.09f,.06f) : kGlass, Glass);
  Section roof{base.y + height, base.w * 1.025f, crown.bow - .07f * span, base.aft + gallery};
  visor(g, roof, brow, body, m, lod);
  if (lod == 3) return;
  auto pillar = [&](float where, float width, float lean, Color colour) {
    float z = base.aft - where * span;
    float za = z - lean;
    Vec3 a{sill.w + .026f, sill.y, z}, b{crown.w + .026f, crown.y, za};
    sides(g, a, a - Vec3{0,0,width}, b - Vec3{0,0,width * .62f}, b, colour, m);
  };
  pillar(.085f, span * .082f, span * (sport ? .17f : .098f), body);
  if (lod < 2) {
    int posts = timber ? 6 : sport ? 1 : 3;
    for (int i = 1; i <= posts; ++i)
      pillar(.19f + (.61f - .49f * rake / span) * i / (posts + 1), timber ? .14f : .075f, .07f * rake, timber ? body : kTint);
    for (float side : {-1.f, 1.f}) {
      Vec3 a{side * sill.w * .51f, sill.y, sill.aft + .025f};
      Vec3 b{side * crown.w * .51f, crown.y, crown.aft + .025f};
      Vec3 w{.08f, 0, 0};
      g.quad(a - w, a + w, b + w, b - w, body, m);
    }
    if (!sport) {  // sliding doors to the shaded aft terrace
      Vec3 a{base.w*.52f, base.y+.04f, base.aft+.024f}, b{sill.w*.52f, sill.y, sill.aft+.024f};
      g.quad(port(a), a, b, port(b), kGlass, Glass);
      Vec3 x{.042f,0,0}, seam{0,crown.y,crown.aft+.042f};
      a.x = 0;
      g.quad(a-x, a+x, seam+x, seam-x, kSteel, Metal);
    }
  }
}

// Narrow two-sided sections on the distant rig keep its profile end-on and
// broadside. Solid poles and moulded radomes are reserved for close views.
void spar(Geo& g, Vec3 a, Vec3 b, float width, Color c, int lod) {
  if (!lod && width > .06f) {
    g.tube(a, b, width * .5f, c, Paint, 5);
    return;
  }
  Vec3 x{width * .5f,0,0}, z{0,0,width * .5f};
  g.quad(a - x, a + x, b + x, b - x, c, Paint);
  if (lod == 3) g.tri(a - z, b, a + z, c, Paint);
  else g.quad(a - z, b - z, b + z, a + z, c, Paint);
}
void radome(Geo& g, Vec3 p, float r, int lod) {
  if (lod < 2) {
    if (!lod) g.tube(p - Vec3{0,.24f,0}, p, r * .42f, kWhite, Paint, 6);
    g.dome(p, {r, r * 1.3f, r}, kWhite, Paint, lod ? 6 : 10, lod ? 2 : 4, true);
    return;
  }
  Vec3 top = p + Vec3{0, r * 1.3f, 0};
  for (Vec3 right : {Vec3{r,0,0}, Vec3{0,0,r}}) {
    Vec3 shoulder = p + Vec3{0,r*.81f,0};
    g.quad(p-right, p+right, shoulder+right*.91f, shoulder-right*.91f, kWhite, Paint);
    g.tri(shoulder-right*.91f, shoulder+right*.91f, top, kWhite, Paint);
  }
}
void radar(Geo& g, const Spec& s, Vec3 p, int lod) {
  float beam = s.d.beam, arm = .168f * beam;
  Vec3 head = p + Vec3{0, s.d.cls ? 1.12f : 1.56f, .6f};
  for (float sign : {-1.f, 1.f})
    spar(g, p + Vec3{sign * arm,0,0}, head + Vec3{sign * .2f,0,0}, lod ? .23f : .16f, kWhite, lod);
  Vec3 x{arm,0,0}, z{0,0,.24f};
  if (!lod) g.box(head, {2*arm, .12f, .48f}, kWhite, Paint);
  else g.quad(head - x + z, head + x + z, head + x - z, head - x - z, kWhite, Paint);
  for (int i = 0; i < s.domes; ++i)
    radome(g, head + Vec3{s.domes > 1 ? (i ? .69f : -.69f) : 0, lod ? .01f : .25f, 0}, .47f, lod);
  // Leave the gap under the aerials and keep the tallest tip fixed across LODs.
  Vec3 root = head + Vec3{.22f, 0, .12f};
  spar(g, root, root + Vec3{0, 2.36f, .28f}, lod ? .105f : .053f, kWhite, lod);
  if (lod < 3) {
    spar(g, port(root), port(root) + Vec3{-.12f, 1.76f, .15f}, lod ? .078f : .034f, kChar, lod);
    Vec3 c = head - Vec3{0,0,.34f};
    if (!lod) g.box(c, {1.56f,.11f,.21f}, kChar, Metal);
    else g.quad(c - Vec3{.78f,0,0}, c + Vec3{.78f,0,0}, c + Vec3{.78f,.13f,0}, c + Vec3{-.78f,.13f,0}, kChar, Metal);
  }
}
// Shaped hard top, reverse-raked supports, tinted spray screen and canvas extension.
void bridge(Geo& g, const Spec& s, float y, float centre, float length, int lod) {
  float w = s.d.beam * (s.fly ? .32f : .26f);
  float front = centre - length * .5f, aft = centre + length * .5f;
  float roof = y + (s.fly ? 2.21f : .16f);
  if (s.fly) {
    float tip = front - .14f * length;
    Vec3 a{w, y, tip}, b{w * .9f, y + .86f, tip + .76f};
    g.quad(a, port(a), port(b), b, kTint, Glass);
    for (float side : {-1.f, 1.f}) {
      Vec3 post{side * w * .76f, y, aft - .11f * length};
      spar(g, post, post + Vec3{0, roof - y - (lod == 3 ? 0 : .06f), -length * .21f}, lod ? .29f : .21f, kWhite, lod);
      if (lod < 3) {
        Vec3 f{side * w * .77f, y, front + .07f * length};
        spar(g, f, f + Vec3{0, roof - y - .08f, .17f * length}, lod ? .14f : .085f, kSteel, lod);
      }
    }
    sides(g, {w,y,centre}, a, b, {w*.94f,y+.47f,centre}, s.house, Paint);
    if (s.canvas) {
      Vec3 p{w * .96f, roof - .07f, aft - .12f}, q{w * .88f, roof - .31f, aft + length * .37f};
      g.quad(port(q), q, p, port(p), s.accent, Cloth);
      if (lod < 2) for (float sign : {-1.f,1.f})
        spar(g, {sign * w * .81f, y, aft}, {sign * q.x, q.y, q.z}, .055f, kSteel, lod);
    }
  }
  visor(g, {roof,w,front,aft}, .16f, s.house, Paint, lod);
  if (s.mast) radar(g, s, {0, roof, centre + length * .07f}, lod);
}

// Inset garage on a sloped transom between teak stairways. The hull skin
// carries the opening, so the hatch and treads follow the same rake at every LOD.
void stern(Geo& g, const HullSpec& h, const Spec& s, int lod) {
  Vec3 low = chineAt(h,0), up = deckAt(h,0,1);
  if (lod >= 2) low.y = -.16f;
  auto edge = [&](float y, float beam) {
    Vec3 p = mix(low, up, (y - low.y) / (up.y - low.y));
    return Vec3{beam * h.B, y, p.z + .027f};
  };
  // Keep projecting gear inside the berth guard of 0.60 m at maximum scale.
  float z = .5f * h.L + .55f, w = .4f * h.B;
  Vec3 back{w, .39f, z}, front{w, .39f, edge(.39f,0).z - .15f};
  g.quad(port(back), back, front, port(front), kTeak, Wood);
  if (lod < 3) {
    Vec3 lip{0,.15f,0};
    g.quad(port(back) - lip, back - lip, back, port(back), s.top, Paint);
    sides(g, back - lip, front - lip, front, back, s.top, Paint);
  }
  bool explorer = s.kind == Tiered && !s.fly;
  bool sport = s.kind == Coupe || s.canvas;
  Vec3 a = edge(.49f, sport ? .21f : .25f), b = edge(h.D * (sport ? .73f : .86f), sport ? .253f : .215f);
  Color hatch = s.canvas ? s.accent : explorer ? kChar : s.top * .77f;
  g.quad(port(a), a, b, port(b), hatch, s.canvas ? Cloth : Paint);
  if (lod == 3) return;
  Vec3 c = edge(h.D * (sport ? .76f : .68f), sport ? .23f : .163f);
  Vec3 d = edge(h.D * (sport ? .92f : .8f), sport ? .204f : .15f);
  c.z += .018f; d.z += .018f;
  g.quad(port(c), c, d, port(d), sport ? kGlass : explorer ? kSteel : kTint, sport ? Glass : Metal);
  if (explorer) {  // Slatted roller door over the explorer's service bay.
    for (int i = 0; i < 3; ++i) {
      Vec3 lo = edge(.75f+.24f*i,.21f), hi = edge(.81f+.24f*i,.21f);
      lo.z += .02f; hi.z += .02f;
      g.quad(port(lo),lo,hi,port(hi),kSilver,Metal);
    }
  }
  int steps = lod ? 5 : 8;
  if (lod == 2) {
    sides(g, edge(.45f,.39f), edge(h.D,.38f), edge(h.D,.28f), edge(.45f,.28f), kTeak, Wood);
    return;
  }
  for (int i = 0; i < steps; i++) {
    float rise = (h.D - .39f) / steps;
    Vec3 p = edge(.39f + i*rise, .39f), q = edge(.39f + (i+1)*rise, .39f);
    Vec3 x{h.B * .115f,0,0}, r{p.x,q.y,p.z};
    sides(g, p, r, r-x, p-x, s.house, Paint);
    sides(g, r, q, q-x, r-x, kTeak, Wood);
  }
}
// Slender stepped hull lights sit just proud of the actual faceted topsides.
void ports(Geo& g, const HullSpec& h, int lod) {
  int n = lod == 0 ? 12 : lod == 1 ? 8 : lod == 2 ? 6 : 4;
  auto at = [&](float t, float y) {
    int i = int(n * t);
    auto rail = [&](float u) {
      Vec3 a = chineAt(h,u), b = deckAt(h,u,1);
      if (lod >= 2) { a.x *= .97f; a.y = -.16f; }
      return mix(a, b, (y-a.y) / (b.y-a.y));
    };
    Vec3 p = mix(rail(float(i)/n), rail(float(i+1)/n), t*n-i);
    p.x += .04f;
    return p;
  };
  if (lod == 3) {
    // One strip across the broadest station reads as a dark hull light.
    sides(g,at(.294f,h.D*.44f),at(.489f,h.D*.49f),at(.501f,h.D*.73f),at(.312f,h.D*.69f),kGlass,Glass);
    return;
  }
  for (int i = 0; i < 3; ++i) {
    float a = .265f + .128f*i, b = a + .105f;
    float y = h.D * (.42f + i * .033f);
    sides(g, at(a,y), at(b-.012f,y+.06f), at(b,y+.21f*h.D), at(a+.01f,y+.21f*h.D), kGlass, Glass);
  }
}

void moorGear(Geo& g, const HullSpec& h, const Spec& s, float fy) {  // near only: cleats, fenders, anchor, deck furniture
  for (int k : {-1,1}) cleat(g, deckAt(h,.5f,float(k)) - Vec3{k*.2f,0,0});
  Color fc = s.top.x < 0.5f ? kWhite : kNavy;
  for (float t : {.16f,.3f,.44f,.58f}) for (int k : {-1,1}) {
    Vec3 p = deckAt(h,t,float(k)), buoy{p.x+k*.13f,p.y*.55f,p.z};
    fender(g,buoy,fc);
    spar(g,buoy+Vec3{0,.3f,0},p,.02f,fc,0);
  }
  g.box({0, deckAt(h, 0.99f, 0).y + 0.05f, -h.L * 0.48f}, {0.18f, 0.12f, 0.35f}, C(.75f, .76f, .78f), Chrome);
  g.box({0, h.D + 0.45f, h.L * 0.35f}, {1.1f, 0.06f, 0.7f}, C(.55f, .38f, .24f), Wood);
  g.tube({0,h.D,h.L*.35f}, {0,h.D+.44f,h.L*.35f}, .055f, kSteel, Chrome, 5);
  if (fy > 0) for (int k = -1; k <= 1; k += 2) g.box({k * h.B * 0.22f, fy + 0.06f, h.L * 0.14f}, {0.7f, 0.12f, 1.9f}, kCanvasB, Cloth);  // sun pads
}

// Fractions of LOA. Profiles vary the position of the saloon, rake of the
// screens, step to the next deck, length of its terrace and flybridge plan.
struct Profile { float bow, aft, rake, step, gallery, helm, shade; };
Profile profile(const Spec& s) {
  if (s.kind == Coupe) return {-.30f,.26f,.219f,0,.079f,0,0};
  if (s.kind == Fly) {
    if (s.domes == 0) return {-.256f,.22f,.12f,0,.15f,.086f,.254f};
    if (s.canvas) return {-.27f,.25f,.16f,0,.096f,.029f,.244f};
    return {-.276f,.242f,.115f,0,.105f,.065f,.303f};
  }
  if (!s.fly) return {-.259f,.175f,.045f,.071f,.112f,-.038f,.178f};  // explorer, forward bridge
  if (s.decks == 3) return {-.276f,.235f,.078f,.107f,.139f,.118f,.168f};
  if (s.canvas) return {-.29f,.234f,.136f,.16f,.106f,.094f,.195f};
  return {-.253f,.204f,.098f,.123f,.164f,.096f,.238f};
}
void bigBoat(Geo& g, const Spec& s, int lod) {
  float L = s.d.len, B = s.d.beam;
  Profile p = profile(s);
  HullSpec h = lines(s);
  hull(g, h, s, lod);
  if (s.hullWin) ports(g, h, lod);
  stern(g, h, s, lod);
  if (lod < 3) {
    // Aft lounge between the boarding steps with a contrasting cushion.
    Vec3 foot{B*.292f,s.D,L*.398f}, back = foot+Vec3{0,.68f,.09f}, seat = back-Vec3{0,.19f,.72f};
    g.quad(port(foot),foot,back,port(back),s.house,Paint);
    g.quad(port(back),back,seat,port(seat),s.accent,Cloth);
    if (lod < 2) {
      Vec3 front = seat - Vec3{0,.5f,0};
      sides(g, foot, front, seat, back, s.house, Paint);
      g.quad(front,port(front),port(seat),seat,kIvory,Paint);
    }
  }
  // White foredeck with a recessed-looking canvas sunbed following the sheer.
  Vec3 cushion = deckAt(h, .79f, .66f), tip = deckAt(h, .9f, .66f);
  cushion.y += .115f; tip.y += .115f;
  g.quad(port(cushion), cushion, tip, port(tip), s.accent, Cloth);
  if (lod < 2) {
    Vec3 pad{0,.14f,0};
    sides(g, cushion-pad, tip-pad, tip, cushion, kIvory, Paint);
    g.quad(tip-pad, port(tip)-pad, port(tip), tip, kIvory, Paint);
    g.quad(port(cushion)-pad, cushion-pad, cushion, port(cushion), kIvory, Paint);
  }
  float y = s.D;
  for (int i = 0; i < s.decks; i++) {
    float height = (s.d.cls ? 2.21f : 2.53f) - .135f * i;
    float z = L * (p.aft - .057f*i), w = B * (.414f - i * .038f);
    float gallery = L * (p.gallery - .014f*i);
    Section base{y,w,L * (p.bow + p.step*i),z};
    saloon(g, base, height, L * p.rake * (1 - .165f*i), gallery, s.house, lod, s.kind == Coupe);
    y += height;
    if (i+1 < s.decks || s.fly) {
      float end = z + gallery - .18f;
      Vec3 aft{w * .79f, y + .84f, end}, turn{w * .97f, y + .84f, end - .61f};
      // A swept side fairing at each open gallery breaks the horizontal bands
      // in silhouette. The cap rail across the stern remains visible end-on.
      Vec3 a{.91f*w,base.y,z+gallery*.6f}, b{.91f*w,y-.22f,z+gallery*.29f};
      sides(g, a, a-Vec3{0,0,.28f}, b-Vec3{0,0,.56f}, b, s.house, Paint);
      if (lod < 3) {
        Vec3 rim{0,.14f,0}, edge = lod == 2 ? aft - Vec3{0,.70f,0} : aft;
        g.quad(port(edge)-rim, edge-rim, edge, port(edge), kSteel, Metal);
      }
      if (lod >= 2) continue;
      Vec3 drop{0,.84f,0};
      // Pale, shallow bulwark below the open rail with a teak cap.
      Vec3 cap = aft - Vec3{0,.55f,0}, corner = turn - Vec3{0,.55f,0};
      g.quad(port(aft)-drop, aft-drop, cap, port(cap), s.house, Paint);
      sides(g, aft-drop, turn-drop, corner, cap, s.house, Paint);
      g.quad(port(cap), cap, cap-Vec3{0,0,.13f}, port(cap)-Vec3{0,0,.13f}, kTeak, Wood);
      for (float sign : {-1.f,1.f}) {
        Vec3 post{sign*aft.x,aft.y,aft.z};
        spar(g,post-drop,post,.054f,kSteel,lod);
      }
      if (!lod) {
        g.pipe({port(turn),port(aft),aft,turn}, .024f, kSteel, Chrome, 5);
        for (float side : {-1.f,1.f}) {
          Vec3 front{turn.x * side, turn.y, z - L * .097f};
          g.pipe({front, {turn.x * side, turn.y, turn.z}}, .021f, kSteel, Chrome, 5);
          for (int j = 0; j < 5; j++) {
            Vec3 a = mix(front, {turn.x * side, turn.y, turn.z}, j * .25f);
            g.tube(a - Vec3{0,.84f,0}, a, .017f, kSteel, Chrome, 4);
          }
        }
      }
      // Recessed aft saloon, light pillars out at the edge of its balcony.
      for (float side : {-1.f,1.f})
        spar(g, {side * w * .86f,base.y, end - .6f}, {side * w * .86f, y - .22f, end - .23f}, .104f, kSteel, lod);
    }
  }
  if (s.fly || s.mast) bridge(g, s, y, L*p.helm, L*p.shade, lod);
  if (lod < 2 && s.kind == Tiered && L > 31) {
    // Tender lives out on the terrace, clear of the deckhouse above.
    float z = s.fly ? L * (p.aft + p.gallery * .47f) : L * .315f;
    Vec3 mid{0, s.D + (s.fly ? 2.82f : .34f), z};
    if (!lod) g.roundedBox(mid, {4.2f,.58f,1.7f}, .24f, kWhite, Paint, 0, 1);
    else g.box(mid, {4.2f,.58f,1.7f}, kWhite, Paint);
    visor(g, {mid.y+.34f,1.98f,z-.76f,z+.76f}, .1f, s.fly ? s.accent : kCanvasN, Cloth, 2);
  }
  if (!lod) {
    rails(g, h, .62f, .98f, .85f, .14f);
    rails(g, h, 0, .16f, .9f, .14f);
    moorGear(g, h, s, s.fly ? y : -1);
  } else if (lod == 1) {
    // A thin bright bow line and four pairs of uprights survive the long lens.
    Vec3 last;
    for (int j = 0; j <= 6; ++j) {
      Vec3 p = deckAt(h,.62f+.06f*j,1);
      p.x -= std::min(.14f,p.x*.6f);
      Vec3 top = p + Vec3{0,.85f,0}, edge{0,.067f,0};
      if (j) sides(g,last-edge,top-edge,top,last,kSteel,Chrome);
      if (!(j%2)) sides(g,p,p-Vec3{0,0,.061f},top-Vec3{0,0,.061f},top,kSteel,Chrome);
      last = top;
    }
  }
  Vec3 staff = deckAt(h, .025f, .68f);
  if (lod == 0) flag(g, staff, 1.8f);
  else if (lod < 3) {
    Vec3 a = staff + Vec3{0,1.8f,.35f};
    g.tri(staff - Vec3{0,0,.06f}, staff + Vec3{0,0,.06f}, a, kSteel, Chrome);
    g.quad(a, a+Vec3{.21f,-.08f,.82f}, a+Vec3{.21f,-.63f,.82f}, a-Vec3{0,.55f,0}, C(.45f,.07f,.16f), Cloth);
  }
}

void dhow(Geo& g, const Spec& s, int lod) {
  float L = s.d.len, B = s.d.beam;
  HullSpec h = lines(s);
  Color wood = s.top, dark = s.boot;
  hull(g, h, s, lod);
  // Raised poop with a recessed aft balcony under the timber shade roof.
  Section poop{s.D + 1.06f,B * .423f,-L * .21f,L * .47f};
  Ring({s.D,B * .436f,-L * .208f,L * .458f},lod).to(g, Ring(poop,lod), wood, Wood);
  Ring(poop,lod).cap(g,kTeak,Wood);
  saloon(g, {poop.y,B*.38f,-L*.18f,L*.29f}, 2.55f, .8f, 3.2f, s.house, lod, false, true);
  saloon(g, {poop.y+2.55f,B*.311f,-L*.072f,L*.219f}, 2.32f, .63f, 2.96f, s.house, lod, false, true);
  Vec3 stem = deckAt(h,1,0);
  g.beam(stem + Vec3{0,-.62f,.63f}, stem + Vec3{0,1.56f,-.38f}, .3f,.35f,dark,Wood);
  if (lod >= 2) return;
  for (float k : {-1.f,1.f}) {
    Vec3 rail{k * B * .39f, poop.y+3.38f, L*.37f};
    g.pipe({{rail.x,rail.y,-L*.11f},rail,{0,rail.y,rail.z}}, .06f, dark, Wood, 4);
    for (int i = 0; i < 7; ++i) {
      Vec3 a = rail - Vec3{0,0,1.87f*i};
      spar(g, a - Vec3{0,.84f,0}, a, .08f, dark, lod);
    }
  }
  if (lod) return;
  for (float t : {0.25f, 0.4f, 0.55f, 0.7f}) for (int k = -1; k <= 1; k += 2) {  // old tyres as fenders
    Vec3 p = deckAt(h, t, float(k));
    g.torus({p.x + k * 0.08f, s.D * 0.55f, p.z}, {1, 0, 0}, 0.32f, 0.1f, C(.06f, .06f, .065f), Tyre, 10, 5);
  }
  for (int k = 0; k < 10; k++) for (int sd = -1; sd <= 1; sd += 2) {  // bulwark posts
    float t = 0.1f + 0.08f * k; Vec3 p = deckAt(h, t, float(sd)); p.x -= sd * 0.1f;
    g.box(p + Vec3{0, 0.45f, 0}, {0.12f, 0.9f, 0.12f}, dark, Wood);
  }
  flag(g, {0, s.D + 1.2f, L * 0.5f - 1.32f}, 2.2f);
}

void outboard(Geo& g, const HullSpec& h, float x, float k, Color c, int lod) {
  float z = h.L * .5f;
  if (lod == 3) {
    Vec3 a{x-.24f*k, h.D+.44f*k, z+.55f*k}, b{x+.24f*k, a.y, a.z};
    g.quad(a,b,b-Vec3{0,0,.66f*k},a-Vec3{0,0,.66f*k},c,Paint);
    g.quad(a-Vec3{0,.84f*k,.1f*k},b-Vec3{0,.84f*k,.1f*k},b,a,c,Paint);
    Vec3 mid = (a+b)*.5f;
    g.quad(mid-Vec3{0,.82f*k,.10f*k},mid-Vec3{0,.82f*k,.54f*k},mid-Vec3{0,0,.66f*k},mid,c,Paint);
    return;
  }
  auto begin = g.mark();
  Section top{h.D+.44f*k, .24f*k, z-.09f*k, z+.55f*k};
  Section base{h.D-.34f*k, .19f*k, z+.03f*k, z+.45f*k};
  int detail = lod ? 3 : 1;
  Ring(base, detail).to(g, Ring(top, detail), c, Paint);
  Ring(top, detail).cap(g, c, Paint);
  for (size_t i = begin.v; i < g.m.v.size(); ++i) g.m.v[i].p.x += x;
  if (!lod) {
    g.box({x,h.D-.66f*k,z+.28f*k}, Vec3{.14f,.85f,.3f}*k, kChar, Paint);
    g.box({x,h.D-.19f*k,z+.44f*k}, Vec3{.38f,.068f,.09f}*k, kTint, Metal);
  }
}
void smallBoat(Geo& g, const Spec& s, int lod) {
  float L = s.d.len, B = s.d.beam;
  HullSpec h = lines(s);
  hull(g, h, s, lod);
  bool express = s.kind == Express, console = s.kind == Console;
  if (s.kind == Rib && lod < 2) {
    std::vector<Vec3> p;
    int n = lod ? 4 : 12;
    for (int side : {1,-1}) for (int i = 0; i <= n; i++) {
      float t = .02f + .9f * (side == 1 ? i : n-i) / n;
      p.push_back(deckAt(h, t, float(side)) + Vec3{-.1f*side,.05f,0});
    }
    g.pipe(p, .24f, s.accent, Cloth, lod ? 3 : 7);
  } else if (s.kind == Rib) {
    // One sloping strip per run keeps the inflatable collar in the silhouette.
    Vec3 last = deckAt(h,.02f,1);
    Vec3 outside{.13f,-.06f,0}, inside{-.19f,.27f,0};
    for (float t : {.42f,.68f,.92f}) {
      Vec3 p = deckAt(h,t,1);
      sides(g,last+outside,p+outside,p+inside,last+inside,s.accent,Cloth);
      last = p;
    }
  }
  if (express) {
    Vec3 a{B*.338f,h.D+.53f,-L*.09f}, b{B*.16f,h.D+.41f,-L*.355f};
    Vec3 drop{0,.46f,0};
    sides(g, a-drop, b-drop, b, a, kWhite, Paint);
    g.quad(port(a), a, b, port(b), kWhite, Paint);
    g.quad(b-drop, port(b)-drop, port(b), b, kWhite, Paint);
    float rake = s.hullWin ? L*.162f : s.outboards ? L*.086f : L*.113f;
    saloon(g, {h.D,B*.396f,-L*.244f,L*.128f}, 1.78f, rake, L*.084f, s.house, lod, true);
    if (s.canvas) {
      Vec3 edge{B*.36f,h.D+1.37f,L*.365f}, eave{B*.38f,h.D+1.68f,L*.19f};
      g.quad(port(edge),edge,eave,port(eave),s.accent,Cloth);
      if (lod < 3) for (Vec3 p : {edge,port(edge)}) spar(g, p-Vec3{0,1.37f,0},p,.042f,kSteel,lod);
    }
  } else {
    float zc = console ? -L*.02f : L*.155f, w = console ? .56f : .39f;
    // Low coaming with a dark sole and a raked wrapround screen.
    Vec3 aft{B*.316f,h.D+.048f,L*.354f}, front{B*.31f,h.D+.169f,-L*.15f};
    g.quad(port(aft),aft,front,port(front),s.kind == Rib ? kChar : C(.63f,.65f,.64f),Paint);
    if (!lod) {
      g.roundedBox({0,h.D+.38f,zc}, {2*w,.76f,.94f}, .095f,kWhite,Paint,0,1);
      for (Vec3 p : {aft,port(aft)})
        g.beam(p, {p.x,front.y,front.z}, .12f,.15f, kWhite,Paint);
    } else if (lod < 3) {
      Section top{h.D+.73f,w,zc-.45f,zc+.42f};
      Ring({h.D,.97f*w,zc-.52f,zc+.49f},3).to(g,Ring(top,3),kWhite,Paint);
      Ring(top,3).cap(g,kWhite,Paint);
    }
    Vec3 foot{w,h.D+.69f,zc-.49f}, lip{w*.92f,h.D+1.12f,zc-.19f};
    if (lod == 3) {
      // Keep the coaming and swept screen legible from both sides.
      Vec3 aftFoot{w,h.D+.02f,zc+.46f}, frontFoot{w,h.D+.02f,zc-.51f};
      Vec3 sill{w,foot.y,zc+.41f};
      sides(g,aftFoot,frontFoot,foot,sill,kWhite,Paint);
      g.quad(port(aftFoot),aftFoot,sill,port(sill),kWhite,Paint);
      g.quad(frontFoot,port(frontFoot),port(foot),foot,kWhite,Paint);
      g.tri(sill,foot,lip,kGlass,Glass);
      g.tri(port(sill),port(lip),port(foot),kGlass,Glass);
    }
    g.quad(foot,port(foot),port(lip),lip,kGlass,Glass);
    if (lod < 3) sides(g,{w,foot.y,zc+.28f},foot,lip,{lip.x,lip.y-.17f,zc+.27f},kGlass,Glass);
    if (console) {
      for (float side : {-1.f,1.f}) {
        Vec3 p{side*.59f,h.D,zc+.67f};
        spar(g, p, p+Vec3{0,2.095f,-.31f}, lod ? .089f : .051f,kSteel,lod);
        if (lod < 2) spar(g, {p.x,h.D,zc-.61f}, {p.x,h.D+2.08f,zc-.47f}, .051f,kSteel,lod);
      }
      visor(g, {h.D+2.14f,.91f,zc-1.02f,zc+1.1f}, .097f,kWhite,Paint,lod ? std::max(lod,2) : 1);
    }
    if (s.canvas) {
      Vec3 rear = deckAt(h,.61f,.78f), bow = deckAt(h,.89f,.81f);
      rear.y += .24f; bow.y += .13f;
      g.quad(port(rear),rear,bow,port(bow),s.accent,Cloth);
      if (!lod) {
        Vec3 drop{0,.26f,0};
        sides(g,rear-drop,bow-drop,bow,rear,s.accent,Cloth);
        g.quad(port(rear)-drop,rear-drop,rear,port(rear),s.accent,Cloth);
      }
    } else if (s.kind == Launch && lod < 3) {
      Vec3 a{.6f,h.D+.42f,-L*.24f+.45f}, b{.48f,a.y,-L*.24f-.45f}, drop{0,.36f,0};
      g.quad(port(a),a,b,port(b),kIvory,Paint);
      g.quad(port(a)-drop,a-drop,a,port(a),kWhite,Paint);
      if (lod < 2) {
        sides(g,a-drop,b-drop,b,a,kWhite,Paint);
        g.quad(b-drop,port(b)-drop,port(b),b,kWhite,Paint);
      }
    }
  }
  for (int k = 0; k < s.outboards; k++) {
    float x = s.outboards == 1 ? 0.f : (k ? .42f : -.42f);
    Color cowl = s.d.cls == 2 || s.top.x < .5f ? kWhite : kChar;
    outboard(g, h, x, s.d.cls == 2 ? 1.f : .75f, cowl, lod);
  }
  if (!s.outboards) {
    Vec3 a{B*.37f,.36f,L*.5f+.55f}, b{a.x,a.y,L*.5f-.21f};
    g.quad(port(a),a,b,port(b),kTeak,Wood);
    if (!lod) g.quad(port(a)-Vec3{0,.13f,0},a-Vec3{0,.13f,0},a,port(a),kWhite,Paint);
  }
  if (lod) return;
  rails(g, h, .65f,.98f, express ? .55f : .45f, .08f);
  if (s.kind != Rib) for (float t : {.3f,.55f}) for (int k : {-1,1}) {
    Vec3 p = deckAt(h,t,float(k));
    Vec3 buoy{p.x+k*.12f,p.y*.45f,p.z};
    fender(g, buoy, s.top.x < .5f ? kWhite : kNavy);
    spar(g, buoy+Vec3{0,.30f,0},p,.016f,kNavy,0);
  }
  if (s.d.cls == 2) flag(g, deckAt(h,.12f,.78f), 1.34f);
}

}  // namespace
}  // namespace pearl::streetlife::kit

namespace pearl::streetlife::fleet {
using namespace kit;
const Design& design(int i) { return spec(i).d; }
Vec3 tiePoint(int i, bool bow, int side) { return deckCleat(spec(i), bow, side) + Vec3{0,.04f,0}; }
int first(int cls) { for (int i = 0; i < kDesigns; i++) if (spec(i).d.cls == cls) return i; return 0; }
int pick(int cls, float r, uint32_t avoid) {
  int ids[kDesigns], n = 0;
  for (int i = 0; i < kDesigns; i++) if (spec(i).d.cls == cls) ids[n++] = i;
  if (!n) return 0;
  int selected = ids[std::clamp(int(r * n), 0, n - 1)];
  if (!(avoid & (1u << selected))) return selected;
  float other = r * n - std::floor(r * n);
  int count = 0;
  for (int i = 0; i < n; ++i) if (!(avoid & (1u << ids[i]))) ids[count++] = ids[i];
  return count ? ids[std::min(int(other * count), count - 1)] : selected;
}
Mesh yacht(int i, int lod) {
  Geo g;
  const Spec& s = spec(i);
  lod = std::clamp(lod, 0, int(Distant));
  if (s.kind == Dhow) dhow(g, s, lod);
  else if (s.d.cls <= 1) bigBoat(g, s, lod);
  else smallBoat(g, s, lod);
  if (lod == Near) for (int side : {-1,1}) for (bool bow : {false,true}) cleat(g, deckCleat(s,bow,side));
  return std::move(g.m);
}
}  // namespace pearl::streetlife::fleet

namespace pearl::streetlife::kit {
// kit::boat keeps its contract: the representative design of each class
Mesh boat(int type, int lod) { return fleet::yacht(fleet::first(std::clamp(type, 0, kBoatTypes - 1)), lod); }

// ---------------------------------------------------------------- furniture
Mesh hydrant() {
  Geo g;
  Color red = C(.72f, .06f, .05f), dark = C(.45f, .05f, .04f);
  g.lathe({0, 0, 0}, {0, 1, 0}, {{0.17f, 0}, {0.17f, 0.04f}, {0.12f, 0.06f}, {0.105f, 0.09f}, {0.1f, 0.5f}, {0.115f, 0.52f},
                                 {0.115f, 0.57f}, {0.1f, 0.6f}, {0.085f, 0.68f}, {0.05f, 0.73f}, {0.0f, 0.745f}}, red, Paint, 14, false, 35);
  g.tube({0, 0.73f, 0}, {0, 0.79f, 0}, 0.025f, dark, Paint, 5);                                  // operating nut
  for (int s = -1; s <= 1; s += 2) {                                                             // side outlets with caps
    g.tube({0, 0.40f, 0}, {s * 0.17f, 0.40f, 0}, 0.045f, red, Paint, 10);
    g.tube({s * 0.17f, 0.40f, 0}, {s * 0.2f, 0.40f, 0}, 0.055f, dark, Paint, 6);
  }
  g.tube({0, 0.36f, 0}, {0, 0.36f, -0.17f}, 0.06f, red, Paint, 10);                              // pumper outlet
  g.tube({0, 0.36f, -0.17f}, {0, 0.36f, -0.2f}, 0.07f, dark, Paint, 6);
  for (int k = 0; k < 6; k++) { float a = k * PI / 3; g.box({0.135f * std::cos(a), 0.05f, 0.135f * std::sin(a)}, {0.03f, 0.02f, 0.03f}, dark, Metal); }
  return std::move(g.m);
}
Mesh guardU() {
  Geo g;
  std::vector<Vec3> p;
  const float w = 0.25f, h = 0.78f, r = 0.12f;
  p.push_back({-w, -0.05f, 0});
  p.push_back({-w, h - r, 0});
  for (int k = 1; k < 8; k++) { float a = PI - PI * k / 8; p.push_back({(w - r) * (a > PI * 0.5f ? -1.f : 1.f) + r * std::cos(a) * 1.f, h - r + r * std::sin(a), 0}); }
  p.clear();  // rebuild cleanly: left leg, arc of radius w, right leg
  p.push_back({-w, -0.05f, 0});
  p.push_back({-w, h - w, 0});
  for (int k = 1; k < 10; k++) { float a = PI - PI * k / 10; p.push_back({w * std::cos(a), h - w + w * std::sin(a), 0}); }
  p.push_back({w, h - w, 0});
  p.push_back({w, -0.05f, 0});
  g.pipe(p, 0.03f, C(.75f, .07f, .06f), Paint, 8);
  for (int s = -1; s <= 1; s += 2) g.box({s * w, 0.005f, 0}, {0.1f, 0.012f, 0.1f}, C(.5f, .06f, .05f), Metal);
  return std::move(g.m);
}
Mesh bin() {
  Geo g;
  Color c = C(.1f, .22f, .15f);
  g.lathe({0, 0, 0}, {0, 1, 0}, {{0.2f, 0}, {0.22f, 0.04f}, {0.23f, 0.8f}, {0.25f, 0.82f}, {0.25f, 0.88f}, {0.18f, 0.95f}, {0.0f, 0.97f}}, c, Paint, 14, false, 30);
  g.box({0, 0.84f, -0.23f}, {0.18f, 0.06f, 0.04f}, C(.03f, .03f, .03f), Metal);
  return std::move(g.m);
}
Mesh chainPost() {
  Geo g;
  Color k = C(.03f, .03f, .035f), gold = C(.8f, .62f, .25f);
  g.lathe({0, 0, 0}, {0, 1, 0}, {{0.09f, 0}, {0.09f, 0.06f}, {0.06f, 0.1f}, {0.045f, 0.16f}, {0.042f, 0.78f}, {0.055f, 0.8f}, {0.055f, 0.84f}, {0.0f, 0.845f}}, k, Metal, 10, false, 35);
  g.sphere({0, 0.89f, 0}, {0.05f, 0.05f, 0.05f}, gold, Metal, 10, 6);
  g.torus({0, 0.8f, 0}, {0, 1, 0}, 0.055f, 0.008f, gold, Metal, 12, 4);
  return std::move(g.m);
}
Mesh cone() {
  Geo g;
  g.box({0, 0.015f, 0}, {0.38f, 0.03f, 0.38f}, C(.05f, .05f, .05f), Tyre);
  g.cone({0, 0.03f, 0}, {0, 0.32f, 0}, 0.15f, 0.085f, C(.95f, .35f, .05f), Paint, 12);
  g.cone({0, 0.32f, 0}, {0, 0.46f, 0}, 0.085f, 0.055f, C(.95f, .95f, .93f), Paint, 12);
  g.cone({0, 0.46f, 0}, {0, 0.7f, 0}, 0.055f, 0.012f, C(.95f, .35f, .05f), Paint, 12);
  return std::move(g.m);
}
}  // namespace pearl::streetlife::kit
