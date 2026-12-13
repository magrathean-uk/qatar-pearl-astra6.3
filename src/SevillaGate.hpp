#pragma once
// Private to StreetLife.cpp. Sevilla Street entrance to the coral Ministry of Interior traffic building
// (OSM 489619959), Drive 23 Q_8666 .. Q_8682 (docs/SevillaGate.md): two cream gate piers with dark inset plaques,
// layered caps and ribbed pineapple finials either side of the mapped mouth (way 489611783), and the wine red UDC
// direction slab on the verge to the driver's right on eastbound Pearl Boulevard (s 1681.5). Static, visual only:
// no props, no colliders, nothing on tarmac. Sites come from the mapped geometry, not the raw optical fixes.
#include "Geo.hpp"
#include <cmath>
#include <cstdint>
#include <vector>

namespace pearl::streetlife::sevillagate {
constexpr int64_t kMouth = 489611783, kBoulevard = 151530856, kPlot = 489619959;
constexpr Vec3 kMouthNodes[3]{{230.45f, 0, -74.44f}, {228.41f, 0, -83.57f}, {227.52f, 0, -92.02f}};
constexpr Vec3 kBlvdNodes[2]{{187.51f, 0, -117.07f}, {199.44f, 0, -115.01f}};
// Pier offsets from the mapped centreline. East: back of the verge pavement, on the grass strip. West: the mapped
// footway 771845170 runs 7.6 m out and the implicit pavement reaches 6.6 m, so the west pier stands beyond the walk.
constexpr float kGateZ = -87.f, kWest = 10.0f, kEast = 7.5f;
constexpr float kPierW = .95f, kPierTip = 4.10f, kFoot = .62f;  // kFoot: half width of the plinth
constexpr Vec3 kPanel{191.67f, 0, -106.20f};
constexpr float kPanelW = 1.10f, kPanelH = 3.0f, kPanelT = .22f;
// Ground registered on the game terrain mesh (eastTerrain28 probe): west pier, east pier, slab.
constexpr float kGroundW = -.105f, kGroundE = -.055f, kGroundP = -.105f, kSink = .08f;

struct Site { Vec3 p; float yaw = 0; };
struct Sites { bool ok = false; Site pier[2]; Site panel; };

inline bool sameNode(Vec3 a, Vec3 b) { return std::hypot(a.x - b.x, a.z - b.z) < .05f; }
// Sites from the mapped mouth and boulevard. Any changed node, id or tag leaves ok false (nothing is built).
inline Sites locate(const MapData& map) {
  const Way *mouth = nullptr, *blvd = nullptr; bool plot = false;
  for (const Way& w : map.ways) {
    if (w.id == kMouth && w.get("pearl") == "road" && w.get("name:en") == "Sevilla Street") mouth = &w;
    if (w.id == kBoulevard && w.get("pearl") == "road") blvd = &w;
    plot |= w.id == kPlot && w.closed && w.get("pearl") == "building" && w.get("addr:street") == "Sevilla Street";
  }
  Sites s;
  if (!mouth || !blvd || !plot || mouth->pts.size() != 3) return s;
  for (int k = 0; k < 3; k++) if (!sameNode(mouth->pts[k], kMouthNodes[k])) return s;
  bool seg = false;
  for (size_t k = 1; k < blvd->pts.size(); k++) seg |= sameNode(blvd->pts[k - 1], kBlvdNodes[0]) && sameNode(blvd->pts[k], kBlvdNodes[1]);
  if (!seg) return s;
  Vec3 a = mouth->pts[1], b = mouth->pts[2], c = a + (b - a) * ((kGateZ - a.z) / (b.z - a.z));
  Vec3 out = unit(Vec3{b.x - a.x, 0, b.z - a.z});              // towards the boulevard: the plaques face it
  float yaw = std::atan2(out.x, -out.z);
  Vec3 r = right(yaw);
  s.pier[0] = {c - r * kWest + Vec3{0, kGroundW, 0}, yaw};
  s.pier[1] = {c + r * kEast + Vec3{0, kGroundE, 0}, yaw};
  Vec3 d = unit(blvd->pts[1] - blvd->pts[0]);
  for (size_t k = 1; k < blvd->pts.size(); k++) if (sameNode(blvd->pts[k - 1], kBlvdNodes[0])) d = unit(blvd->pts[k] - blvd->pts[k - 1]);
  s.panel = {kPanel + Vec3{0, kGroundP, 0}, std::atan2(-d.x, d.z)};  // face turned back towards approaching drivers
  s.ok = true;
  return s;
}

// Quad whose normal is turned towards want.
inline void face(Geo& g, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 want, Color col, Material mt) {
  if (dot(cross(c - a, d - b), want) < 0) g.quad(d, c, b, a, col, mt); else g.quad(a, b, c, d, col, mt);
}

// Gate pier, about 500 vertices. Local: base centre at ground, plaque on the -z face, tip at kPierTip.
inline void pier(Geo& g, Site s) {
  const Color cream{.90f, .84f, .71f}, shade{.80f, .73f, .60f}, dark{.05f, .05f, .055f}, brass{.62f, .47f, .22f};
  Geo::Mark mk = g.mark();
  g.box({0, .12f - kSink * .5f, 0}, {kFoot * 2, .24f + kSink, kFoot * 2}, shade, Stucco);  // foot
  g.box({0, .295f, 0}, {1.08f, .13f, 1.08f}, cream, Stucco);
  g.box({0, 1.66f, 0}, {kPierW, 2.72f, kPierW}, cream, Stucco);                            // shaft .30 .. 3.02
  const float zf = -kPierW * .5f;  // plaque face; boxes reach out of it and are rooted 4 cm inside (no shared plane)
  auto proud = [&](float y, float w, float h, float out, Color c, Material m) { g.box({0, y, zf - out * .5f + .02f}, {w, h, out + .04f}, c, m); };
  proud(2.28f, .54f, .64f, .012f, shade, Stucco);
  proud(2.28f, .42f, .52f, .024f, dark, Metal);
  proud(2.30f, .11f, .15f, .032f, brass, Metal);
  g.box({0, 3.05f, 0}, {1.06f, .10f, 1.06f}, cream, Stucco);                               // layered cap
  g.box({0, 3.15f, 0}, {1.20f, .12f, 1.20f}, shade, Stucco);
  g.box({0, 3.24f, 0}, {1.00f, .08f, 1.00f}, cream, Stucco);
  const float y0 = 3.27f;
  const std::vector<GeoPt> fin{{0, 0}, {.30f, 0}, {.30f, .07f}, {.21f, .13f}, {.17f, .22f}, {.25f, .34f}, {.29f, .46f},
                               {.26f, .58f}, {.19f, .68f}, {.10f, .75f}, {.045f, .79f}, {0, kPierTip - y0}};
  g.lathe({0, y0, 0}, {0, 1, 0}, fin, cream, Stucco, 10, false, 35);
  for (int k = 0; k < 6; k++) {                                                             // shell ribs
    float a = k * 1.0471976f; std::vector<Vec3> rib;
    for (int j = 4; j <= 9; j++) rib.push_back({std::cos(a) * (fin[j].x + .006f), y0 + fin[j].y, std::sin(a) * (fin[j].x + .006f)});
    g.pipe(rib, .018f, shade, Stucco, 3);
  }
  g.transform(mk, s.p, s.yaw);
}

// UDC direction slab, about 650 vertices. Local: front -z, base at ground. Seen from the front, viewer right is -x.
inline void panel(Geo& g, Site s) {
  const Color wine{.42f, .055f, .085f}, pale{.93f, .90f, .84f}, white{.95f, .95f, .93f}, lat{.88f, .84f, .76f};
  Geo::Mark mk = g.mark();
  const float W = kPanelW * .5f, t = kPanelT * .5f, yb = .45f, band = .10f;
  auto top = [&](float x) { return kPanelH - .28f * (1 - std::sin(1.5707963f * (W - x) / (2 * W))); };  // rises to viewer right
  const int N = 8;
  for (int k = 0; k < N; k++) {
    float x0 = -W + 2 * W * k / N, x1 = -W + 2 * W * (k + 1) / N, t0 = top(x0), t1 = top(x1);
    face(g, {x0, yb, -t}, {x1, yb, -t}, {x1, t1 - band, -t}, {x0, t0 - band, -t}, {0, 0, -1}, wine, Paint);
    face(g, {x0, t0 - band, -t}, {x1, t1 - band, -t}, {x1, t1, -t}, {x0, t0, -t}, {0, 0, -1}, pale, Paint);
    face(g, {x0, yb, t}, {x1, yb, t}, {x1, t1, t}, {x0, t0, t}, {0, 0, 1}, wine, Paint);
    face(g, {x0, t0, -t}, {x1, t1, -t}, {x1, t1, t}, {x0, t0, t}, {0, 1, 0}, pale, Paint);
  }
  face(g, {W, yb, -t}, {W, yb, t}, {W, top(W), t}, {W, top(W), -t}, {1, 0, 0}, wine, Paint);
  face(g, {-W, yb, -t}, {-W, yb, t}, {-W, top(-W), t}, {-W, top(-W), -t}, {-1, 0, 0}, wine, Paint);
  face(g, {-W, yb, -t}, {W, yb, -t}, {W, yb, t}, {-W, yb, t}, {0, -1, 0}, wine, Paint);
  // Strokes stand 8 mm proud of the face and are rooted 8 mm inside it.
  auto bar = [&](Vec3 a, Vec3 b, float w, float depth, Color c, Material m) {  // flat bar in the board plane
    Vec3 X = unit(b - a), Z{0, 0, 1}, Y = cross(Z, X);
    g.boxAxes((a + b) * .5f, X, Y, Z, {length(b - a) * .5f, w * .5f, depth * .5f}, c, m);
  };
  auto stroke = [&](float ax, float ay, float bx, float by, float w = .035f) { bar({ax, ay, -t}, {bx, by, -t}, w, .016f, white, Paint); };
  const float L = .30f, Y0 = 2.30f, Y1 = 2.52f, sw = .14f;    // UDC across the upper board, letters read from viewer left (+x)
  stroke(L, Y1, L, Y0 + .03f); stroke(L - sw, Y1, L - sw, Y0 + .03f); stroke(L + .017f, Y0 + .017f, L - sw - .017f, Y0 + .017f);  // U
  float D = L - .20f;
  stroke(D, Y1, D, Y0); stroke(D + .017f, Y1 - .017f, D - sw + .03f, Y1 - .017f); stroke(D + .017f, Y0 + .017f, D - sw + .03f, Y0 + .017f);
  stroke(D - sw + .03f, Y1 - .017f, D - sw, Y1 - .06f); stroke(D - sw, Y1 - .06f, D - sw, Y0 + .06f); stroke(D - sw, Y0 + .06f, D - sw + .03f, Y0 + .017f);  // D
  float C = D - .20f;
  stroke(C, Y1 - .03f, C, Y0 + .03f); stroke(C + .017f, Y1 - .017f, C - sw, Y1 - .017f); stroke(C + .017f, Y0 + .017f, C - sw, Y0 + .017f);  // C
  for (float y : {1.92f, 1.50f, 1.08f}) {                       // three stacked chevrons towards viewer right
    stroke(-.24f, y + .09f, -.35f, y, .04f); stroke(-.35f, y, -.24f, y - .09f, .04f);
  }
  // Pale lattice foot: frame and crossed laths under the board.
  const float fw = W - .04f, ft = t * .7f;
  for (float x : {fw - .03f, -fw + .03f}) g.box({x, (yb + .01f - kSink) * .5f, 0}, {.06f, yb + .01f + kSink, ft * 2}, lat, Stucco);
  g.box({0, yb - .015f, 0}, {2 * fw - .12f, .05f, ft * 1.8f}, lat, Stucco);
  g.box({0, .045f - kSink * .5f, 0}, {2 * fw - .12f, .09f + kSink, ft * 1.8f}, lat, Stucco);
  for (int k = 0; k < 4; k++) {
    float xa = -fw + .06f + k * (2 * fw - .12f) / 4, xb = xa + (2 * fw - .12f) / 4;
    bar({xa, .08f, 0}, {xb, yb - .03f, 0}, .03f, ft * 1.5f, lat, Stucco);
    bar({xb, .08f, 0}, {xa, yb - .03f, 0}, .03f, ft * 1.3f, lat, Stucco);
  }
  g.transform(mk, s.p, s.yaw);
}
}  // namespace pearl::streetlife::sevillagate
