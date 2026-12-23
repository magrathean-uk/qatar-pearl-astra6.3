// Coastal water guide baker (docs/Shore.md). Portable C++20, deterministic, no external files beyond the map.
// usage: shore-bake <pearl.map> <out.shore> [preview.ppm]
// Classifies every texel with the Terrain layer's own TerrainField, so the guide follows the rendered coastline,
// beaches, reclaimed channels, canals and pools exactly. Then: exact Euclidean distance to land and to beach,
// an enclosure term from ray fetch on a 4x coarser grid, art-directed offshore banks, and a light blur.
#include "Shore.hpp"
#include "Terrain.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <thread>
#include <vector>
using namespace pearl;
namespace {
constexpr int W = int(shore::kWidth), H = int(shore::kHeight);
constexpr float C = shore::kCell;
enum Cls : uint8_t { Sea, Canal, Inland, Beach, Land };

template <class F> void parallelRows(int rows, F f) {
  unsigned n = std::clamp(std::thread::hardware_concurrency(), 1u, 8u);
  std::atomic<int> next{0};
  std::vector<std::thread> pool;
  for (unsigned t = 0; t < n; t++) pool.emplace_back([&] { for (int r; (r = next++) < rows;) f(r); });
  for (auto& t : pool) t.join();
}
// Felzenszwalb-Huttenlocher squared distance transform, in texel units.
void edt1(const float* f, float* d, int n, std::vector<int>& v, std::vector<float>& z) {
  int k = 0; v[0] = 0; z[0] = -1e20f; z[1] = 1e20f;
  for (int q = 1; q < n; q++) {
    float s;
    while (true) {
      s = ((f[q] + float(q) * q) - (f[v[k]] + float(v[k]) * v[k])) / (2.f * q - 2.f * v[k]);
      if (s > z[k] || k == 0) break;
      k--;
    }
    if (s <= z[k]) { v[0] = q; z[0] = -1e20f; z[1] = 1e20f; k = 0; continue; }
    k++; v[k] = q; z[k] = s; z[k + 1] = 1e20f;
  }
  k = 0;
  for (int q = 0; q < n; q++) { while (z[k + 1] < q) k++; float dq = float(q - v[k]); d[q] = dq * dq + f[v[k]]; }
}
std::vector<float> distanceTo(const std::vector<uint8_t>& site) {   // metres
  std::vector<float> g(size_t(W) * H);
  for (size_t i = 0; i < g.size(); i++) g[i] = site[i] ? 0.f : 1e12f;
  parallelRows(H, [&](int y) {
    std::vector<int> v(W); std::vector<float> z(W + 1), f(W), d(W);
    for (int x = 0; x < W; x++) f[x] = g[size_t(y) * W + x];
    edt1(f.data(), d.data(), W, v, z);
    for (int x = 0; x < W; x++) g[size_t(y) * W + x] = d[x];
  });
  parallelRows(W, [&](int x) {
    std::vector<int> v(H); std::vector<float> z(H + 1), f(H), d(H);
    for (int y = 0; y < H; y++) f[y] = g[size_t(y) * W + x];
    edt1(f.data(), d.data(), H, v, z);
    for (int y = 0; y < H; y++) g[size_t(y) * W + x] = std::sqrt(d[y]) * C;
  });
  return g;
}
// Deterministic value noise for the bake (independent of the shader's runtime noise).
float hash2(int x, int y, uint32_t seed) {
  uint32_t a = uint32_t(x) * 0x8da6b343u ^ uint32_t(y) * 0xd8163841u ^ seed;
  a ^= a >> 16; a *= 0x7feb352du; a ^= a >> 15; a *= 0x846ca68bu; a ^= a >> 16;
  return float(a & 0xffffff) / float(0xffffff);
}
float vnoise(float x, float y, uint32_t seed) {
  int xi = int(std::floor(x)), yi = int(std::floor(y));
  float fx = x - xi, fy = y - yi;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
  float a = hash2(xi, yi, seed), b = hash2(xi + 1, yi, seed), c = hash2(xi, yi + 1, seed), d = hash2(xi + 1, yi + 1, seed);
  return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
}
float fbm(float x, float z, float scale, uint32_t seed) {   // 0..1, three octaves
  float s = 0, w = .5f, t = 0;
  for (int o = 0; o < 3; o++) { s += w * vnoise(x / scale, z / scale, seed + o * 977u); t += w; w *= .5f; scale *= .5f; }
  return s / t;
}
float smoothstep(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
// Offshore banks read from the aerial references (docs/Shore.md, view.tsv): the pale sand flats north-east of the
// island towards Qetaifan and Lusail, and the patchy shallows on the inside of the Gewan crescent. Ellipses in
// world metres: centre, half-axes, rotation, peak shelf. They are art direction, not surveyed bathymetry.
struct Bank { float x, z, a, b, rot, peak; };
constexpr Bank kBanks[] = {
  {1900.f, -2950.f, 900.f, 260.f, -.45f, .78f},   // flats in front of the Lusail shore (view3, right)
  {2900.f, -2350.f, 650.f, 220.f, -.70f, .70f},
};
// Darker reef and seagrass patches in the shallow water between the island tip and the crescent (view3, centre).
constexpr float kReefX = 1750.f, kReefZ = 250.f, kReefR = 950.f;
}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) { std::fprintf(stderr, "usage: %s <pearl.map> <out.shore> [preview.ppm]\n", argv[0]); return 2; }
  MapData map = loadMap(argv[1]);
  if (map.ways.empty()) { std::fprintf(stderr, "empty map %s\n", argv[1]); return 1; }
  TerrainField field(map);
  const size_t N = size_t(W) * H;
  std::vector<uint8_t> cls(N);
  parallelRows(H, [&](int y) {
    float z = shore::kZ0 + (y + .5f) * C;
    for (int x = 0; x < W; x++) {
      float wx = shore::kX0 + (x + .5f) * C;
      Ground g = field.kind(wx, z);
      cls[size_t(y) * W + x] = g == Ground::Sea ? Sea : g == Ground::Canal ? Canal
                              : (g == Ground::Lagoon || g == Ground::Pool) ? Inland : field.beach(wx, z) ? Beach : Land;
    }
  });
  std::vector<uint8_t> landSite(N), beachSite(N);
  size_t counts[5] = {};
  for (size_t i = 0; i < N; i++) { counts[cls[i]]++; landSite[i] = cls[i] >= Beach; beachSite[i] = cls[i] == Beach; }
  std::vector<float> dLand = distanceTo(landSite), dBeach = distanceTo(beachSite);

  // Enclosure: on a 4x coarser grid, 32 rays per water cell to 1.6 km; exposure is the mean free run.
  constexpr int K = 4, CW = W / K, CH = H / K;
  constexpr float CC = C * K, Reach = 1600.f;
  std::vector<uint8_t> coarseLand(size_t(CW) * CH);
  for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) {
    int n = 0;
    for (int j = 0; j < K; j++) for (int i = 0; i < K; i++) n += landSite[size_t(y * K + j) * W + x * K + i];
    coarseLand[size_t(y) * CW + x] = n * 2 > K * K;
  }
  std::vector<float> coarseShelter(size_t(CW) * CH, 1.f);
  parallelRows(CH, [&](int y) {
    for (int x = 0; x < CW; x++) {
      if (coarseLand[size_t(y) * CW + x]) continue;
      float run = 0;
      for (int r = 0; r < 32; r++) {
        float a = (r + .5f) * 6.2831853f / 32, dx = std::cos(a), dz = std::sin(a), t = CC;
        for (; t < Reach; t += CC) {
          int px = int(x + .5f + dx * t / CC), pz = int(y + .5f + dz * t / CC);
          if (px < 0 || pz < 0 || px >= CW || pz >= CH) { t = Reach; break; }   // open Gulf beyond the grid
          if (coarseLand[size_t(pz) * CW + px]) break;
        }
        run += std::min(t, Reach) / Reach;
      }
      float exposure = run / 32;   // straight coast ~.5, open sea 1, marina basin < .2
      coarseShelter[size_t(y) * CW + x] = 1 - smoothstep(.16f, .36f, exposure);
    }
  });
  auto shelterAt = [&](float fx, float fy) {   // bilinear in coarse cell units
    fx = std::clamp(fx - .5f, 0.f, CW - 1.001f); fy = std::clamp(fy - .5f, 0.f, CH - 1.001f);
    int x = int(fx), y = int(fy); float u = fx - x, v = fy - y;
    auto at = [&](int i, int j) { return coarseShelter[size_t(j) * CW + i]; };
    return (at(x, y) * (1 - u) + at(x + 1, y) * u) * (1 - v) + (at(x, y + 1) * (1 - u) + at(x + 1, y + 1) * u) * v;
  };

  std::vector<float> shelf(N), shelter(N);
  parallelRows(H, [&](int y) {
    float z = shore::kZ0 + (y + .5f) * C;
    for (int x = 0; x < W; x++) {
      size_t i = size_t(y) * W + x;
      float wx = shore::kX0 + (x + .5f) * C;
      if (cls[i] >= Beach) { shelf[i] = 1; shelter[i] = 0; continue; }   // under land: sand, only seen through filtering
      // Shelf widths vary slowly along the coast so the gradient never reads as a uniform ring.
      float vary = .62f + .9f * fbm(wx, z, 1400.f, 11u);
      float dl = dLand[i] / vary, db = dBeach[i] / vary;
      float rock = .55f * std::exp(-dl / 70.f) + .45f * std::exp(-dl / 380.f);      // armour and reclaimed edges
      float sand = std::exp(-db / 150.f);                                            // gently shelving beaches
      float s = 1 - (1 - .82f * rock) * (1 - .9f * sand);
      for (const Bank& b : kBanks) {
        float cx = wx - b.x, cz = z - b.z, c = std::cos(b.rot), sn = std::sin(b.rot);
        float u = (c * cx + sn * cz) / b.a, v = (-sn * cx + c * cz) / b.b;
        float edge = fbm(wx, z, 260.f, 23u) - .5f;   // ragged rims, as on the real flats
        float e = 1 - smoothstep(.35f, 1.f + .45f * edge, std::sqrt(u * u + v * v));
        s = std::max(s, b.peak * e * (.8f + .4f * fbm(wx, z, 180.f, 31u)));
      }
      float reef = 1 - smoothstep(.55f * kReefR, kReefR, std::hypot(wx - kReefX, z - kReefZ));
      s *= 1 - .42f * reef * smoothstep(.56f, .7f, fbm(wx, z, 240.f, 47u));
      // Two straight dredge lines meet off Isola Dana, then give way to a mottled
      // sand flat (CGIS and the oblique aerials). No depth measurement is implied.
      if (wx > 1500.f && z > -950.f && cls[i] == Sea) {
        float rim = (fbm(wx, z, 92.f, 91u) - .5f) * 37.f;
        float east = wx + .492f * z - 3691.f, south = z + .426f * wx - 2887.f;
        float flat = smoothstep(-31.f, 30.f, std::max(east, south) + rim);
        float fade = smoothstep(1750.f, 2210.f, wx) * smoothstep(-530.f, 510.f, z);
        float west = smoothstep(2480.f, 2680.f, wx + .425f * z + rim);
        float channel = std::max(west, smoothstep(1220.f, 1590.f, z));
        float beach = smoothstep(5.f, 85.f, dBeach[i]);
        float offshore = smoothstep(1.f, 73.f, dLand[i]);
        s *= 1.f - (1.f - flat) * fade * channel * (.36f + .43f * offshore) * (.65f + .35f * beach);
        float mottling = .58f * fbm(wx, z, 190.f, 79u) + .42f * fbm(wx - .44f * z, z, 56.f, 81u);
        float shoal = .48f + .44f * smoothstep(.21f, .73f, mottling);
        s = std::max(s, fade * flat * shoal);
      }
      shelf[i] = std::clamp(s, 0.f, 1.f);
      float sh = shelterAt((x + .5f) / K, (y + .5f) / K);
      if (cls[i] == Canal || cls[i] == Inland) sh = 1;
      shelter[i] = sh;
    }
  });
  // 5x5 separable box blur on water texels only, so the 2.56 m grid never shows as steps.
  auto blur = [&](std::vector<float>& a) {
    std::vector<float> t(N);
    parallelRows(H, [&](int y) { for (int x = 0; x < W; x++) { float s = 0; int n = 0;
      for (int k = -2; k <= 2; k++) { int q = std::clamp(x + k, 0, W - 1); s += a[size_t(y) * W + q]; n++; } t[size_t(y) * W + x] = s / n; } });
    parallelRows(W, [&](int x) { for (int y = 0; y < H; y++) { float s = 0; int n = 0;
      for (int k = -2; k <= 2; k++) { int q = std::clamp(y + k, 0, H - 1); s += t[size_t(q) * W + x]; n++; } a[size_t(y) * W + x] = s / n; } });
  };
  blur(shelf);
  {   // enclosure is averaged over water only, so the open shore never inherits a sheltered rim from the land
    std::vector<float> t(N), s2(N);
    auto pass = [&](const std::vector<float>& src, std::vector<float>& dst, bool horizontal) {
      parallelRows(H, [&](int y) { for (int x = 0; x < W; x++) {
        size_t i = size_t(y) * W + x; float s = 0; int n = 0;
        for (int k = -2; k <= 2; k++) {
          int qx = horizontal ? std::clamp(x + k, 0, W - 1) : x, qy = horizontal ? y : std::clamp(y + k, 0, H - 1);
          size_t q = size_t(qy) * W + qx;
          if (cls[q] < Beach) { s += src[q]; n++; }
        }
        dst[i] = n ? s / n : src[i]; } });
    };
    pass(shelter, t, true); pass(t, s2, false); shelter.swap(s2);
  }

  std::vector<uint8_t> out(N * 2);
  double sumShelf = 0; size_t seaN = 0;
  for (size_t i = 0; i < N; i++) {
    out[2 * i] = uint8_t(std::lround(std::clamp(shelf[i], 0.f, 1.f) * 255));
    out[2 * i + 1] = uint8_t(std::lround(std::clamp(shelter[i], 0.f, 1.f) * 255));
    if (cls[i] == Sea) { sumShelf += shelf[i]; seaN++; }
  }
  shore::Header h = shore::makeHeader();
  std::ofstream f(argv[2], std::ios::binary);
  f.write(reinterpret_cast<const char*>(&h), sizeof h);
  f.write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
  if (!f) { std::fprintf(stderr, "write failed %s\n", argv[2]); return 1; }
  f.close();
  std::printf("shore %ux%u cell %.2f m: sea %zu canal %zu inland %zu beach %zu land %zu texels, mean sea shelf %.3f\n",
              shore::kWidth, shore::kHeight, C, counts[Sea], counts[Canal], counts[Inland], counts[Beach], counts[Land],
              seaN ? sumShelf / double(seaN) : 0.0);
  if (argc > 3) {   // quarter-resolution preview: land grey, water tinted by shelf (green) and enclosure (red)
    std::ofstream p(argv[3], std::ios::binary);
    p << "P6\n" << W / 4 << ' ' << H / 4 << "\n255\n";
    for (int y = 0; y < H / 4; y++) for (int x = 0; x < W / 4; x++) {
      size_t i = size_t(y * 4 + 2) * W + x * 4 + 2;
      uint8_t rgb[3];
      if (cls[i] >= Beach) { rgb[0] = rgb[1] = rgb[2] = cls[i] == Beach ? 200 : 120; }
      else { rgb[0] = out[2 * i + 1]; rgb[1] = out[2 * i]; rgb[2] = 90; }
      p.write(reinterpret_cast<const char*>(rgb), 3);
    }
  }
  return 0;
}
