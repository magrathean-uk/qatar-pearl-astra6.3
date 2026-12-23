// Portable checks for the four measured hands-free starts (docs/DriveStarts.md):
// one canonical table, the exact --pose --demo equivalence of --venezia,
// --gateway, --eastbound and --floresta, conflicts, manifests, and a short autopilot run from each point.
// Pass the seconds to drive (default 45). The lead's full-fixture proof is longer.
#include "CaptureOptions.hpp"
#include "DriveStarts.hpp"
#include "Map.hpp"
#include "Motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
using namespace pearl;
using capture::Options;
using capture::parse;

static int failures = 0;
#define CHECK(x)                                                               \
  do {                                                                         \
    if (!(x)) {                                                                \
      std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x);                \
      ++failures;                                                              \
    }                                                                          \
  } while (0)

static bool same(const Pose &a, const Pose &b) { return std::memcmp(&a, &b, sizeof(Pose)) == 0; }
static bool ok(std::vector<std::string> a) {
  Options o;
  return parse(a, o);
}
// Every Options field the App reads for a run, apart from the start itself.
static bool sameRun(const Options &a, const Options &b) {
  return a.demo == b.demo && a.tour == b.tour && a.pose == b.pose && a.eye == b.eye &&
         a.showCar == b.showCar && a.lens == b.lens && a.causeway == b.causeway &&
         a.arrival == b.arrival && a.camera == b.camera && a.haze == b.haze && a.night == b.night &&
         a.blueSky == b.blueSky && a.sunSet == b.sunSet && a.timeOffset == b.timeOffset &&
         a.vfov == b.vfov && a.lookYaw == b.lookYaw && a.lookPitch == b.lookPitch &&
         a.width == b.width && a.height == b.height && a.frames == b.frames && a.liveFps == b.liveFps &&
         same(a.start, b.start);
}

int main(int argc, char **argv) {
  const int seconds = argc > 1 ? std::atoi(argv[1]) : 45;
  const std::string dir = argc > 2 ? argv[2] : ".";
  namespace ds = drivestarts;
  // One table: ids, flags, free keys (V 9, G 5, E 14, F 3 on the ANSI layout).
  {
    CHECK(std::size(ds::all) == 5 && ds::venezia.id == 1 && ds::gateway.id == 2 && ds::eastbound.id == 3);
    CHECK(ds::floresta.id == 4 && ds::floresta.key == 3 && std::string_view(ds::floresta.name) == "Floresta");
    CHECK(ds::byFlag("--floresta") == &ds::all[3] && ds::byKey(3) == &ds::all[3]);
    CHECK(!ds::byFlag("--Floresta") && !ds::byFlag("floresta") && !ds::byFlag("--floresta ") && !ds::byKey(3 + 256));
    CHECK(ds::eastbound.key == 14 && ds::byFlag("--eastbound") == &ds::all[2] && ds::byKey(14) == &ds::all[2]);
    CHECK(ds::safliya.id == 5 && ds::safliya.key == 40 && std::string_view(ds::safliya.name) == "Kiosks");
    CHECK(ds::byFlag("--safliya") == &ds::all[4] && ds::byKey(40) == &ds::all[4] && !ds::byKey(40 + 256));
    CHECK(!ds::byFlag("--Safliya") && !ds::byFlag("safliya") && !ds::byFlag("--safliya ") && !ds::byFlag("-safliya"));
    CHECK(!ds::byFlag("--Eastbound") && !ds::byFlag("eastbound") && !ds::byFlag("--east"));
    for (const auto &a : ds::all)
      for (const auto &b : ds::all)
        CHECK(&a == &b || (a.id != b.id && a.key != b.key && a.name[0] != b.name[0] &&
                           std::string_view(a.flag) != b.flag));
    CHECK(ds::venezia.key == 9 && ds::gateway.key == 5);
    CHECK(ds::byFlag("--venezia") == &ds::all[0] && ds::byFlag("--gateway") == &ds::all[1]);
    CHECK(!ds::byFlag("--Venezia") && !ds::byFlag("venezia") && !ds::byFlag(""));
    CHECK(ds::byKey(9) == &ds::all[0] && ds::byKey(5) == &ds::all[1] && !ds::byKey(38));
    // Keys already taken in AppCommands.hpp: driving, X, C, P, T, I, J, N, L, H, B, M,
    // Delete, forward delete and the ten number keys.
    const unsigned taken[] = {7, 13, 126, 1, 125, 2, 124, 0, 123, 49, 15, 8, 35, 17, 34, 38, 45,
                              37, 4, 11, 46, 51, 117, 18, 19, 20, 21, 23, 22, 26, 28, 25, 29};
    for (unsigned k : taken)
      CHECK(!ds::byKey(k));
  }
  // --venezia and --gateway are exactly "--pose x z yaw --demo".
  for (const auto &s : ds::all) {
    Options preset, manual, reversed;
    CHECK(parse({s.flag}, preset));
    CHECK(parse({"--pose", s.x, s.z, s.yaw, "--demo"}, manual));
    CHECK(parse({"--demo", s.flag}, reversed));
    CHECK(sameRun(preset, manual) && sameRun(reversed, manual) && preset.driveStart == s.id &&
          !manual.driveStart);
    CHECK(preset.pose && preset.demo && !preset.tour && !preset.causeway && !preset.arrival &&
          !preset.eye && !preset.lens && preset.shot.empty() && !preset.frames);
    CHECK(same(capture::startPose(s), manual.start));
    std::printf("%s %s: x=%.3f z=%.3f yaw=%.4f rad\n", s.name, s.flag, preset.start.p.x,
                preset.start.p.z, preset.start.yaw);
  }
  {
    Options v, g;
    CHECK(parse({"--venezia"}, v) && v.start.p.x == -638.58f && v.start.p.z == -730.6f &&
          v.start.yaw == 180.f * (capture::pi / 180));
    CHECK(parse({"--gateway"}, g) && g.start.p.x == -1264.1f && g.start.p.z == -179.92f &&
          g.start.yaw == 37.f * (capture::pi / 180));
    Options e;
    CHECK(parse({"--eastbound"}, e) && e.start.p.x == 39.25f && e.start.p.z == -163.41f &&
          e.start.yaw == 108.f * (capture::pi / 180));
    Options f, fPose;
    CHECK(parse({"--floresta"}, f) && f.start.p.x == 795.37f && f.start.p.z == -200.93f &&
          f.start.yaw == 100.2f * (capture::pi / 180));
    CHECK(parse({"--pose", "795.37", "-200.93", "100.2", "--demo"}, fPose) && sameRun(f, fPose) && f.driveStart == 4);
    Options k, kPose, kKey;
    CHECK(parse({"--safliya"}, k) && k.start.p.x == -2253.0791f && k.start.p.z == -348.2090f &&
          k.start.yaw == 99.549f * (capture::pi / 180) && k.driveStart == 5);
    CHECK(parse({"--pose", "-2253.0791", "-348.2090", "99.549", "--demo"}, kPose) && sameRun(k, kPose) && !kPose.driveStart);
    CHECK(parse({ds::byKey(40)->flag}, kKey) && sameRun(kKey, kPose) && same(capture::startPose(*ds::byKey(40)), kPose.start));
  }
  // Ordinary defaults and existing combinations are unchanged.
  {
    Options plain;
    CHECK(parse({}, plain) && !plain.pose && !plain.demo && !plain.driveStart && !plain.tour);
    CHECK(ok({"--pose", "1", "2", "90", "--eye", "1", "2", "3", "0", "0", "--show-car"}));
    CHECK(ok({"--pose", "1", "2", "90", "--pose", "3", "4", "0"}));
    CHECK(ok({"--tour"}) && ok({"--causeway"}) && ok({"--arrival"}) && ok({"--demo"}));
    CHECK(ok({"--tour", "--pose", "1", "2", "3"}));
    CHECK(!ok({"--causeway", "--pose", "1", "2", "3"}) && !ok({"--arrival", "--causeway"}));
    CHECK(!ok({"--pose", "1", "2"}) && !ok({"--pose", "1", "x", "3"}));
  }
  // Accepted with every capture mode, light, lens and the free eye.
  for (const auto &s : ds::all) {
    const std::string f = s.flag;
    CHECK(ok({f, f}) && ok({f, "--demo"}) && ok({f, "--blue-sky", "--haze", "--night"}));
    CHECK(ok({f, "--shot", "a.png"}) && ok({"--shot", "a.png", f, "--time", "30"}));
    CHECK(ok({f, "--benchmark", "300"}) && ok({"--benchmark", "300", f, "--30fps"}));
    CHECK(ok({f, "--video", "a.mp4", "--audio", "a.wav", "--seconds", "60", "--fps", "30"}));
    CHECK(ok({f, "--shots", "m.txt"}) && ok({f, "--shot", "a.png", "--track", "t.txt"}));
    CHECK(ok({f, "--eye", "1", "2", "3", "0", "0", "--show-car"}) && ok({f, "--camera", "chase"}));
    CHECK(ok({f, "--vfov", "60", "--look", "10", "-5", "--sun", "1", "1", "0"}));
  }
  // Two starts at once are rejected in either order.
  for (const auto &s : ds::all) {
    const std::string f = s.flag, other = s.id == 1 ? "--gateway" : "--venezia";
    CHECK(!ok({f, other}) && !ok({other, f}));
    CHECK(!ok({f, "--pose", "1", "2", "3"}) && !ok({"--pose", "1", "2", "3", f}));
    CHECK(!ok({f, "--tour"}) && !ok({"--tour", f}));
    CHECK(!ok({f, "--causeway"}) && !ok({"--causeway", f}));
    CHECK(!ok({f, "--arrival"}) && !ok({"--arrival", f}));
    CHECK(!ok({f, "1"}) && !ok({f + "=1"}));
    for (const auto &o : ds::all)
      if (o.id != s.id)
        CHECK(!ok({f, o.flag}) && !ok({f, "--demo", o.flag}) && !ok({"--shot", "a.png", o.flag, f}));
  }
  // Manifest lines: each line owns or inherits its start; conflicts fail.
  {
    {
      std::ofstream m(dir + "/starts.txt");
      m << "a.png --venezia\nb.png --gateway --time 20 --blue-sky\nc.png\nd.png --pose 1 2 90\n"
           "e.png --venezia --eye 1 2 3 0 0 --show-car\n";
    }
    Options base, v, g;
    CHECK(parse({"--shots", dir + "/starts.txt"}, base));
    CHECK(parse({"--venezia"}, v) && parse({"--gateway"}, g));
    std::vector<Options> shots;
    std::string why;
    CHECK(capture::manifest(dir + "/starts.txt", base, shots, why) && shots.size() == 5);
    if (shots.size() == 5) {
      CHECK(same(shots[0].start, v.start) && shots[0].demo && shots[0].driveStart == 1);
      CHECK(same(shots[1].start, g.start) && shots[1].demo && shots[1].timeOffset == 20 &&
            shots[1].blueSky && shots[1].driveStart == 2);
      CHECK(!shots[2].pose && !shots[2].demo && !shots[2].driveStart && !shots[2].blueSky);
      CHECK(shots[3].pose && !shots[3].demo && !shots[3].driveStart && shots[3].start.p.x == 1);
      CHECK(same(shots[4].start, v.start) && shots[4].eye && shots[4].showCar);
    }
    Options inherited;
    CHECK(parse({"--gateway", "--shots", dir + "/starts.txt"}, inherited));
    {
      std::ofstream m(dir + "/inherit.txt");
      m << "a.png\nb.png --gateway --time 5\n";
    }
    CHECK(capture::manifest(dir + "/inherit.txt", inherited, shots, why) && shots.size() == 2);
    if (shots.size() == 2)
      CHECK(same(shots[0].start, g.start) && same(shots[1].start, g.start) && shots[0].demo &&
            shots[1].timeOffset == 5);
    for (const char *line : {"x.png --venezia --gateway\n", "x.png --venezia --pose 1 2 3\n",
                             "x.png --gateway --tour\n", "x.png --venezia 1\n"}) {
      { std::ofstream m(dir + "/bad.txt"); m << line; }
      std::vector<Options> none;
      CHECK(!capture::manifest(dir + "/bad.txt", base, none, why) && none.empty());
    }
    // An inherited start conflicts with another start on the line.
    for (const char *line : {"x.png --venezia\n", "x.png --pose 1 2 3\n"}) {
      { std::ofstream m(dir + "/bad.txt"); m << line; }
      std::vector<Options> none;
      CHECK(!capture::manifest(dir + "/bad.txt", inherited, none, why) && none.empty());
    }
    // E on its own lines, inherited, and against the other starts.
    {
      std::ofstream m(dir + "/east.txt");
      m << "a.png --eastbound --time 9\nb.png\nc.png --venezia\n";
    }
    Options e, eastBase;
    CHECK(parse({"--eastbound"}, e) && parse({"--shots", dir + "/east.txt"}, eastBase));
    CHECK(capture::manifest(dir + "/east.txt", eastBase, shots, why) && shots.size() == 3);
    if (shots.size() == 3)
      CHECK(same(shots[0].start, e.start) && shots[0].demo && shots[0].driveStart == 3 &&
            shots[0].timeOffset == 9 && !shots[1].pose && !shots[1].driveStart &&
            same(shots[2].start, v.start) && shots[2].driveStart == 1);
    Options eastInherited;
    CHECK(parse({"--eastbound", "--shots", dir + "/inherit.txt"}, eastInherited));
    {
      std::ofstream m(dir + "/inherit-e.txt");
      m << "a.png\nb.png --eastbound --blue-sky\n";
    }
    CHECK(capture::manifest(dir + "/inherit-e.txt", eastInherited, shots, why) && shots.size() == 2);
    if (shots.size() == 2)
      CHECK(same(shots[0].start, e.start) && same(shots[1].start, e.start) &&
            shots[0].driveStart == 3 && shots[1].blueSky);
    for (const char *line : {"x.png --eastbound --gateway\n", "x.png --venezia --eastbound\n",
                             "x.png --eastbound --pose 1 2 3\n", "x.png --eastbound --causeway\n",
                             "x.png --eastbound 1\n"}) {
      { std::ofstream m(dir + "/bad.txt"); m << line; }
      std::vector<Options> none;
      CHECK(!capture::manifest(dir + "/bad.txt", base, none, why) && none.empty());
    }
    for (const char *line : {"x.png --venezia\n", "x.png --gateway\n", "x.png --pose 1 2 3\n"}) {
      { std::ofstream m(dir + "/bad.txt"); m << line; }
      std::vector<Options> none;
      CHECK(!capture::manifest(dir + "/bad.txt", eastInherited, none, why) && none.empty());
    }
    // F likewise: its own line, inherited, and against every other start.
    { std::ofstream m(dir + "/floresta.txt"); m << "a.png --floresta --time 7\nb.png\nc.png --eastbound\n"; }
    Options f, fBase, fInherited;
    CHECK(parse({"--floresta"}, f) && parse({"--shots", dir + "/floresta.txt"}, fBase));
    CHECK(capture::manifest(dir + "/floresta.txt", fBase, shots, why) && shots.size() == 3);
    if (shots.size() == 3)
      CHECK(same(shots[0].start, f.start) && shots[0].demo && shots[0].driveStart == 4 && shots[0].timeOffset == 7 &&
            !shots[1].pose && !shots[1].driveStart && same(shots[2].start, e.start) && shots[2].driveStart == 3);
    CHECK(parse({"--floresta", "--shots", dir + "/inherit.txt"}, fInherited));
    CHECK(!capture::manifest(dir + "/inherit-e.txt", fInherited, shots, why)); // inherited F against E
    { std::ofstream m(dir + "/inherit-f.txt"); m << "a.png\nb.png --floresta --haze\n"; }
    CHECK(capture::manifest(dir + "/inherit-f.txt", fInherited, shots, why) && shots.size() == 2);
    if (shots.size() == 2)
      CHECK(same(shots[0].start, f.start) && same(shots[1].start, f.start) && shots[0].driveStart == 4 && shots[1].haze);
    for (const char *line : {"x.png --floresta --eastbound\n", "x.png --gateway --floresta\n",
                             "x.png --floresta --pose 1 2 3\n", "x.png --floresta --arrival\n", "x.png --floresta 1\n"}) {
      { std::ofstream m(dir + "/bad.txt"); m << line; }
      std::vector<Options> none;
      CHECK(!capture::manifest(dir + "/bad.txt", base, none, why) && none.empty());
    }
  }
  // K likewise: its own line, inherited, and against every other start.
  {
    { std::ofstream m(dir + "/safliya.txt"); m << "a.png --safliya --time 3\nb.png\nc.png --floresta\n"; }
    Options k, f, kBase, kInherited;
    std::vector<Options> shots;
    std::string why;
    CHECK(parse({"--safliya"}, k) && parse({"--floresta"}, f) && parse({"--shots", dir + "/safliya.txt"}, kBase));
    CHECK(capture::manifest(dir + "/safliya.txt", kBase, shots, why) && shots.size() == 3);
    if (shots.size() == 3)
      CHECK(same(shots[0].start, k.start) && shots[0].demo && shots[0].driveStart == 5 && shots[0].timeOffset == 3 &&
            !shots[1].pose && !shots[1].driveStart && same(shots[2].start, f.start) && shots[2].driveStart == 4);
    { std::ofstream m(dir + "/inherit-k.txt"); m << "a.png\nb.png --safliya --night\n"; }
    CHECK(parse({"--safliya", "--shots", dir + "/inherit-k.txt"}, kInherited));
    CHECK(capture::manifest(dir + "/inherit-k.txt", kInherited, shots, why) && shots.size() == 2);
    if (shots.size() == 2)
      CHECK(same(shots[0].start, k.start) && same(shots[1].start, k.start) && shots[0].driveStart == 5 && shots[1].night);
    CHECK(!capture::manifest(dir + "/safliya.txt", kInherited, shots, why)); // inherited K against F
    for (const char *line : {"x.png --safliya --floresta\n", "x.png --venezia --safliya\n", "x.png --safliya --pose 1 2 3\n",
                             "x.png --safliya --tour\n", "x.png --safliya 1\n"}) {
      { std::ofstream m(dir + "/bad.txt"); m << line; }
      std::vector<Options> none;
      CHECK(!capture::manifest(dir + "/bad.txt", kBase, none, why) && none.empty());
    }
  }
  // Both points sit on a carriageway and the plain autopilot drives on from
  // there without hits or leaving the road (map, traffic and parked cars;
  // the native lane adds road walls and fixtures).
  {
    MapData map = loadMap("assets/pearl.map");
    CHECK(!map.ways.empty());
    Motion m;
    m.init(map);
    for (const auto &s : ds::all) {
      Pose at = capture::startPose(s);
      CHECK(m.onRoad(at.p));
      m.reset(at.p, at.yaw);
      Pose p0 = m.player();
      CHECK(length(p0.p - at.p) < .01f && std::abs(std::remainder(p0.yaw - at.yaw, 2 * capture::pi)) < 1e-4f &&
            p0.speed == 0);
      float maxY = 0, east = 0, north = 0, early = 0;
      int offRoad = 0;
      for (int i = 0; i < seconds * 120; ++i) {
        m.step(1.f / 120, m.autopilot());
        Pose p = m.player();
        maxY = std::max(maxY, p.p.y);
        east = std::max(east, p.p.x - at.p.x);
        north = std::max(north, p.p.z - at.p.z);
        if (i == 239)
          early = p.speed;
        offRoad += !m.telemetry().onRoad;
      }
      Pose end = m.player();
      const auto &t = m.telemetry();
      std::printf("%s after %d s: x=%.1f z=%.1f metres=%.1f hits=%d off_road_ticks=%d max_y=%.2f east=%.1f\n",
                  s.name, seconds, end.p.x, end.p.z, t.odometer, t.hits, offRoad, maxY, east);
      CHECK(t.hits == 0 && offRoad == 0 && t.odometer > 4.f * seconds);
      if (s.id == 1)
        CHECK(maxY > .8f); // over the canal bridge under the Nobili link
      else if (s.id == 2)
        CHECK(east > 40); // east along the slip
      else if (s.id == 3)
        CHECK(east > 3.f * seconds); // east past the coral corner towards Viva Bahriya
      else if (s.id == 5) // K: moving on its own within 2 s, on east through the Abraj towers
        CHECK((seconds < 2 || early > 2) && east > std::min(4.f * seconds, 150.f));
      else // F: moving on its own within 2 s, east along the park, round the circle by 40 s
        CHECK((seconds < 2 || early > 2) && east > std::min(6.f * seconds, 350.f) && (seconds < 40 || north > 100));
    }
  }
  if (failures) {
    std::fprintf(stderr, "%d drive start check(s) failed\n", failures);
    return 1;
  }
  std::printf("Drive start checks passed\n");
  return 0;
}
