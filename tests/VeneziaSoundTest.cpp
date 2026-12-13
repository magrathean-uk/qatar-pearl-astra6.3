// Synthetic fixtures and checks for tools/film/VeneziaSound.cpp. No assets needed.
//   venezia-test fixtures DIR FPS [--rate HZ] [--skip KEY] [--junk]   write synthetic simulator clips
//   venezia-test probe VEHICLES_STEM.wav                              check the marker in each driving shot lands on time
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {
constexpr double PI = 3.14159265358979323846;
struct Key { const char* key; double start, dur; };
constexpr Key DRIVE[4] = {{"slip", 13, 8}, {"pass", 21, 6}, {"nobili", 27, 9}, {"disc", 36, 6}};
constexpr Key STILL[5] = {{"bay", 0, 7}, {"watch", 7, 6}, {"aft", 42, 6}, {"runnel", 48, 6}, {"alhambra", 54, 6}};
constexpr double MARK = 2.0;  // seconds into each driving clip

bool writeWav(const std::string& path, int rate, const std::vector<int16_t>& lr) {
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  uint32_t data = uint32_t(lr.size() * 2);
  auto u32 = [&](uint32_t v) { unsigned char b[4] = {uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), uint8_t(v >> 24)}; std::fwrite(b, 1, 4, f); };
  auto u16 = [&](uint16_t v) { unsigned char b[2] = {uint8_t(v), uint8_t(v >> 8)}; std::fwrite(b, 1, 2, f); };
  std::fwrite("RIFF", 1, 4, f); u32(36 + 26 + data); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32(uint32_t(rate)); u32(uint32_t(rate) * 4); u16(4); u16(16);
  const unsigned char list[26] = {'L', 'I', 'S', 'T', 18, 0, 0, 0, 'I', 'N', 'F', 'O', 'I', 'S', 'F', 'T', 6, 0, 0, 0, 'p', 'e', 'a', 'r', 'l', 0};
  std::fwrite(list, 1, sizeof list, f);  // an extra chunk the reader must skip
  std::fwrite("data", 1, 4, f); u32(data);
  bool ok = std::fwrite(lr.data(), 2, lr.size(), f) == lr.size();
  return std::fclose(f) == 0 && ok;
}
// A plausible engine: firing harmonics wandering with load, tyre noise, and the simulator's 0.4 s swell-in.
std::vector<int16_t> engine(uint64_t seed, double dur, int rate, bool marker) {
  long n = std::lround(dur * rate);
  std::vector<int16_t> out(size_t(n) * 2);
  uint64_t s = seed * 0x9e3779b97f4a7c15ull + 1;
  double ph = 0, lpL = 0, lpR = 0;
  for (long i = 0; i < n; i++) {
    double t = double(i) / rate, f = 38 + 6 * std::sin(0.7 * t + double(seed)) + 3 * t / dur;
    ph += 2 * PI * f / rate;
    s ^= s << 13; s ^= s >> 7; s ^= s << 17;
    double w1 = double(s >> 11) / 9007199254740992.0 * 2 - 1;
    s ^= s << 13; s ^= s >> 7; s ^= s << 17;
    double w2 = double(s >> 11) / 9007199254740992.0 * 2 - 1;
    lpL += 0.08 * (w1 - lpL); lpR += 0.08 * (w2 - lpR);
    double x = 0.5 * std::sin(ph) + 0.25 * std::sin(2 * ph + 0.3) + 0.12 * std::sin(3 * ph + 1.1);
    double swell = std::min(1.0, t / 0.4);
    double l = (0.05 * x + 0.03 * lpL) * swell * swell, r = (0.05 * x + 0.03 * lpR) * swell * swell;
    if (marker && i == std::lround(MARK * rate)) { l = 0.3; r = 0.3; }
    out[size_t(2 * i)] = int16_t(std::lround(std::clamp(l, -1.0, 1.0) * 32767));
    out[size_t(2 * i + 1)] = int16_t(std::lround(std::clamp(r, -1.0, 1.0) * 32767));
  }
  return out;
}
int fixtures(int argc, char** argv) {
  std::string dir = argv[2], skip; int fps = std::atoi(argv[3]), rate = 48000; bool junk = false;
  for (int i = 4; i < argc; i++) {
    std::string a = argv[i];
    if (a == "--rate" && i + 1 < argc) rate = std::atoi(argv[++i]);
    else if (a == "--skip" && i + 1 < argc) skip = argv[++i];
    else if (a == "--junk") junk = true;
  }
  for (int k = 0; k < 4; k++) {
    if (skip == DRIVE[k].key) continue;
    std::string p = dir + "/" + DRIVE[k].key + "-" + std::to_string(fps) + ".wav";
    if (!writeWav(p, rate, engine(uint64_t(k + 1), DRIVE[k].dur, rate, true))) { std::fprintf(stderr, "cannot write %s\n", p.c_str()); return 1; }
  }
  if (junk)  // a loud idle in the static shots' capture audio: must be ignored
    for (auto& s : STILL) {
      std::vector<int16_t> v(size_t(std::lround(s.dur * 48000)) * 2);
      for (size_t i = 0; i < v.size(); i++) v[i] = int16_t(std::lround(20000 * std::sin(2 * PI * 997 * double(i / 2) / 48000)));
      if (!writeWav(dir + "/" + s.key + "-" + std::to_string(fps) + ".wav", 48000, v)) return 1;
    }
  return 0;
}
int probe(const char* path) {
  FILE* f = std::fopen(path, "rb");
  if (!f) { std::fprintf(stderr, "cannot read %s\n", path); return 1; }
  std::vector<unsigned char> d;
  unsigned char b[65536]; size_t got;
  while ((got = std::fread(b, 1, sizeof b, f)) > 0) d.insert(d.end(), b, b + got);
  std::fclose(f);
  if (d.size() < 44 + size_t(2880000) * 4) { std::fprintf(stderr, "short stem\n"); return 1; }
  auto at = [&](long n) { const unsigned char* p = d.data() + 44 + size_t(n) * 4; return std::abs(int(int16_t(p[0] | p[1] << 8))) + std::abs(int(int16_t(p[2] | p[3] << 8))); };
  int bad = 0;
  for (auto& k : DRIVE) {
    long want = std::lround((k.start + MARK) * 48000), best = -1; int top = -1;
    for (long n = want - 24000; n < want + 24000; n++) if (at(n) > top) { top = at(n); best = n; }
    std::printf("marker %-6s expected=%ld found=%ld delta=%ld\n", k.key, want, best, best - want);
    if (std::labs(best - want) > 48) bad = 1;
  }
  return bad;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc >= 4 && !std::strcmp(argv[1], "fixtures")) return fixtures(argc, argv);
  if (argc == 3 && !std::strcmp(argv[1], "probe")) return probe(argv[2]);
  std::fprintf(stderr, "usage: venezia-test fixtures DIR FPS [--rate HZ] [--skip KEY] [--junk] | probe STEM.wav\n");
  return 2;
}
