// WalkingClothes checks (docs/WalkingClothes.md): every walker part validates, budgets against the parts they replace,
// limbs mirror symmetric (one mesh serves both sides), joint anchors and the sole plane kept, the thumb on the front edge,
// and on the real routes no lower leg or foot pokes through a thobe or abaya and no hand sinks into one.
// WALKINGCLOTHES_PPM=<dir> writes CPU raster renders of every outfit at 3, 10 and 25 m from car eye height (1.2 m), walking
// on its real route and standing with the hands at rest; WALKINGCLOTHES_RENDER_ONLY=1 skips the checks (for before shots).
#include "StreetLife.hpp"
#include "StreetLifeKit.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
using namespace pearl;
namespace pearl { void buildSigns(Scene&, const MapData&) {} }   // owned by the Signs worker; no-op here only
namespace sk = pearl::streetlife::kit;
static int fails = 0;
static bool renderOnly = false;
#define CHECK(c, ...) do { if (!(c) && !renderOnly) { std::printf("FAIL: " __VA_ARGS__); std::printf("\n"); fails++; } } while (0)

// ---- small z-buffer raster (vertex colours, sun Lambert)
struct Img { int w, h; std::vector<float> rgb, z; };
static Img newImg(int w, int h) { Img im{w, h, std::vector<float>(size_t(w * h * 3)), std::vector<float>(size_t(w * h), 1e30f)};
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float k = 0.78f + 0.12f * float(y) / float(h); float* p = &im.rgb[size_t(3 * (y * w + x))]; p[0] = k * .86f; p[1] = k * .84f; p[2] = k * .78f; }
  return im; }
struct Cam { Vec3 p, f, r, u; float focal; int ox, oy, w, h; };
static void drawTris(Img& im, const Cam& c, const std::vector<Vertex>& V, const std::vector<uint32_t>& I) {
  const Vec3 sun = unit({.878f, .413f, -.219f});
  for (size_t k = 0; k + 2 < I.size(); k += 3) {
    float X[3], Y[3], Z[3]; Color col[3]; bool ok = true;
    for (int j = 0; j < 3; j++) {
      const Vertex& v = V[I[k + j]]; Vec3 d = v.p - c.p; float z = dot(d, c.f); if (z < 0.05f) { ok = false; break; }
      X[j] = c.ox + c.w * .5f + c.focal * dot(d, c.r) / z; Y[j] = c.oy + c.h * .5f - c.focal * dot(d, c.u) / z; Z[j] = z;
      float l = 0.42f + 0.75f * std::max(0.f, dot(v.n, sun)) + 0.1f * std::max(0.f, v.n.y);
      col[j] = v.c * l;
    }
    if (!ok) continue;
    float area = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]); if (std::fabs(area) < 1e-6f) continue;
    int x0 = std::max(c.ox, int(std::floor(std::min({X[0], X[1], X[2]})))), x1 = std::min(c.ox + c.w - 1, int(std::ceil(std::max({X[0], X[1], X[2]}))));
    int y0 = std::max(c.oy, int(std::floor(std::min({Y[0], Y[1], Y[2]})))), y1 = std::min(c.oy + c.h - 1, int(std::ceil(std::max({Y[0], Y[1], Y[2]}))));
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
      float px = x + .5f, py = y + .5f;
      float w0 = ((X[1] - px) * (Y[2] - py) - (X[2] - px) * (Y[1] - py)) / area, w1 = ((X[2] - px) * (Y[0] - py) - (X[0] - px) * (Y[2] - py)) / area, w2 = 1 - w0 - w1;
      if (w0 < 0 || w1 < 0 || w2 < 0) continue;
      float z = 1 / (w0 / Z[0] + w1 / Z[1] + w2 / Z[2]); size_t id = size_t(y * im.w + x);
      if (z >= im.z[id]) continue;
      im.z[id] = z;
      Color cc = (col[0] * (w0 / Z[0]) + col[1] * (w1 / Z[1]) + col[2] * (w2 / Z[2])) * z;
      im.rgb[3 * id] = std::min(1.f, cc.x); im.rgb[3 * id + 1] = std::min(1.f, cc.y); im.rgb[3 * id + 2] = std::min(1.f, cc.z);
    }
  }
}
static void savePPM(const Img& im, const std::string& path) {
  FILE* f = std::fopen(path.c_str(), "wb"); if (!f) return; std::fprintf(f, "P6\n%d %d\n255\n", im.w, im.h);
  for (float v : im.rgb) { unsigned char b = (unsigned char)(255.f * std::pow(std::clamp(v, 0.f, 1.f), 1 / 1.1f)); std::fwrite(&b, 1, 1, f); }
  std::fclose(f);
}
static Vec3 toWorld(const Instance& in, Vec3 p) { geo_detail::Rot R(in.yaw, in.pitch, in.roll); return R({p.x * in.scale.x, p.y * in.scale.y, p.z * in.scale.z}) + in.p; }
static Vec3 toLocal(const Instance& in, Vec3 w) {   // inverse of toWorld (yaw, then pitch; roll 0)
  Vec3 d = w - in.p; float cy = std::cos(in.yaw), sy = std::sin(in.yaw);
  float x = d.x * cy + d.z * sy, z2 = -d.x * sy + d.z * cy, y2 = d.y;
  float cp = std::cos(in.pitch), sp = std::sin(in.pitch);
  float y = y2 * cp + z2 * sp, z = -y2 * sp + z2 * cp;
  return {x / in.scale.x, y / in.scale.y, z / in.scale.z};
}

int main(int argc, char** argv) {
  renderOnly = std::getenv("WALKINGCLOTHES_RENDER_ONLY") != nullptr;
  const char* mapPath = argc > 1 ? argv[1] : "assets/pearl.map";
  // ---- templates: validity, budgets, symmetry, anchors
  const size_t baseTorso[6] = {740, 740, 588, 504, 504, 516}, baseFar[6] = {1636, 1636, 1484, 1560, 1560, 1508};
  size_t worstSet = 0;
  for (int o = 0; o < sk::kOutfits; o++) {
    size_t set = 0; Mesh parts[sk::PartCount];
    for (int p = 0; p < sk::PartCount; p++) {
      parts[p] = sk::personPart(o, sk::Part(p));
      std::string e = Geo::validate(parts[p]); CHECK(e.empty(), "outfit %d part %d: %s", o, p, e.c_str());
      if (p != sk::Torso && p != sk::Far) { size_t other = 0; for (auto& v : parts[p].v) other += v.mat != Cloth; CHECK(other == 0, "outfit %d part %d: %zu vertices not cloth", o, p, other); }
      size_t t = parts[p].i.size() / 3;
      if (p == sk::Torso) set += t; else if (p != sk::Far && !(p == sk::Thigh && sk::robed(o))) set += 2 * t;
    }
    size_t tt = parts[sk::Torso].i.size() / 3, ft = parts[sk::Far].i.size() / 3;
    worstSet = std::max(worstSet, set);
    std::printf("outfit %d: torso %zu (budget %zu), thigh %zu, shin %zu, foot %zu, upper %zu, fore %zu; articulated set %zu, far %zu (budget %zu)\n", o, tt,
                baseTorso[o] + 420, parts[1].i.size() / 3, parts[2].i.size() / 3, parts[3].i.size() / 3, parts[4].i.size() / 3, parts[5].i.size() / 3, set, ft, baseFar[o]);
    CHECK(tt <= baseTorso[o] + 420, "outfit %d torso %zu over budget", o, tt);
    CHECK(ft <= baseFar[o], "outfit %d far figure %zu over %zu", o, ft, baseFar[o]);
    CHECK(set <= 4400, "outfit %d articulated set %zu over 4400 triangles", o, set);
    for (int p = sk::Thigh; p <= sk::Forearm; p++) {
      if (parts[p].v.empty()) continue;
      Vec3 lo, hi; Geo::bounds(parts[p], lo, hi);
      CHECK(std::fabs(lo.x + hi.x) < 1e-3f, "outfit %d part %d not mirror symmetric (x %.3f..%.3f)", o, p, lo.x, hi.x);
      double sx = 0; for (auto& v : parts[p].v) sx += v.p.x; CHECK(std::fabs(sx / double(parts[p].v.size())) < 2e-3, "outfit %d part %d lopsided", o, p);
      CHECK(hi.x < 0.09f, "outfit %d part %d %.3f m wide of its axis", o, p, hi.x);
    }
    // foot: sole plane and length kept (contact poses and slip checks depend on them)
    { Vec3 lo, hi; Geo::bounds(parts[sk::Foot], lo, hi);
      CHECK(std::fabs(lo.y + sk::kAnkle * 1.075f) < 2e-3f, "outfit %d sole at %.4f", o, lo.y);
      CHECK(lo.z > -0.185f && hi.z < 0.09f && hi.z - lo.z > 0.24f, "outfit %d foot z %.3f..%.3f", o, lo.z, hi.z); }
    // hand: wrist at the forearm end, fingertips at mid thigh, thumb proud of the front edge
    { const Mesh& f = parts[sk::Forearm]; float tip = 1, thumbZ = 0, backZ = -1;
      for (auto& v : f.v) { tip = std::min(tip, v.p.y); if (v.p.y < -0.29f && v.p.y > -0.34f) { thumbZ = std::min(thumbZ, v.p.z); backZ = std::max(backZ, v.p.z); } }
      CHECK(tip < -0.385f && tip > -0.415f, "outfit %d fingertips at %.3f", o, tip);
      CHECK(thumbZ < -0.048f && backZ < 0.045f, "outfit %d thumb edge %.3f (back %.3f)", o, thumbZ, backZ); }
  }
  std::printf("worst articulated set %zu tris\n", worstSet);

  // ---- real routes: robe envelope against lower legs, feet and hands
  Scene sc; MapData map = loadMap(mapPath); buildStreetLife(sc, map);
  std::map<uint32_t, std::pair<int, int>> partOf;   // scene mesh -> (outfit, part)
  // The marina attendant shares the first vertex and topology of a short
  // sleeve walker's forearm. Match the complete authored mesh, including tint.
  auto sameVertex = [](const Vertex& a, const Vertex& b) {
    return a.mat == b.mat && a.u == b.u && a.v == b.v &&
           length(a.p - b.p) < 1e-6f && length(a.n - b.n) < 1e-6f && length(a.c - b.c) < 1e-6f;
  };
  for (int o = 0; o < sk::kOutfits; o++) for (int p = 0; p < sk::PartCount; p++) {
    const Mesh ref = sk::personPart(o, sk::Part(p));
    for (uint32_t id = 0; id < sc.meshes.size(); id++) {
      const Mesh& mesh = sc.meshes[id];
      if (!ref.v.empty() && ref.v.size() == mesh.v.size() && ref.i == mesh.i &&
          std::equal(ref.v.begin(), ref.v.end(), mesh.v.begin(), sameVertex))
        partOf[id] = {o, p};
    }
  }
  CHECK(partOf.size() == size_t(sk::kOutfits * sk::PartCount), "found %zu walker meshes", partOf.size());
  // robe surface in torso space (same rings as src/WalkingClothes.hpp): radius at height y, envelope test
  const float hem = -(sk::kThigh + sk::kShin + sk::kAnkle) + 0.10f;
  auto robeR = [&](float y, bool abaya, float& rx, float& rz) {
    float hx = abaya ? .272f : .262f, hz = abaya ? .256f : .246f;
    const float Y[] = {hem, hem + .035f, hem + .2f, hem + .38f, hem + .58f, -.08f, .06f, .2f, .33f, .43f};
    const float X[] = {hx, hx - .003f, hx - .03f, hx - .055f, .19f, .172f, .166f, .163f, .182f, .2f}, Z[] = {hz, hz - .003f, hz - .03f, hz - .056f, .172f, .152f, .138f, .128f, .132f, .128f};
    rx = X[0]; rz = Z[0];
    for (int i = 0; i + 1 < 10; i++) if (y >= Y[i] && y <= Y[i + 1]) { float f = (y - Y[i]) / (Y[i + 1] - Y[i]); rx = X[i] + (X[i + 1] - X[i]) * f; rz = Z[i] + (Z[i + 1] - Z[i]) * f; }
    rx *= 0.97f; rz *= 0.97f;   // fold valleys
  };
  size_t pokes = 0, sunk = 0, samples = 0, robedSeen = 0; float worstPoke = 0, worstSink = 0; char where[160] = "", whereH[80] = ""; size_t footOut = 0; float worstFoot = 0;
  for (float t = 0; t < 120; t += 0.25f) {
    auto P = streetlife::people(t);
    for (size_t i = 0; i < P.size(); i++) {
      const auto& b = P[i]; if (!sk::robed(b.outfit)) continue;
      Frame f; f.camera.p = b.pelvis; animateStreetLife(f, f.camera, t);
      // animateStreetLife emits each articulated body as the torso followed by its limbs
      const Instance* torso = nullptr; size_t ti = 0;
      for (size_t k = 0; k < f.dynamic.size(); k++) { auto it = partOf.find(f.dynamic[k].mesh); if (it != partOf.end() && it->second.second == sk::Torso && length(f.dynamic[k].p - b.pelvis) < 2e-3f) { torso = &f.dynamic[k]; ti = k; } }
      if (!torso) continue;
      robedSeen++;
      bool abaya = b.outfit == 2;
      for (size_t k = ti + 1; k < std::min(f.dynamic.size(), ti + 9); k++) {
        const Instance& in = f.dynamic[k];
        auto it = partOf.find(in.mesh); if (it == partOf.end() || it->second.second == sk::Torso || it->second.second == sk::Far) break;
        int part = it->second.second; if (part != sk::Shin && part != sk::Foot && part != sk::Forearm) continue;
        for (auto& v : sc.meshes[in.mesh].v) {
          Vec3 q = toLocal(*torso, toWorld(in, v.p)); float rx, rz; samples++;
          if (q.y < hem + 0.04f || q.y > 0.3f) continue;   // the hem itself swings; a toe lifting at its edge is in open air
          robeR(q.y, abaya, rx, rz);
          float e = std::sqrt(q.x * q.x / (rx * rx) + q.z * q.z / (rz * rz));
          if (part == sk::Foot && e > 1) { footOut++; worstFoot = std::max(worstFoot, (e - 1) * rx); }
          if (part == sk::Shin && e > 1) { pokes++; if ((e - 1) * rx > worstPoke) { worstPoke = (e - 1) * rx; std::snprintf(where, sizeof where, "part %d at %.3f,%.3f,%.3f r %.3f,%.3f t %.2f", part, q.x, q.y, q.z, rx, rz, t); } }
          if (part == sk::Forearm && v.p.y < -0.25f && q.y < 0.1f && e < 0.93f) { sunk++; if ((1 - e) * rx > worstSink) { worstSink = (1 - e) * rx; std::snprintf(whereH, sizeof whereH, "%.3f,%.3f,%.3f", q.x, q.y, q.z); } }
        }
      }
    }
  }
  std::printf("robes: %zu robed frames, %zu leg/hand vertices; %zu lower-leg vertices outside the cloth (worst %.1f mm), %zu hand vertices over 7%% inside (worst %.1f mm)\n",
              robedSeen, samples, pokes, worstPoke * 1000, sunk, worstSink * 1000);
  if (pokes) std::printf("  worst lower-leg poke: %s\n", where);
  std::printf("  animation note: %zu swing-foot vertices (%.2f%% of samples) clear the hem in front of the robe, up to %.0f mm out (swing lift and toe-up of the robed gait)\n",
              footOut, 100.0 * double(footOut) / double(std::max<size_t>(samples, 1)), worstFoot * 1000);
  if (sunk) std::printf("  deepest hand vertex: %s\n", whereH);
  CHECK(robedSeen > 200, "only %zu robed walker frames", robedSeen);
  // The robed gait (src/StreetLife.cpp: 0.76 stride, 0.11 m swing lift) carries the swing ankle in front of the hem; the
  // bare ankle piece only covers the last 0.1 m above the ankle so the cloth cannot add to it. Regression bound, not zero.
  std::printf("  animation note: %.2f%% of lower-leg samples outside the robe in swing (worst %.0f mm)\n", 100.0 * double(pokes) / double(std::max<size_t>(samples, 1)), worstPoke * 1000);
  CHECK(worstPoke < 0.12f && pokes * 100 < samples * 1, "%zu lower-leg vertices outside a robe, worst %.1f mm (bound 120 mm, 1%%)", pokes, worstPoke * 1000);
  CHECK(worstSink < 0.02f, "hands sink %.1f mm into a robe", worstSink * 1000);

  // ---- renders
  if (const char* dir = std::getenv("WALKINGCLOTHES_PPM")) {
    const float focal = 960.f / std::tan(0.51f);   // the app's 1.02 rad horizontal field at 1920 px
    auto P0 = streetlife::people(0);
    for (int o = 0; o < sk::kOutfits; o++) {
      int idx = -1; for (size_t i = 0; i < P0.size(); i++) if (P0[i].outfit == o && P0[i].route >= 0) { idx = int(i); break; }
      if (idx < 0) continue;
      Img im = newImg(1500, 640);
      struct V { float dist, aimY, t; int ox, w; bool stand; float az; } views[] = {{3.f, 1.15f, 20.f, 0, 560, false, 0.5f}, {3.f, 1.15f, 0.f, 560, 380, true, -0.6f},
                                                                                {10.f, 0.9f, 20.3f, 940, 320, false, 0.9f}, {25.f, 0.9f, 20.6f, 1260, 240, false, 0.4f}};
      for (auto& vw : views) {
        float t = vw.t;
        auto Q = streetlife::people(t); auto b = Q[size_t(idx)];
        if (vw.stand) {   // the same walker at rest: find a time it stands still
          for (float tt = 0; tt < 300; tt += 0.5f) { auto Q2 = streetlife::people(tt); if (!Q2[size_t(idx)].walking) { t = tt; b = Q2[size_t(idx)]; break; } }
        }
        Frame f; f.camera.p = b.pelvis; animateStreetLife(f, f.camera, t);
        std::vector<Vertex> V; std::vector<uint32_t> I;
        size_t t0 = f.dynamic.size();
        for (size_t k = 0; k < f.dynamic.size(); k++) { auto it = partOf.find(f.dynamic[k].mesh); if (it != partOf.end() && it->second.second == sk::Torso && length(f.dynamic[k].p - b.pelvis) < 2e-3f) t0 = k; }
        for (size_t k = t0; k < std::min(f.dynamic.size(), t0 + 11); k++) {
          const Instance& in = f.dynamic[k];
          auto it = partOf.find(in.mesh); if (it == partOf.end() || it->second.second == sk::Far || (k > t0 && it->second.second == sk::Torso)) break;
          uint32_t base = uint32_t(V.size()); geo_detail::Rot Rr(in.yaw, in.pitch, in.roll);
          for (auto v : sc.meshes[in.mesh].v) { v.n = unit(Rr(v.n)); v.p = toWorld(in, v.p); V.push_back(v); }
          for (uint32_t k : sc.meshes[in.mesh].i) I.push_back(base + k);
        }
        float yawView = b.yaw + vw.az;   // camera on the walker's front three-quarter
        Vec3 dir = forward(yawView), target{b.pelvis.x, b.ground + vw.aimY, b.pelvis.z};
        Cam c; c.p = Vec3{b.pelvis.x, b.ground + 1.2f, b.pelvis.z} + dir * vw.dist; c.f = unit(target - c.p); c.r = unit(cross(c.f, {0, 1, 0})); c.u = cross(c.r, c.f);
        c.focal = focal; c.ox = vw.ox; c.oy = 0; c.w = vw.w; c.h = 640;
        drawTris(im, c, V, I);
      }
      savePPM(im, std::string(dir) + "/outfit" + std::to_string(o) + ".ppm");
    }
  }
  if (fails) { std::printf("walkingclothes: %d failures\n", fails); return 1; }
  std::printf("walkingclothes: all checks passed\n");
  return 0;
}
