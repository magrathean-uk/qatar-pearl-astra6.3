// Offline software preview for the signs layer (not part of the game): draws the road surface for context and the sign placements
// through a z-buffer, sampling the real Sign.png atlas, from a driver camera. Dump the atlas first (tools/signs/preview.sh does):
//   ffmpeg -i assets/textures/Sign.png -pix_fmt rgb24 -f rawvideo atlas.rgb
// The dump must be exactly kAtlasSize x kAtlasSize rgb24 (src/SignsAtlas.hpp); any other size is refused, never padded.
// Usage: preview atlas.rgb assets/pearl.map out.ppm x z yawDeg [eye=1.635] [pitchDeg=0] [fovDeg=58] [W=1280] [H=720] [maxDist=300]
#include "Geo.hpp"
#include "Map.hpp"
#include "Signs.hpp"
#include "SignsAtlas.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
using namespace pearl;
struct V { Vec3 p; float u, v; Color c; Vec3 n; uint32_t mat; };
static int W = 1280, H = 720; static std::vector<float> zb; static std::vector<unsigned char> img, atlas;
static Vec3 camP, camF, camR, camU; static float tanH, aspect;

constexpr int kN = pearl::signs::kAtlasSize;
constexpr size_t kAtlasBytes = size_t(kN) * kN * 3;
// Reads the raw rgb24 dump; false with a reason when it is missing, truncated or of another size (such as an old 2048 dump).
static bool loadAtlas(const char* path, std::string& err) {
  std::ifstream f(path, std::ios::binary | std::ios::ate);
  if (!f) { err = std::string("cannot open atlas ") + path; return false; }
  const std::streamoff n = f.tellg();
  if (n < 0 || size_t(n) != kAtlasBytes) {
    err = std::string("atlas ") + path + " has " + std::to_string(n) + " bytes, expected " + std::to_string(kAtlasBytes) + " (" + std::to_string(kN) + " x " + std::to_string(kN) + " rgb24)";
    return false;
  }
  atlas.assign(kAtlasBytes, 0); f.seekg(0);
  if (!f.read(reinterpret_cast<char*>(atlas.data()), std::streamsize(kAtlasBytes))) { atlas.clear(); err = std::string("short read on atlas ") + path; return false; }
  return true;
}
// Nearest texel of the Sign atlas for a mesh UV (u = 2 + x/kN, v = y/kN, top left origin), clamped to the sheet.
static Color sample(float u, float v) {
  const int x = std::clamp(int(std::floor((u - 2.f) * kN)), 0, kN - 1), y = std::clamp(int(std::floor(v * kN)), 0, kN - 1);
  const unsigned char* p = &atlas[(size_t(y) * kN + x) * 3];
  return {p[0] / 255.f, p[1] / 255.f, p[2] / 255.f};
}
static void drawTri(const V& a, const V& b, const V& c, float tint) {
  // camera space
  auto cs = [&](const V& q) { Vec3 d = q.p - camP; return Vec3{dot(d, camR), dot(d, camU), dot(d, camF)}; };
  struct P { Vec3 c; const V* src; float u, v; Color col; }; std::vector<P> poly = {{cs(a), &a, a.u, a.v, a.c}, {cs(b), &b, b.u, b.v, b.c}, {cs(c), &c, c.u, c.v, c.c}};
  // clip to z > 0.1
  std::vector<P> in = poly, outp; const float zn = 0.1f;
  for (size_t i = 0; i < in.size(); i++) {
    P A = in[i], B = in[(i + 1) % in.size()]; bool ai = A.c.z > zn, bi = B.c.z > zn;
    if (ai) outp.push_back(A);
    if (ai != bi) { float t = (zn - A.c.z) / (B.c.z - A.c.z); P N = A; N.c = A.c + (B.c - A.c) * t; N.u = A.u + (B.u - A.u) * t; N.v = A.v + (B.v - A.v) * t; N.col = A.col + (B.col - A.col) * t; outp.push_back(N); }
  }
  if (outp.size() < 3) return;
  Vec3 n = unit(a.n + b.n + c.n); Vec3 mid = (a.p + b.p + c.p) / 3.f; if (dot(n, camP - mid) < 0) n = -n;
  float lit = 0.62f + 0.38f * std::max(0.f, dot(n, unit(Vec3{0.45f, 0.75f, 0.35f}))); lit *= tint;
  for (size_t k = 1; k + 1 < outp.size(); k++) {
    const P* t3[3] = {&outp[0], &outp[k], &outp[k + 1]}; float sx[3], sy[3], iz[3];
    for (int i = 0; i < 3; i++) { iz[i] = 1.f / t3[i]->c.z; sx[i] = (t3[i]->c.x * iz[i] / (tanH * aspect) * 0.5f + 0.5f) * W; sy[i] = (0.5f - t3[i]->c.y * iz[i] / tanH * 0.5f) * H; }
    float minx = std::min({sx[0], sx[1], sx[2]}), maxx = std::max({sx[0], sx[1], sx[2]}), miny = std::min({sy[0], sy[1], sy[2]}), maxy = std::max({sy[0], sy[1], sy[2]});
    int x0 = std::max(0, int(std::floor(minx))), x1 = std::min(W - 1, int(std::ceil(maxx))), y0 = std::max(0, int(std::floor(miny))), y1 = std::min(H - 1, int(std::ceil(maxy)));
    float area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]); if (std::fabs(area) < 1e-6f) continue;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
      float px = x + 0.5f, py = y + 0.5f;
      float w0 = ((sx[1] - px) * (sy[2] - py) - (sx[2] - px) * (sy[1] - py)) / area, w1 = ((sx[2] - px) * (sy[0] - py) - (sx[0] - px) * (sy[2] - py)) / area, w2 = 1 - w0 - w1;
      if (w0 < 0 || w1 < 0 || w2 < 0) continue;
      float izp = w0 * iz[0] + w1 * iz[1] + w2 * iz[2], z = 1.f / izp; size_t o = size_t(y) * W + x; if (z >= zb[o]) continue;
      float u = (w0 * t3[0]->u * iz[0] + w1 * t3[1]->u * iz[1] + w2 * t3[2]->u * iz[2]) * z, v = (w0 * t3[0]->v * iz[0] + w1 * t3[1]->v * iz[1] + w2 * t3[2]->v * iz[2]) * z;
      Color col = (t3[0]->col * (w0 * iz[0]) + t3[1]->col * (w1 * iz[1]) + t3[2]->col * (w2 * iz[2])) * z;
      if (t3[0]->src->mat == Sign && u >= 2.f && u <= 3.f && v >= 0.f && v <= 1.f) col = sample(u, v);
      zb[o] = z;
      Color f = col * lit; if (t3[0]->src->mat == Lamp) f = col;
      for (int ch = 0; ch < 3; ch++) img[o * 3 + ch] = (unsigned char)std::clamp(f.x * (ch == 0) * 255.f + f.y * (ch == 1) * 255.f + f.z * (ch == 2) * 255.f, 0.f, 255.f);
    }
  }
}
int main(int argc, char** argv) {
  if (argc < 7) { std::fprintf(stderr, "usage: preview atlas.rgb map out.ppm x z yawDeg [eye pitch fov W H maxDist]\n"); return 1; }
  if (std::string err; !loadAtlas(argv[1], err)) { std::fprintf(stderr, "preview: %s\n", err.c_str()); return 2; }
  MapData map = loadMap(argv[2]);
  float x = std::atof(argv[4]), z = std::atof(argv[5]), yaw = std::atof(argv[6]) * 3.14159265f / 180.f;
  float eye = argc > 7 ? std::atof(argv[7]) : 1.635f, pitch = (argc > 8 ? std::atof(argv[8]) : 0.f) * 3.14159265f / 180.f, fov = (argc > 9 ? std::atof(argv[9]) : 58.f) * 3.14159265f / 180.f;
  if (argc > 10) W = std::atoi(argv[10]);
  if (argc > 11) H = std::atoi(argv[11]);
  float maxD = argc > 12 ? std::atof(argv[12]) : 300.f;
  if (W <= 0 || H <= 0 || W > 16384 || H > 16384) { std::fprintf(stderr, "preview: bad image size %d x %d\n", W, H); return 1; }
  zb.assign(size_t(W) * H, 1e30f); img.assign(size_t(W) * H * 3, 0);
  for (int yy = 0; yy < H; yy++) for (int xx = 0; xx < W; xx++) { float t = float(yy) / H; unsigned char* p = &img[(size_t(yy) * W + xx) * 3]; p[0] = (unsigned char)(150 + 70 * t); p[1] = (unsigned char)(185 + 40 * t); p[2] = (unsigned char)(225 + 20 * t); }
  camP = {x, eye, z}; camF = {std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)}; camR = {std::cos(yaw), 0, std::sin(yaw)}; camU = cross(camR, camF);
  tanH = std::tan(fov * 0.5f); aspect = float(W) / H;
  Scene scene; buildRoads(scene, map); size_t roadObjs = scene.objects.size();
  signs::Stats st = signs::buildSignsStats(scene, map); (void)st;
  for (size_t oi = 0; oi < scene.objects.size(); oi++) {
    const Instance& in = scene.objects[oi]; bool road = oi < roadObjs;
    if (std::hypot(in.p.x - x, in.p.z - z) > (road ? maxD + 150.f : maxD)) continue;
    const Mesh& m = scene.meshes[in.mesh]; geo_detail::Rot R(in.yaw, in.pitch, in.roll);
    std::vector<V> vs(m.v.size());
    for (size_t k = 0; k < m.v.size(); k++) { const Vertex& q = m.v[k]; vs[k] = {R({q.p.x * in.scale.x, q.p.y * in.scale.y, q.p.z * in.scale.z}) + in.p, q.u, q.v, {q.c.x * in.tint.x, q.c.y * in.tint.y, q.c.z * in.tint.z}, R(q.n), q.mat}; }
    for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
      const V &a = vs[m.i[t]], &b = vs[m.i[t + 1]], &c = vs[m.i[t + 2]];
      if (road && std::hypot(a.p.x - x, a.p.z - z) > maxD) continue;
      drawTri(a, b, c, 1.f);
    }
  }
  FILE* f = std::fopen(argv[3], "wb");
  if (!f) { std::fprintf(stderr, "preview: cannot write %s\n", argv[3]); return 3; }
  std::fprintf(f, "P6\n%d %d\n255\n", W, H); const bool ok = std::fwrite(img.data(), 1, img.size(), f) == img.size();
  if (std::fclose(f) != 0 || !ok) { std::fprintf(stderr, "preview: short write to %s\n", argv[3]); return 3; }
  return 0;
}
