// Flower divider spacing (docs/BlossomSpacing.md): a portable layout metric of the slip-side mounds of
// src/BoulevardBloom.hpp for every layout preset, against layout 0 (the earlier spacing). Pure functions of the slip
// frame: no meshes, no renderer. Lane: test (Linux), tests/check-blossomspacing.sh.
#include "BoulevardGarden.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
using namespace pearl;
namespace bg = pearl::boulevardgarden;
namespace bb = pearl::boulevardgarden::bloom;

static int failures = 0;
#define CHECK(c, ...) do { if (!(c)) { ++failures; std::printf("FAIL %s:%d %s: ", __FILE__, __LINE__, #c); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

// The flowering zones read from the real frames (the same windows as tests/BoulevardBloomTest.cpp).
struct Zone { float s0, s1; bool yellow; const char* name; };
static constexpr Zone kZones[] = {{198, 220, false, "red-white Q_8001"}, {245, 266, true, "yellow Q_8022"}, {291, 305, false, "red-white Q_8040"}};

struct Metric {
  size_t mounds = 0;
  double cover[3] = {}, front[3] = {}, frontDensity[3] = {}, leaf[3] = {}, density[3] = {}, bareRun[3] = {}, hole[3] = {};
  double meanArea = 0, maxSz = 0, maxSx = 0, maxAniso = 0, red = 0, white = 0, meanBunch = 0; int maxBunch = 0;
  int keepHits = 0, outOfBed = 0; float holeAt[3][4] = {};
};

static bool leafOver(const bb::Clump& c, float s, float d) {
  const float ds = s - c.s, dd = d - c.d, cy = std::cos(c.yaw), sy = std::sin(c.yaw);
  const float u = ds * cy + dd * sy, v = -ds * sy + dd * cy, a = bb::kAlong * c.sx, b = bb::kAcross * c.sz;
  return (u * u) / (a * a) + (v * v) / (b * b) < 1.f;
}

static Metric measure(const bb::Spacing& L) {
  Metric m;
  const std::vector<bb::Clump> cl = bb::clumps(L);
  const std::vector<bb::Keep> keep = bb::keepOut(L.id == 0 ? .55f : L.treeClear);
  const bb::Steps st = bb::steps();
  const float lo = st.from, hi = st.from + st.step * float(st.n), front = bb::frontFace(), back = front - bb::kEdgeW + .15f;
  m.mounds = cl.size();
  for (const bb::Clump& c : cl) {
    m.meanArea += c.sx * c.sz; m.maxSz = std::max<double>(m.maxSz, c.sz); m.maxSx = std::max<double>(m.maxSx, c.sx);
    m.maxAniso = std::max<double>(m.maxAniso, std::max(c.sz / c.sx, c.sx / c.sz) * (bb::kAcross / bb::kAlong > 0 ? 1 : 1));
    for (const bb::Keep& k : keep) if (bb::hits(c, k)) ++m.keepHits;
    if (c.s - bb::kAlong * c.sx < lo || c.s + bb::kAlong * c.sx > hi || c.d + bb::halfAcross(c.yaw, c.sx, c.sz) > front ||
        c.d - bb::kAcross * c.sz < bg::bedOuter(c.s) + bg::kKerbW) ++m.outOfBed;
    if (c.variant == bb::kRed) ++m.red; else if (c.variant == bb::kWhite) ++m.white;
  }
  m.meanArea /= std::max<size_t>(1, cl.size());
  // Bunches: runs of one colour along s among the red-white mounds, front band (nearest the slip) only.
  {
    std::vector<bb::Clump> fr;
    for (const bb::Clump& c : cl) if (c.variant != bb::kYellow && c.d > back - 1.1f) fr.push_back(c);
    std::sort(fr.begin(), fr.end(), [](const bb::Clump& p, const bb::Clump& q) { return p.s < q.s; });
    int runs = 0, len = 0, total = 0;
    for (size_t i = 0; i < fr.size(); ++i) {
      if (i == 0 || fr[i].variant != fr[i - 1].variant || fr[i].s - fr[i - 1].s > 4.f) { if (len) { ++runs; total += len; } len = 0; }
      ++len; m.maxBunch = std::max(m.maxBunch, len);
    }
    if (len) { ++runs; total += len; }
    m.meanBunch = runs ? double(total) / runs : 0;
  }
  // 5 cm grid over each zone, from the edging's back to the hedge foot; keep-outs (poles, disc, topiary, trunks) are
  // intended open mulch and are left out of the area.
  for (int z = 0; z < 3; ++z) {
    const Zone& Z = kZones[z];
    const float cell = .05f; const int ns = int((Z.s1 - Z.s0) / cell);
    double n = 0, cov = 0, nf = 0, cf = 0, lf = 0, dens = 0, fdens = 0; float run = 0, worst = 0;
    std::vector<std::vector<uint8_t>> bare(ns);
    for (int i = 0; i < ns; ++i) {
      const float s = Z.s0 + (i + .5f) * cell, d1 = bg::bedOuter(s) + bg::kKerbW + .02f + bg::kHedgeW * 1.015f;
      const int nd = std::max(1, int((back - d1) / cell)); int colN = 0, colC = 0;
      bare[i].assign(size_t(nd), 0);
      for (int j = 0; j < nd; ++j) {
        const float d = back - (j + .5f) * cell;
        if (bb::keepAt(keep, s, d)) continue;
        bool p = false, l = false; double de = 0;
        for (const bb::Clump& c : cl) {
          if (bb::petalsOver(c, s, d)) { p = true; de += 80.0 / (3.14159265 * bb::kPetalAlong * c.sx * bb::kPetalAcross * c.sz); }
          if (!l && leafOver(c, s, d)) l = true;
        }
        n += 1; cov += p; lf += l || p; dens += de; ++colN; colC += p;
        if (back - d < 1.0f) { nf += 1; cf += p; fdens += de; }
        bare[i][size_t(j)] = !p;
      }
      const bool bareCol = colN > 0 && colC < colN / 2;
      if (bareCol) { run += cell; worst = std::max(worst, run); } else run = 0;
    }
    // Largest connected bare patch (4-neighbour), m^2.
    double bestHole = 0;
    for (int i = 0; i < ns; ++i) for (size_t j = 0; j < bare[i].size(); ++j) if (bare[i][j] == 1) {
      std::vector<std::pair<int, int>> stack{{i, int(j)}}; bare[i][j] = 2; double a = 0; int i0 = i, i1 = i, j0 = int(j), j1 = int(j);
      while (!stack.empty()) {
        auto [x, y] = stack.back(); stack.pop_back(); a += cell * cell; i0 = std::min(i0, x); i1 = std::max(i1, x); j0 = std::min(j0, y); j1 = std::max(j1, y);
        const int nx[4] = {x + 1, x - 1, x, x}, ny[4] = {y, y, y + 1, y - 1};
        for (int q = 0; q < 4; ++q) if (nx[q] >= 0 && nx[q] < ns && ny[q] >= 0 && size_t(ny[q]) < bare[nx[q]].size() && bare[nx[q]][size_t(ny[q])] == 1) {
          bare[nx[q]][size_t(ny[q])] = 2; stack.push_back({nx[q], ny[q]});
        }
      }
      if (a > bestHole) { bestHole = a; m.holeAt[z][0] = Z.s0 + i0 * cell; m.holeAt[z][1] = Z.s0 + (i1 + 1) * cell; m.holeAt[z][2] = back - j0 * cell; m.holeAt[z][3] = back - (j1 + 1) * cell; }
    }
    m.cover[z] = cov / std::max(1.0, n); m.front[z] = cf / std::max(1.0, nf); m.leaf[z] = lf / std::max(1.0, n);
    m.density[z] = dens / std::max(1.0, cov); m.frontDensity[z] = fdens / std::max(1.0, cf); m.bareRun[z] = worst; m.hole[z] = bestHole;
  }
  return m;
}

int main(int argc, char** argv) {
  if (argc > 2 && std::string(argv[1]) == "dump") {   // dump <s0> <s1> [layout]: the mounds of one stretch, for tuning
    const float s0 = std::stof(argv[2]), s1 = argc > 3 ? std::stof(argv[3]) : s0 + 10;
    const bb::Spacing& L = bb::spacing(argc > 4 ? std::stoi(argv[4]) : PEARL_BLOSSOM_SPACING);
    for (const bb::Keep& k : bb::keepOut(L.treeClear)) if (k.s > s0 - 2 && k.s < s1 + 2) std::printf("keep s %.2f d %.2f r %.2f\n", k.s, k.d, k.r);
    for (const bb::Clump& c : bb::clumps(L)) if (c.s > s0 && c.s < s1)
      std::printf("mound s %.2f d %.2f yaw %.2f sx %.2f sz %.2f sy %.2f colour %d\n", c.s, c.d, c.yaw, c.sx, c.sz, c.sy, c.variant);
    std::printf("front %.2f back %.2f hedge(%.0f) %.2f\n", bb::frontFace(), bb::frontFace() - bb::kEdgeW + .15f, s0, bb::hedgeFace(s0));
    return 0;
  }
  std::printf("Slip-side flower mounds by layout (petal cover behind the edging; front = first metre behind it):\n");
  std::vector<Metric> M;
  for (const bb::Spacing& L : bb::kSpacings) {
    M.push_back(measure(L)); const Metric& m = M.back();
    std::printf("layout %d%s: mounds %zu  red %.0f white %.0f  mean sx*sz %.2f  max sx %.2f sz %.2f  aniso %.2f  bunch mean %.2f max %d  keep hits %d  out of bed %d\n",
                L.id, L.id == PEARL_BLOSSOM_SPACING ? " (default)" : "", m.mounds, m.red, m.white, m.meanArea, m.maxSx, m.maxSz, m.maxAniso,
                m.meanBunch, m.maxBunch, m.keepHits, m.outOfBed);
    for (int z = 0; z < 3; ++z)
      std::printf("    %-17s petals %5.1f%%  front %5.1f%%  leaves %5.1f%%  bracts/m2 %5.1f (front %5.1f)  bare run %.2f m  largest bare patch %.2f m2 (s %.1f-%.1f d %.2f..%.2f)\n",
                  kZones[z].name, 100 * m.cover[z], 100 * m.front[z], 100 * m.leaf[z], m.density[z], m.frontDensity[z], m.bareRun[z], m.hole[z], m.holeAt[z][0], m.holeAt[z][1], m.holeAt[z][2], m.holeAt[z][3]);
  }
  const Metric& o = M[0];
  CHECK(bb::legacyClumps().size() == o.mounds, "layout 0 is the earlier layout");
  for (size_t k = 1; k < M.size(); ++k) {
    const Metric& m = M[k]; const bb::Spacing& L = bb::kSpacings[k]; const int id = L.id;
    // Instances: the same count per run as layout 0 unless a preset asks for more (none of them adds a mesh).
    const bool same = L.budget <= 1.f;
    if (same) CHECK(m.mounds == o.mounds, "layout %d: %zu mounds vs %zu (no new instances)", id, m.mounds, o.mounds);
    else CHECK(m.mounds <= size_t(std::ceil(L.budget * float(o.mounds))) + 3, "layout %d: %zu mounds", id, m.mounds);
    CHECK(m.keepHits == 0 && m.outOfBed == 0, "layout %d: %d keep-out hits, %d out of the bed", id, m.keepHits, m.outOfBed);
    CHECK(m.maxSz <= 2.45 && m.maxSx <= 2.25, "layout %d: stretched petals sx %.2f sz %.2f", id, m.maxSx, m.maxSz);
    CHECK(m.red > .38 * (m.red + m.white) && m.white > .38 * (m.red + m.white), "layout %d: red %.0f white %.0f", id, m.red, m.white);
    CHECK(m.meanBunch <= 2.6 && m.maxBunch <= 4, "layout %d: bunches mean %.2f max %d", id, m.meanBunch, m.maxBunch);
    // Behind the edging: denser petals overall (more so with more mounds), no zone thinner than layout 0.
    const double fd = (m.frontDensity[0] + m.frontDensity[1] + m.frontDensity[2]) / (o.frontDensity[0] + o.frontDensity[1] + o.frontDensity[2]);
    CHECK(fd >= 1.08 + .6 * (L.budget - 1.f), "layout %d: front bracts/m2 only %.2f times layout 0", id, fd);
    for (int z = 0; z < 3; ++z) {
      const char* zn = kZones[z].name;
      CHECK(m.front[z] >= std::max(.87, o.front[z] - .01), "layout %d %s: front cover %.2f (layout 0 %.2f)", id, zn, m.front[z], o.front[z]);
      CHECK(m.frontDensity[z] >= .97 * o.frontDensity[z], "layout %d %s: front bracts/m2 %.1f (layout 0 %.1f)", id, zn, m.frontDensity[z], o.frontDensity[z]);
      CHECK(m.cover[z] >= std::min(.9, o.cover[z]) - .03, "layout %d %s: petal cover %.2f (layout 0 %.2f)", id, zn, m.cover[z], o.cover[z]);
      CHECK(m.leaf[z] >= std::min(.95, o.leaf[z]), "layout %d %s: leaf cover %.2f", id, zn, m.leaf[z]);
      CHECK(m.bareRun[z] <= std::max(.5, .65 * o.bareRun[z]), "layout %d %s: bare run %.2f m (layout 0 %.2f)", id, zn, m.bareRun[z], o.bareRun[z]);
      CHECK(m.hole[z] <= std::max(1.3, .8 * o.hole[z]), "layout %d %s: bare patch %.2f m2 (layout 0 %.2f)", id, zn, m.hole[z], o.hole[z]);
    }
    if (id == PEARL_BLOSSOM_SPACING)   // the default closes most of the open mulch round the yellow bed's tree and pole
      CHECK(m.hole[1] <= .6 * o.hole[1] && m.bareRun[1] <= .5 * o.bareRun[1], "default: yellow bare patch %.2f m2, run %.2f m", m.hole[1], m.bareRun[1]);
  }
  if (failures) { std::printf("%d failure(s)\n", failures); return 1; }
  std::printf("PASS\n");
  return 0;
}
