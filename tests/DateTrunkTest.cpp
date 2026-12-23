// Date palm trunk relief (docs/DateTrunk.md). Portable C++23: the tag on the
// templates and the shader arithmetic of src/DateTrunk.metal.h.
#include "Landscape.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using uint = unsigned;
static inline float smoothstep(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
static inline float mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float fract(float x) { return x - std::floor(x); }
static inline float clamp(float x, float a, float b) { return std::clamp(x, a, b); }
using std::abs; using std::max; using std::min; using std::sqrt; using std::floor; using std::sin; using std::cos;
#include "DateTrunk.metal.h"   // host tag helpers
#define PEARL_DATETRUNK_PORTABLE 1
#include "DateTrunk.metal.h"   // shader pattern
using namespace pearl;
using namespace pearl::landscape;
static int checks = 0, fails = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; std::printf("FAIL %s:%d %s : ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static PalmSpec specOf(int v) {   // mirrors palmSpecOf in src/Landscape.cpp
  static const float H[6] = {5.2f, 7.4f, 9.6f, 11.6f, 8.4f, 6.4f};
  PalmSpec s; s.height = H[v]; s.baseR = 0.21f + 0.012f * H[v]; s.bend = 0.25f + 0.07f * float(v % 4) * H[v] * 0.15f; s.fronds = 34; s.frondLen = 3.3f + 0.045f * H[v]; s.seed = 500 + uint64_t(v) * 31;
  return s;
}
static bool fanOf(const PalmSpec& s) { return s.height >= 10.5f || (s.height >= 7.f && s.seed % 3 == 1); }

static void templates() {
  int datePalms = 0;
  for (int v = 0; v < 7; v++) {
    PalmSpec s = v < 6 ? specOf(v) : PalmSpec{};
    if (v == 6) { s.height = 9.6f; s.baseR = 0.21f + 0.012f * 9.6f; s.bend = 0.55f; s.frondLen = 3.3f + 0.045f * 9.6f; s.seed = 688; }
    bool fan = fanOf(s);
    datePalms += !fan;
    for (int l = 0; l < 3; l++) {
      Mesh m = makePalm(s, l);
      size_t tagged = 0, firstTag = m.v.size(), lastTag = 0, mixed = 0;
      int slot = -1;
      float vmin = 1e9f, vmax = -1e9f, ymin = 1e9f;
      for (size_t k = 0; k < m.v.size(); k++) {
        const Vertex& q = m.v[k];
        if (!datetrunk::tagged(q.u)) continue;
        tagged++; firstTag = std::min(firstTag, k); lastTag = k;
        if (q.mat != Bark) mixed++;
        int sl = int(std::floor((q.u - PEARL_DATETRUNK_U + .25f) / PEARL_DATETRUNK_STEP));
        float w = q.u - PEARL_DATETRUNK_U - PEARL_DATETRUNK_STEP * float(sl);
        CHECK(w >= -1e-4f && w <= 2.0001f, "palm %d lod %d: plain U %.5f outside the taper's [0,2]", v, l, w);
        if (slot < 0) slot = sl;
        CHECK(sl == slot, "palm %d lod %d: two slots on one trunk (%d, %d)", v, l, slot, sl);
        vmin = std::min(vmin, q.v); vmax = std::max(vmax, q.v); ymin = std::min(ymin, q.p.y);
      }
      if (fan) { CHECK(tagged == 0, "fan palm %d lod %d: %zu Washingtonia vertices tagged", v, l, tagged); continue; }
      // exactly the main trunk taper: one contiguous block of (rings) x (sides+1) Bark vertices
      int nr = l == 0 ? std::max(24, int(s.height / 0.13f)) : l == 1 ? std::max(9, int(s.height / 0.5f)) : 4;
      int sides = l == 0 ? 12 : l == 1 ? 8 : 5;
      size_t expect = size_t(nr + 1) * size_t(sides + 1);
      CHECK(tagged == expect && lastTag + 1 - firstTag == expect, "date palm %d lod %d: %zu tagged, expected one block of %zu", v, l, tagged, expect);
      CHECK(mixed == 0, "date palm %d lod %d: %zu tagged vertices are not Bark", v, l, mixed);
      CHECK(slot >= 0 && slot < PEARL_DATETRUNK_SLOTS, "date palm %d lod %d: slot %d", v, l, slot);
      CHECK(slot == datetrunk::slotFor(s.baseR * 0.85f, s.seed), "date palm %d lod %d: slot not from the trunk radius", v, l);
      float cellW = 2 * 3.14159265f * s.baseR * 0.85f / float(datetrunk::cellsOf(slot));
      CHECK(cellW > 0.13f && cellW < 0.22f, "date palm %d: cut base %.3f m wide", v, cellW);
      CHECK(vmin > -1e-4f && vmax < s.height + 1.f && ymin < 0.f, "date palm %d lod %d: v %.2f..%.2f m", v, l, vmin, vmax);
      // everything else, every material, stays out of the window
      size_t stray = 0; for (size_t k = 0; k < m.v.size(); k++) if ((k < firstTag || k > lastTag) && datetrunk::tagged(m.v[k].u)) stray++;
      CHECK(stray == 0, "date palm %d lod %d: %zu stray tagged vertices", v, l, stray);
      size_t otherBark = 0; for (const Vertex& q : m.v) if (q.mat == Bark && !datetrunk::tagged(q.u)) { otherBark++; CHECK(q.u < 13.f, "bark U %.2f near the window", q.u); }
      CHECK(otherBark > 0, "date palm %d lod %d: crown shaft and boots should keep standard bark", v, l);
      if (l == 0 && v < 6) std::printf("date palm %d %.1f m: slot %d, %d bases round (%.3f m), %zu trunk vertices tagged, %zu standard bark\n", v, s.height, slot, datetrunk::cellsOf(slot), cellW, tagged, otherBark);
    }
  }
  CHECK(datePalms >= 3, "only %d date palm variants", datePalms);
  // no other plant template reaches the window
  for (int v = 0; v < 8; v++) {
    TreeSpec t; t.seed = 900 + v;
    for (int l = 0; l < 3; l++) { Mesh m = makeTree(t, l); for (const Vertex& q : m.v) CHECK(!datetrunk::tagged(q.u), "tree %d lod %d tagged", v, l); }
  }
}

static DateTrunkRelief at(float a, float h, uint slot, float fw = 0.f, float d = 5.f) { return dateTrunkRelief(a, h, slot, fw, d); }

static void shader() {
  // seam: U = 0 and U = 2 are the same line of the cylinder
  float worstSeam = 0;
  for (uint slot = 0; slot < 16; slot++)
    for (int k = 0; k < 400; k++) {
      float h = 0.05f + 0.031f * float(k);
      DateTrunkRelief a = at(0.f, h, slot), b = at(1.f - 1e-6f, h, slot), c = at(1e-6f, h, slot);
      worstSeam = std::max({worstSeam, std::fabs(a.height - b.height), std::fabs(b.height - c.height), std::fabs(a.shade - c.shade)});
    }
  std::printf("seam: worst height/shade step %.2e\n", worstSeam);
  CHECK(worstSeam < 2e-3f, "seam step %.4f", worstSeam);
  // height is continuous (no cliffs from the lattice) and finite; statistics
  double sum = 0, sum2 = 0, warm = 0, sx = 0, sy = 0; size_t n = 0; float jump = 0, lo = 9, hi = -9, rlo = 9, rhi = -9;
  double roughFoot = 0, roughTop = 0; size_t nf = 0, nt = 0;
  for (uint slot = 0; slot < 16; slot += 3)
    for (int i = 0; i < 360; i++)
      for (int k = 0; k < 300; k++) {
        float a = (float(i) + .37f) / 360.f, h = .02f + 6.5f * (float(k) + .5f) / 300.f;
        DateTrunkRelief r = at(a, h, slot), r2 = at(a + 2e-5f, h + 2e-5f, slot);
        CHECK(std::isfinite(r.shade) && std::isfinite(r.sx) && std::isfinite(r.sy) && std::isfinite(r.rough), "non-finite at %f %f", a, h);
        jump = std::max(jump, std::fabs(r2.height - r.height));
        sum += r.shade; sum2 += double(r.shade) * r.shade; warm += r.warm; sx += r.sx; sy += r.sy; n++;
        lo = std::min(lo, r.shade); hi = std::max(hi, r.shade); rlo = std::min(rlo, r.rough); rhi = std::max(rhi, r.rough);
        if (h < 1.f) { roughFoot += r.rough; nf++; } else if (h > 3.5f) { roughTop += r.rough; nt++; }
      }
  double mean = sum / double(n), sd = std::sqrt(std::max(0.0, sum2 / double(n) - mean * mean));
  std::printf("relief: shade mean %.3f sd %.3f range %.2f..%.2f, warmth %.3f, mean slope %.3f %.3f, roughness %.2f..%.2f (foot %.3f, upper %.3f), max height step %.2e m\n",
              mean, sd, lo, hi, warm / double(n), sx / double(n), sy / double(n), rlo, rhi, roughFoot / double(nf), roughTop / double(nt), jump);
  CHECK(std::fabs(mean - PEARL_DATETRUNK_MEAN) < .012, "PEARL_DATETRUNK_MEAN %.3f but measured %.3f", PEARL_DATETRUNK_MEAN, mean);
  CHECK(std::fabs(warm / double(n) - PEARL_DATETRUNK_WARM) < .02, "PEARL_DATETRUNK_WARM %.3f but measured %.3f", PEARL_DATETRUNK_WARM, warm / double(n));
  CHECK(sd > .12 && sd < .3, "relief contrast sd %.3f", sd);
  CHECK(lo > .18f && hi < 1.5f, "shade range %.2f..%.2f", lo, hi);
  CHECK(rlo >= .75f && rhi <= .975f, "roughness %.2f..%.2f", rlo, rhi);
  CHECK(roughFoot / double(nf) > roughTop / double(nt) + .015, "roughness should fall up the trunk (foot %.3f, upper %.3f)", roughFoot / double(nf), roughTop / double(nt));
  CHECK(std::fabs(sx / double(n)) < .05 && std::fabs(sy / double(n)) < .12, "mean slope tilts the trunk %.3f %.3f", sx / double(n), sy / double(n));
  CHECK(jump < 4e-4f, "height cliff %.4f m over 0.02 mm", jump);
  // not a mechanical lattice: shade barely repeats one stagger step (half a base round, one row up) or one base round
  auto corr = [&](float da, float dh) {
    double sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0; size_t c = 0;
    for (int i = 0; i < 200; i++) for (int k = 0; k < 200; k++) {
      float a = (float(i) + .5f) / 200.f, h = 1.f + 4.f * float(k) / 200.f;
      float x = at(a, h, 2).shade, y = at(a + da, h + dh, 2).shade;
      sa += x; sb += y; saa += x * x; sbb += y * y; sab += x * y; c++;
    }
    double ma = sa / c, mb = sb / c;
    return (sab / c - ma * mb) / std::sqrt((saa / c - ma * ma) * (sbb / c - mb * mb));
  };
  int cells = PEARL_DATETRUNK_CELLS + 2;
  double cStag = corr(.5f / float(cells), PEARL_DATETRUNK_ROW), cRound = corr(1.f / float(cells), 0.f), cUp = corr(0.f, 2 * PEARL_DATETRUNK_ROW);
  std::printf("lattice correlation: stagger %.2f, one base round %.2f, two rows up %.2f\n", cStag, cRound, cUp);
  CHECK(cStag < .6 && cRound < .6 && cUp < .6, "pattern repeats like a lattice (%.2f %.2f %.2f)", cStag, cRound, cUp);
  // filtering: relief fades to its means with footprint and distance, no slope left
  for (float h : {0.5f, 2.f, 5.f}) {
    DateTrunkRelief far = at(.3f, h, 5, 1.f), farD = at(.3f, h, 5, .01f, 200.f);
    CHECK(far.keep == 0.f && far.shade == PEARL_DATETRUNK_MEAN && far.warm == PEARL_DATETRUNK_WARM && far.sx == 0.f && far.sy == 0.f, "wide footprint keeps relief at h %.1f", h);
    CHECK(farD.keep == 0.f && farD.shade == PEARL_DATETRUNK_MEAN && farD.sx == 0.f, "far distance keeps relief at h %.1f", h);
    CHECK(far.rough >= dateTrunkRoughMean(h) && far.rough <= dateTrunkRoughMean(h) + .03f, "filtered roughness %.3f at h %.1f", far.rough, h);
  }
  // mean shade holds through the fade (no brightness pop across the LOD bands)
  for (float fw : {0.f, .03f, .08f, .15f, .25f, .35f}) {
    double s = 0; size_t c = 0;
    for (int i = 0; i < 300; i++) for (int k = 0; k < 200; k++) { s += at((i + .5f) / 300.f, .5f + 5.f * k / 200.f, 9, fw).shade; c++; }
    std::printf("footprint %.2f base widths: mean shade %.3f\n", fw, s / c);
    CHECK(std::fabs(s / c - PEARL_DATETRUNK_MEAN) < .02, "mean shade %.3f at footprint %.2f", s / c, fw);
  }
  // fibres resolve only when a strand spans pixels
  DateTrunkRelief nearF = at(.21f, 2.3f, 4, .005f), midF = at(.21f, 2.3f, 4, .09f);
  CHECK(std::fabs(midF.sx) < 2.f && std::isfinite(nearF.sx), "fibre slope %.2f mid range", midF.sx);
  // lime-washed feet keep no colour shift
  CHECK(dateTrunkChroma(.85f) == 0.f && dateTrunkChroma(.2f) > .5f, "chroma %.2f %.2f", dateTrunkChroma(.85f), dateTrunkChroma(.2f));
}

int main() {
  templates();
  shader();
  std::printf("datetrunk: %d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
