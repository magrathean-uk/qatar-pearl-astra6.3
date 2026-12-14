// tools/signs/preview.cpp against the real 4096 atlas: stride, clamp, UV mapping and refusal of wrong-size dumps.
// Usage: SignPreviewTest atlas.rgb map tmpdir  x y r g b  [x y r g b ...]   (expected texels decoded independently by ffmpeg)
#define main previewMain
#include "../tools/signs/preview.cpp"
#undef main
#include <cstring>
static int fails = 0, checks = 0;
static void check(bool ok, const std::string& what) { checks++; if (!ok) { fails++; std::printf("FAIL %s\n", what.c_str()); } }
static void writeBytes(const std::string& p, size_t n) { std::ofstream f(p, std::ios::binary); std::string z(n, '\x7f'); f.write(z.data(), std::streamsize(n)); }
int main(int argc, char** argv) {
  if (argc < 9 || (argc - 4) % 5) { std::fprintf(stderr, "usage: SignPreviewTest atlas.rgb map tmpdir x y r g b ...\n"); return 2; }
  const std::string tmp = argv[3];
  check(kN == 4096 && kAtlasBytes == 50331648u, "atlas constant is 4096 rgb24");
  std::string err;
  // Wrong sizes first: each must be refused with a reason, without touching the loaded sheet.
  struct Bad { const char* name; size_t n; } bad[] = {{"old2048", size_t(2048) * 2048 * 3}, {"short1", kAtlasBytes - 1}, {"long1", kAtlasBytes + 1}, {"empty", 0}};
  for (const Bad& b : bad) {
    const std::string p = tmp + "/" + b.name + ".rgb"; writeBytes(p, b.n); err.clear();
    check(!loadAtlas(p.c_str(), err) && err.find("expected 50331648") != std::string::npos, std::string("refuses ") + b.name + ": " + err);
  }
  check(!loadAtlas((tmp + "/missing.rgb").c_str(), err) && err.find("cannot open") != std::string::npos, "refuses a missing dump");
  { const std::string p = tmp + "/old2048.rgb"; char a0[] = "p", a2[] = "x.ppm", a3[] = "0", a4[] = "0", a5[] = "0";
    char* av[] = {a0, const_cast<char*>(p.c_str()), argv[2], a2, a3, a4, a5};
    check(previewMain(7, av) == 2, "preview exits 2 on an old 2048 dump without rendering"); }
  check(loadAtlas(argv[1], err) && atlas.size() == kAtlasBytes, "loads the real 4096 dump: " + err);
  int oldStrideDiffers = 0;
  for (int i = 4; i + 4 < argc; i += 5) {
    const int x = std::atoi(argv[i]), y = std::atoi(argv[i + 1]), r = std::atoi(argv[i + 2]), g = std::atoi(argv[i + 3]), b = std::atoi(argv[i + 4]);
    const std::string at = "texel " + std::to_string(x) + "," + std::to_string(y);
    for (float du : {0.02f, 0.5f, 0.98f}) {   // anywhere inside the texel maps to it
      const Color c = sample(2.f + (x + du) / kN, (y + du) / kN);
      check(int(std::lround(c.x * 255)) == r && int(std::lround(c.y * 255)) == g && int(std::lround(c.z * 255)) == b, at + " matches ffmpeg decode");
    }
    const unsigned char* o = &atlas[(size_t(std::min(y, 2047)) * 2048 + std::min(x, 2047)) * 3];
    oldStrideDiffers += o[0] != r || o[1] != g || o[2] != b;
  }
  check(oldStrideDiffers >= (argc - 4) / 5 - 1, "the old 2048 stride and clamp would misread the probes (" + std::to_string(oldStrideDiffers) + ")");
  // Clamp: UVs on or past the sheet edge read the edge texels, never out of bounds.
  auto same = [](Color a, const unsigned char* p) { return int(std::lround(a.x * 255)) == p[0] && int(std::lround(a.y * 255)) == p[1] && int(std::lround(a.z * 255)) == p[2]; };
  check(same(sample(3.f, 1.f), &atlas[kAtlasBytes - 3]), "u 3, v 1 clamps to the last texel");
  check(same(sample(3.5f, 2.f), &atlas[kAtlasBytes - 3]), "past the far edge clamps to the last texel");
  check(same(sample(1.5f, -1.f), &atlas[0]), "before the origin clamps to the first texel");
  check(same(sample(2.f + 4095.9f / kN, 0.f), &atlas[size_t(4095) * 3]), "top right texel");
  check(same(sample(2.f, 4095.9f / kN), &atlas[size_t(4095) * kN * 3]), "bottom left texel");
  // Bad image size and a full small render.
  { char a0[] = "p", a2[] = "x.ppm", a3[] = "0", a4[] = "0", a5[] = "0", e[] = "1.6", pi[] = "0", fv[] = "58", w0[] = "0";
    char* av[] = {a0, argv[1], argv[2], a2, a3, a4, a5, e, pi, fv, w0}; check(previewMain(11, av) == 1, "W 0 is refused"); }
  { const std::string ppm = tmp + "/out.ppm"; char a0[] = "p", x[] = "1003", z[] = "-90", yaw[] = "124.76", e[] = "1.6", pi[] = "0", fv[] = "58", w[] = "64", h[] = "36", md[] = "60";
    char* av[] = {a0, argv[1], argv[2], const_cast<char*>(ppm.c_str()), x, z, yaw, e, pi, fv, w, h, md};
    check(previewMain(13, av) == 0, "small render succeeds");
    std::ifstream f(ppm, std::ios::binary | std::ios::ate); check(f && f.tellg() == std::streamoff(std::strlen("P6\n64 36\n255\n") + 64 * 36 * 3), "ppm size"); }
  std::printf("%d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
