#pragma once
// Tiny CPU rasteriser used by the vehicle checks and previews (not by the game). Header only, portable.
#include "Pearl.hpp"
#include <algorithm>
#include <cstdio>
#include <string>
namespace pearl::vehview {
struct Basis3 { Vec3 x, y, z; };
inline Basis3 basis(float yaw, float pitch, float roll) {   // identical to render::rotation
  Vec3 r = right(yaw), f = forward(yaw), y{0, 1, 0};
  Vec3 u = y * std::cos(pitch) - f * std::sin(pitch);
  return {r * std::cos(roll) + u * std::sin(roll), u * std::cos(roll) - r * std::sin(roll), -f * std::cos(pitch) - y * std::sin(pitch)};
}
struct Image {
  int w = 0, h = 0; std::vector<uint8_t> rgb; std::vector<float> depth; std::vector<int32_t> obj; std::vector<uint8_t> mat;
  Image(int W, int H) : w(W), h(H), rgb(size_t(W) * H * 3), depth(size_t(W) * H, 1e30f), obj(size_t(W) * H, -1), mat(size_t(W) * H, 255) {}
  void sky(Vec3 sunDir) {
    (void)sunDir;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float t = float(y) / h; size_t i = (size_t(y) * w + x) * 3;
      rgb[i] = uint8_t(255 * (0.55f + 0.25f * t)); rgb[i + 1] = uint8_t(255 * (0.72f + 0.14f * t)); rgb[i + 2] = uint8_t(255 * (0.92f + 0.03f * t)); }
  }
  bool save(const std::string& path) const { FILE* f = std::fopen(path.c_str(), "wb"); if (!f) return false; std::fprintf(f, "P6\n%d %d\n255\n", w, h); std::fwrite(rgb.data(), 1, rgb.size(), f); std::fclose(f); return true; }
};
inline float srgbToLin(float c) { return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f); }
inline uint8_t linToSrgb8(float c) { c = std::max(0.f, std::min(1.f, c)); c = c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1 / 2.4f) - 0.055f; return uint8_t(c * 255 + 0.5f); }

// Render one mesh instance. objectId is written to the id buffer.
inline void draw(Image& im, const Mesh& m, const Instance& in, const Camera& cam, float aspect, int objectId, bool fillGround = false) {
  (void)fillGround;
  Basis3 mb = basis(in.yaw, in.pitch, in.roll), cb = basis(cam.yaw, cam.pitch, cam.roll);
  Vec3 cr = cb.x, cu = cb.y, cf = -cb.z;
  const float tv = std::tan(cam.fov * 0.5f), th = tv * aspect, nearZ = 0.045f;
  const Vec3 sun = unit(Vec3{0.45f, 0.8f, 0.35f});
  struct V { Vec3 c; Vec3 n; Vec3 col; uint32_t mat; };
  std::vector<V> tv_(m.v.size());
  for (size_t i = 0; i < m.v.size(); i++) {
    const Vertex& v = m.v[i];
    Vec3 p = in.p + mb.x * (v.p.x * in.scale.x) + mb.y * (v.p.y * in.scale.y) + mb.z * (v.p.z * in.scale.z) - cam.p;
    Vec3 n = unit(mb.x * v.n.x + mb.y * v.n.y + mb.z * v.n.z);
    tv_[i] = {{dot(p, cr), dot(p, cu), dot(p, cf)}, n, {srgbToLin(v.c.x * in.tint.x), srgbToLin(v.c.y * in.tint.y), srgbToLin(v.c.z * in.tint.z)}, v.mat};
  }
  auto proj = [&](Vec3 c) { return Vec3{(c.x / c.z / th * 0.5f + 0.5f) * im.w, (0.5f - c.y / c.z / tv * 0.5f) * im.h, c.z}; };
  auto tri = [&](const V& a, const V& b, const V& c) {
    Vec3 pa = proj(a.c), pb = proj(b.c), pc = proj(c.c);
    float minx = std::floor(std::min({pa.x, pb.x, pc.x})), maxx = std::ceil(std::max({pa.x, pb.x, pc.x}));
    float miny = std::floor(std::min({pa.y, pb.y, pc.y})), maxy = std::ceil(std::max({pa.y, pb.y, pc.y}));
    int x0 = std::max(0, int(minx)), x1 = std::min(im.w - 1, int(maxx)), y0 = std::max(0, int(miny)), y1 = std::min(im.h - 1, int(maxy));
    float area = (pb.x - pa.x) * (pc.y - pa.y) - (pb.y - pa.y) * (pc.x - pa.x); if (std::fabs(area) < 1e-9f) return;
    Vec3 fn = unit(cross(b.c - a.c, c.c - a.c)); (void)fn;
    Vec3 n = unit(a.n + b.n + c.n); Vec3 col = (a.col + b.col + c.col) / 3.f; uint32_t mat = a.mat;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
      float px = x + 0.5f, py = y + 0.5f;
      float w0 = ((pb.x - px) * (pc.y - py) - (pb.y - py) * (pc.x - px)) / area, w1 = ((pc.x - px) * (pa.y - py) - (pc.y - py) * (pa.x - px)) / area, w2 = 1 - w0 - w1;
      if (w0 < 0 || w1 < 0 || w2 < 0) continue;
      float iz = w0 / a.c.z + w1 / b.c.z + w2 / c.c.z, z = 1 / iz; size_t idx = size_t(y) * im.w + x;
      if (z >= im.depth[idx]) continue;
      Vec3 vdir = unit(Vec3{(px / im.w - 0.5f) * 2 * th, (0.5f - py / im.h) * 2 * tv, 1});   // camera space view ray
      Vec3 nview = {dot(n, cr), dot(n, cu), dot(n, cf)};
      float ndv = std::fabs(dot(nview, vdir)); float lam = std::max(0.f, dot(n, sun));
      Vec3 lit = col * (0.34f + 0.78f * lam);
      float refl = (mat == Paint || mat == Glass || mat == Chrome) ? 0.08f + 0.5f * std::pow(1 - ndv, 3.f) : 0.f; if (mat == Chrome) refl += 0.3f;
      Vec3 skyc{0.52f, 0.66f, 0.85f}; lit = lit * (1 - refl) + skyc * refl;
      if (mat == Lamp) lit = lit + col * 1.2f;
      im.rgb[idx * 3] = linToSrgb8(lit.x); im.rgb[idx * 3 + 1] = linToSrgb8(lit.y); im.rgb[idx * 3 + 2] = linToSrgb8(lit.z);
      im.depth[idx] = z; im.obj[idx] = objectId; im.mat[idx] = uint8_t(mat);
    }
  };
  for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
    V v[3] = {tv_[m.i[k]], tv_[m.i[k + 1]], tv_[m.i[k + 2]]};
    V out[4]; int n = 0;
    for (int e = 0; e < 3; e++) {   // clip against the near plane
      const V& A = v[e]; const V& Bv = v[(e + 1) % 3]; bool ia = A.c.z >= nearZ, ib = Bv.c.z >= nearZ;
      if (ia) { if (n < 4) out[n++] = A; }
      if (ia != ib && n < 4) { float t = (nearZ - A.c.z) / (Bv.c.z - A.c.z); V q = A; q.c = A.c + (Bv.c - A.c) * t; q.n = unit(A.n + (Bv.n - A.n) * t); q.col = A.col + (Bv.col - A.col) * t; out[n++] = q; }
    }
    if (n >= 3) tri(out[0], out[1], out[2]);
    if (n == 4) tri(out[0], out[2], out[3]);
  }
}

// Draw a flat ground plane (road grey with a dashed centre line) so heights can be judged.
inline void ground(Image& im, const Camera& cam, float aspect) {
  Basis3 cb = basis(cam.yaw, cam.pitch, cam.roll); Vec3 cr = cb.x, cu = cb.y, cf = -cb.z;
  const float tv = std::tan(cam.fov * 0.5f), th = tv * aspect;
  for (int y = 0; y < im.h; y++) for (int x = 0; x < im.w; x++) {
    Vec3 d = cr * ((x + 0.5f) / im.w * 2 - 1) * th + cu * (1 - (y + 0.5f) / im.h * 2) * tv + cf;
    if (d.y >= -1e-4f) continue; float t = -cam.p.y / d.y; if (t <= 0) continue;
    size_t idx = size_t(y) * im.w + x; if (t * length(d) * 0 + t >= im.depth[idx]) continue;
    Vec3 p = cam.p + d * t; float dist = t * length(d); (void)dist;
    float g = 0.23f; bool mark = std::fabs(p.x + 0.0f) < 0.07f && std::fmod(std::fabs(p.z), 6.f) < 3.f;
    float lane = std::fabs(std::fabs(p.x) - 3.5f) < 0.07f; if (std::fabs(p.x) > 5.f) g = 0.42f;
    float v = mark || lane ? 0.8f : g; float fog = std::min(1.f, dist / 400.f);
    uint8_t c = linToSrgb8(v * (1 - fog) + 0.6f * fog);
    im.rgb[idx * 3] = c; im.rgb[idx * 3 + 1] = c; im.rgb[idx * 3 + 2] = c; im.obj[idx] = -2; im.depth[idx] = t;
  }
}
}
