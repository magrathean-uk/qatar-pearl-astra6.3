// Portable checks for film camera tracks, sun overrides and their capture flags.
#include "CameraTrack.hpp"
#include "CaptureOptions.hpp"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
using namespace pearl;
using namespace pearl::film;

static int failures = 0;
#define CHECK(x)                                                               \
  do {                                                                         \
    if (!(x)) {                                                                \
      std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x);                \
      ++failures;                                                              \
    }                                                                          \
  } while (0)

static bool load(const std::string &text, Track &t, std::string *why = nullptr) {
  std::istringstream in(text);
  std::string error;
  bool ok = parseTrack(in, t, error);
  if (why)
    *why = error;
  return ok;
}
static bool near(float a, float b, float e = 1e-4f) { return std::abs(a - b) <= e; }
static bool near(Vec3 a, Vec3 b, float e = 1e-4f) { return length(a - b) <= e; }
static bool same(const Camera &a, const Camera &b) {
  return a.p.x == b.p.x && a.p.y == b.p.y && a.p.z == b.p.z && a.yaw == b.yaw &&
         a.pitch == b.pitch && a.roll == b.roll && a.fov == b.fov;
}
static bool finite(const Camera &c) {
  return std::isfinite(c.p.x) && std::isfinite(c.p.y) && std::isfinite(c.p.z) &&
         std::isfinite(c.yaw) && std::isfinite(c.pitch) && std::isfinite(c.fov);
}
static const float deg = float(trackPi / 180);

int main(int argc, char **argv) {
  const std::string dir = argc > 1 ? argv[1] : ".";
  // Two keys: linear, constant speed, no ease; comments and blank lines.
  {
    Track t;
    std::string why;
    CHECK(load("# dolly\n\n0 0 2 0  0 2 -10 40 # start\n4 8 2 0 8 2 -10 40\n", t, &why));
    CHECK(t.size() == 2 && t.duration() == 4);
    for (int i = 0; i <= 40; ++i) {
      double s = i * .1;
      Camera c = t.sample(s);
      CHECK(near(c.p, {float(2 * s), 2, 0}, 2e-5f));
      CHECK(near(c.yaw, 0) && near(c.pitch, 0) && c.roll == 0 && near(c.fov, 40 * deg));
    }
    // Clamped outside the shot, NaN to the first frame.
    CHECK(same(t.sample(-3), t.sample(0)) && same(t.sample(9), t.sample(4)));
    CHECK(same(t.sample(std::nan("")), t.sample(0)));
    // Deterministic.
    CHECK(same(t.sample(1.2345), t.sample(1.2345)));
  }
  // Invalid tracks are rejected with a reason.
  {
    const char *bad[] = {
        "",                                          // empty
        "# only comments\n",                         // no keys
        "0 0 0 0 1 0 0 50\n",                        // one key
        "0.5 0 0 0 1 0 0 50\n1 1 0 0 2 0 0 50\n",    // not starting at 0
        "0 0 0 0 1 0 0 50\n0 1 0 0 2 0 0 50\n",      // not increasing
        "0 0 0 0 1 0 0 50\n2 1 0 0 2 0 0 50\n1 1 0 0 2 0 0 50\n",
        "0 0 0 0 1 0 0 50\n0.0005 1 0 0 2 0 0 50\n", // gap below 1 ms
        "0 0 0 0 1 0 0\n1 1 0 0 2 0 0 50\n",         // 7 numbers
        "0 0 0 0 1 0 0 50 9\n1 1 0 0 2 0 0 50\n",    // 9 numbers
        "0 0 0 0 1 0 0 50\n1 nan 0 0 2 0 0 50\n",    // NaN
        "0 0 0 0 1 0 0 50\n1 inf 0 0 2 0 0 50\n",    // infinity
        "0 0 0 0 1 0 0 50\n1 1x 0 0 2 0 0 50\n",     // junk
        "0 0 0 0 1 0 0 14.9\n1 1 0 0 2 0 0 50\n",    // fov low
        "0 0 0 0 1 0 0 50\n1 1 0 0 2 0 0 100.1\n",   // fov high
        "0 0 0 0 0 0 0 50\n1 1 0 0 2 0 0 50\n",      // aim on eye
        "0 0 0 0 1 0 0 50\n1 1 0 0 2 0 0 50\n4000 1 0 0 2 0 0 50\n",
        "0 0 0 0 1 0 0 50\n1 200000 0 0 2 0 0 50\n", // beyond 100 km
    };
    for (const char *text : bad) {
      Track t;
      std::string why;
      CHECK(!load(text, t, &why) && !why.empty() && t.empty());
    }
    std::string big;
    for (size_t k = 0; k <= maxKeys; ++k)
      big += std::to_string(k * .01) + " 0 0 0 1 0 0 50\n";
    Track t;
    CHECK(!load(big, t));
    Track failed;
    std::string why;
    CHECK(!loadTrack(dir + "/missing-track.txt", failed, why) && why.find("cannot open") == 0);
    // Limits are inclusive.
    CHECK(load("0 0 0 0 1 0 0 15\n0.001 1 0 0 2 0 0 100\n", t));
  }
  // Leading and trailing pauses hold exactly; motion is monotone along the chord.
  {
    Track t;
    CHECK(load("0 0 1 0 0 1 -5 50\n2 0 1 0 0 1 -5 50\n5 30 1 0 30 1 -5 50\n7 30 1 0 30 1 -5 50\n", t));
    Camera a = t.sample(0);
    for (double s = 0; s <= 2; s += .01)
      CHECK(same(t.sample(s), a));
    Camera z = t.sample(7);
    for (double s = 5; s <= 7.0001; s += .01)
      CHECK(same(t.sample(s), z));
    float last = -1;
    for (double s = 2; s <= 5; s += 1. / 240) {
      Camera c = t.sample(s);
      CHECK(c.p.x >= last && near(c.yaw, 0) && near(c.p.z, 0));
      last = c.p.x;
    }
    // Eases out of and into the holds (zero velocity at the pause keys).
    CHECK(t.sample(2.01).p.x < .01f && t.sample(4.99).p.x > 29.99f);
  }
  // Orbit across south: yaw crosses +-180 degrees without a jump, keeps
  // turning one way, and the eye stays near the circle with finite velocity.
  {
    std::ostringstream s;
    const float r = 20;
    for (int k = 0; k <= 12; ++k) {
      float a = (90 + 30 * k) * deg; // bearing of the eye from the centre
      // Eye at bearing a from centre (100, 3, -50); aim at the centre.
      float ex = 100 + r * std::sin(a), ez = -50 - r * std::cos(a);
      s << k * .5 << ' ' << ex << " 3 " << ez << " 100 3 -50 " << (40 + k) << '\n';
    }
    Track t;
    std::string why;
    CHECK(load(s.str(), t, &why));
    Camera prev = t.sample(0);
    double maxStep = 0, maxSpeed = 0;
    bool monotone = true;
    for (int i = 1; i <= 6 * 240; ++i) {
      Camera c = t.sample(i / 240.);
      CHECK(finite(c));
      double step = c.yaw - prev.yaw;
      maxStep = std::max(maxStep, std::abs(step));
      monotone &= step > 0;
      maxSpeed = std::max(maxSpeed, double(length(c.p - prev.p)) * 240);
      CHECK(std::abs(length(c.p - Vec3{100, 3, -50}) - r) < .06f * r);
      CHECK(c.fov >= prev.fov && c.fov <= (52 * deg) + 1e-6f); // FOV continuous, monotone
      prev = c;
    }
    CHECK(maxStep < .02 && monotone);
    CHECK(maxSpeed < 3 * (2 * r * std::sin(15 * deg)) / .5); // bounded by the tangent limit
    CHECK(t.sample(6).yaw - t.sample(0).yaw > 5.9f);         // 360 degrees, unwrapped
  }
  // Fixed eye panning: yaw never turns back mid-shot, also with uneven keys.
  {
    Track t;
    CHECK(load("0 0 2 0 -10 2 -10 35\n1 0 2 0 -9 2 -10 35\n4 0 2 0 10 2 -10 35\n4.5 0 2 0 30 2 -10 35\n", t));
    float prev = t.sample(0).yaw;
    for (double s = 1. / 240; s <= 4.5; s += 1. / 240) {
      float y = t.sample(s).yaw;
      CHECK(y >= prev - 1e-6f);
      prev = y;
    }
  }
  // C1 at interior keys: left and right velocities agree.
  {
    Track t;
    CHECK(load("0 0 2 0 0 2 -9 50\n1 5 2 -2 5 2 -12 60\n3 6 4 -9 6 2 -20 70\n", t));
    const double h = 1e-4;
    Vec3 eye0, eye1, eye2, aim;
    double f;
    t.points(1 - h, eye0, aim, f);
    t.points(1, eye1, aim, f);
    t.points(1 + h, eye2, aim, f);
    Vec3 left = (eye1 - eye0) / float(h), right = (eye2 - eye1) / float(h);
    CHECK(length(left - right) < .05f * length(left) + .05f);
  }
  // FOV between keys stays within its keys and is monotone; keys exact.
  {
    Track t;
    CHECK(load("0 0 2 0 0 2 -9 30\n1 0 2 0 0 2 -9 60\n2.5 0 2 0 0 2 -9 45\n3 0 2 0 0 2 -9 45\n", t));
    CHECK(near(t.sample(1).fov, 60 * deg) && near(t.sample(2.5).fov, 45 * deg));
    float prev = t.sample(0).fov;
    for (double s = .01; s <= 1; s += .01) {
      float v = t.sample(s).fov;
      CHECK(v >= prev - 1e-6f && v <= 60 * deg + 1e-6f);
      prev = v;
    }
    prev = t.sample(1).fov;
    for (double s = 1.01; s <= 2.5; s += .01) {
      float v = t.sample(s).fov;
      CHECK(v <= prev + 1e-6f && v >= 45 * deg - 1e-6f);
      prev = v;
    }
  }
  // Straight down and eye passing through the aim point stay finite and steady.
  {
    Track t;
    CHECK(load("0 0 100 0 0 0 0 60\n2 0 100 0 0 0 -50 60\n", t));
    Camera c = t.sample(0);
    CHECK(finite(c) && near(c.pitch, -float(trackPi / 2), 1e-3f) && near(c.yaw, 0));
    float prev = c.yaw;
    for (double s = 0; s <= 2; s += .005) {
      Camera k = t.sample(s);
      CHECK(finite(k) && std::abs(k.yaw - prev) < .01f);
      prev = k.yaw;
    }
    Track through;
    CHECK(load("0 -10 2 0 0 2 0 50\n2 10 2 0 0 2 0 50\n", through));
    for (double s = 0; s <= 2; s += .001)
      CHECK(finite(through.sample(s)));
    CHECK(near(through.sample(0).yaw, float(trackPi / 2)));
  }
  // Nominal frame time: absolute, offset by --time, independent of 120 Hz ticks.
  {
    CHECK(frameTime(0, 0, 30) == 0 && frameTime(2.5, 0, 24) == 2.5);
    CHECK(std::abs(frameTime(2, 45, 30) - 3.5) < 1e-12);
    CHECK(std::abs(frameTime(0, 1799, 30) - 59.966666666666667) < 1e-9);
    Track t;
    CHECK(load("0 0 2 0 0 2 -9 50\n60 300 2 0 300 2 -9 50\n", t));
    CHECK(near(t.sample(frameTime(10, 30, 30)).p.x, 55, 1e-3f));
  }
  // Sun overrides and the L cycle.
  {
    Vec3 s;
    CHECK(sunDirection({2, 1, 0}, s) && near(length(s), 1, 1e-6f) && near(s, {.894427f, .447214f, 0}));
    CHECK(!sunDirection({1, 0, 0}, s) && !sunDirection({1, -.1f, 0}, s));
    CHECK(!sunDirection({0, 0, 0}, s) && !sunDirection({std::nanf(""), 1, 0}, s));
    CHECK(!sunDirection({INFINITY, 1, 0}, s));
    Vec3 clear = sunPreset(0), dawn = sunPreset(1), late = sunPreset(2), boulevard = sunPreset(3);
    CHECK(clear.x == Frame{}.sun.x && clear.y == Frame{}.sun.y && clear.z == Frame{}.sun.z);
    CHECK(near(length(dawn), 1, 1e-6f) && near(length(late), 1, 1e-6f) && near(length(boulevard), 1, 1e-6f));
    CHECK(near(dawn, unit(Vec3{.94f, .135f, -.274f})) && near(late, unit(Vec3{-.968f, .11f, -.21f})));
    // Slot 3: the measured Boulevard afternoon, already unit length, at 223
    // degrees clockwise from north (-z, +x east) and 26.5 degrees up.
    CHECK(near(boulevard, {-.610344f, .446198f, .654514f}, 2e-6f));
    {
      const double deg = 180 / trackPi;
      double azimuth = std::atan2(double(boulevard.x), -double(boulevard.z)) * deg;
      if (azimuth < 0)
        azimuth += 360;
      const double elevation = std::asin(double(boulevard.y)) * deg;
      CHECK(std::abs(azimuth - 223) < .01 && std::abs(elevation - 26.5) < .01);
      // South-west and clearly above the low dawn and evening presets.
      CHECK(boulevard.x < 0 && boulevard.z > 0 && boulevard.y > 2 * late.y && boulevard.y > 2 * dawn.y);
      CHECK(boulevard.y > .4f); // full clear-day weight in Pearl.metal starts at .36
    }
    // Every slot is a distinct, finite, above-horizon direction; the added
    // slots are unit length (slot 0 keeps the Frame default exactly as before).
    for (int a = 0; a < sunPresets; ++a) {
      Vec3 s = sunPreset(a), again;
      CHECK(std::isfinite(s.x) && std::isfinite(s.y) && std::isfinite(s.z) && s.y > 0);
      CHECK(sunDirection(s, again) && (a == 0 || near(again, s, 1e-6f)));
      for (int b = a + 1; b < sunPresets; ++b)
        CHECK(length(s - sunPreset(b)) > .1f);
    }
    // Out-of-range slots fall back to the clear default, never garbage.
    CHECK(near(sunPreset(sunPresets), clear, 0) && near(sunPreset(-1), clear, 0));
    // Repeated L: 0 -> 1 -> 2 -> 3 -> 0, twice round, as App.mm advances it.
    CHECK(sunPresets == 4);
    int slot = 0;
    const int order[] = {1, 2, 3, 0, 1, 2, 3, 0};
    for (int i = 0; i < 8; ++i) {
      slot = (slot + 1) % sunPresets;
      CHECK(slot == order[i]);
      CHECK(near(sunPreset(slot), slot == 0 ? clear : slot == 1 ? dawn : slot == 2 ? late : boulevard, 0));
    }
    CHECK(slot == 0);
  }
  // Capture flags.
  {
    using capture::Options;
    using capture::parse;
    auto ok = [](std::vector<std::string> a) {
      Options o;
      return parse(a, o);
    };
    CHECK(ok({"--shot", "a.png", "--track", "t.txt"}));
    CHECK(ok({"--video", "a.mp4", "--seconds", "60", "--fps", "30", "--track", "t.txt", "--time", "3"}));
    CHECK(ok({"--benchmark", "10", "--track", "t.txt"}));
    CHECK(ok({"--shots", "m.txt", "--track", "t.txt"}));
    CHECK(ok({"--shot", "a.png", "--track", "t.txt", "--pose", "1", "2", "90", "--demo", "--show-car"}));
    CHECK(ok({"--video", "a.mp4", "--track", "t.txt", "--tour"}));
    CHECK(!ok({"--track", "t.txt"}));                                       // interactive
    CHECK(!ok({"--shot", "a.png", "--track", ""}));
    CHECK(!ok({"--shot", "a.png", "--track"}));
    CHECK(!ok({"--shot", "a.png", "--track", "t.txt", "--eye", "1", "2", "3", "0", "0"}));
    CHECK(!ok({"--shot", "a.png", "--track", "t.txt", "--vfov", "40"}));
    CHECK(!ok({"--shot", "a.png", "--track", "t.txt", "--look", "1", "2"}));
    CHECK(!ok({"--shot", "a.png", "--track", "t.txt", "--camera", "chase"}));
    Options sun;
    CHECK(parse({"--sun", ".94", ".135", "-.274"}, sun) && sun.sunSet &&
          near(sun.sun, sunPreset(1)) && sun.track.empty());
    // Offline captures reach the L slot 3 light with the same vector.
    Options boulevardSun;
    CHECK(parse({"--sun", "-0.610344", "0.446198", "0.654514"}, boulevardSun) && boulevardSun.sunSet &&
          near(boulevardSun.sun, sunPreset(3), 1e-6f) && !boulevardSun.blueSky && !boulevardSun.night);
    CHECK(!ok({"--sun", "1", "0", "0"}) && !ok({"--sun", "1", "-1", "0"}));
    CHECK(!ok({"--sun", "0", "0", "0"}) && !ok({"--sun", "nan", "1", "0"}));
    CHECK(!ok({"--sun", "1", "1"}) && !ok({"--sun", "1", "x", "0"}));
    Options plain;
    CHECK(parse({}, plain) && !plain.sunSet && plain.track.empty() && !plain.lens);
    // Manifest: one shared track, per-line time and sun; never per-line track
    // or a lens that fights the track.
    Options base;
    CHECK(parse({"--shots", dir + "/film-shots.txt", "--track", "t.txt", "--show-car"}, base));
    {
      std::ofstream f(dir + "/film-shots.txt");
      f << "# film\na.png --time 0\nb.png --time 12.5 --sun -.968 .11 -.21\nc.png --time 3 --demo\n";
    }
    std::vector<Options> shots;
    std::string error;
    CHECK(capture::manifest(dir + "/film-shots.txt", base, shots, error));
    CHECK(shots.size() == 3 && shots[1].timeOffset == 12.5f && shots[1].sunSet && !shots[0].sunSet);
    CHECK(shots[0].track == "t.txt" && shots[2].track == "t.txt" && shots[2].demo && shots[0].showCar);
    for (const char *line : {"x.png --track u.txt\n", "x.png --eye 1 2 3 0 0\n", "x.png --vfov 30\n",
                             "x.png --camera chase\n", "x.png --look 1 1\n", "x.png --sun 1 0 0\n"}) {
      { std::ofstream f(dir + "/film-bad.txt"); f << line; }
      std::vector<Options> none;
      CHECK(!capture::manifest(dir + "/film-bad.txt", base, none, error) && none.empty());
    }
    // Without a track the existing per-line lenses are untouched.
    Options free;
    CHECK(parse({"--shots", dir + "/film-bad.txt"}, free));
    { std::ofstream f(dir + "/film-bad.txt"); f << "x.png --eye 1 2 3 0 0 --vfov 30 --sun 0 1 0\n"; }
    std::vector<Options> one;
    CHECK(capture::manifest(dir + "/film-bad.txt", free, one, error) && one.size() == 1 && one[0].eye &&
          one[0].sunSet && near(one[0].sun, {0, 1, 0}));
  }
  // --blue-sky: optional cloudless daylight sky, light only. Off by default,
  // independent of --haze, --night and --sun, valid in every capture mode,
  // inherited by manifest lines and never carried from one line to the next.
  {
    using capture::Options;
    using capture::parse;
    auto ok = [](std::vector<std::string> a) {
      Options o;
      return parse(a, o);
    };
    Options plain, blue, mixed, hazy, dark;
    CHECK(parse({}, plain) && !plain.blueSky);
    CHECK(parse({"--blue-sky"}, blue) && blue.blueSky && !blue.haze && !blue.night && !blue.sunSet &&
          !blue.lens && !blue.demo && blue.shot.empty() && !blue.frames);
    CHECK(parse({"--haze"}, hazy) && hazy.haze && !hazy.blueSky);
    CHECK(parse({"--night"}, dark) && dark.night && !dark.blueSky);
    CHECK(parse({"--night", "--blue-sky", "--haze", "--sun", "-.697", ".585", ".421"}, mixed) &&
          mixed.blueSky && mixed.haze && mixed.night && mixed.sunSet &&
          near(mixed.sun, unit(Vec3{-.697f, .585f, .421f})));
    CHECK(ok({"--blue-sky", "--blue-sky"}));
    CHECK(ok({"--shot", "a.png", "--blue-sky"}) && ok({"--blue-sky", "--benchmark", "30"}) &&
          ok({"--video", "a.mp4", "--seconds", "2", "--fps", "30", "--blue-sky"}) &&
          ok({"--shots", "m.txt", "--blue-sky"}) && ok({"--tour", "--blue-sky"}));
    CHECK(!ok({"--blue-sky", "1"}) && !ok({"--bluesky"}) && !ok({"--blue"}));
    {
      std::ofstream f(dir + "/blue-shots.txt");
      f << "a.png --blue-sky\nb.png\nc.png --haze --blue-sky\nd.png --night\n";
    }
    Options normal, inherited;
    CHECK(parse({"--shots", dir + "/blue-shots.txt"}, normal) && !normal.blueSky);
    CHECK(parse({"--shots", dir + "/blue-shots.txt", "--blue-sky"}, inherited) && inherited.blueSky);
    std::vector<Options> own, all;
    std::string why;
    CHECK(capture::manifest(dir + "/blue-shots.txt", normal, own, why) && own.size() == 4);
    CHECK(own.size() == 4 && own[0].blueSky && !own[1].blueSky && own[2].blueSky && own[2].haze &&
          !own[3].blueSky && own[3].night && !own[1].haze && !own[1].night);
    CHECK(capture::manifest(dir + "/blue-shots.txt", inherited, all, why) && all.size() == 4);
    CHECK(all.size() == 4 && all[0].blueSky && all[1].blueSky && all[2].blueSky && all[3].blueSky &&
          all[3].night && !all[1].haze);
    { std::ofstream f(dir + "/blue-bad.txt"); f << "x.png --blue-sky yes\n"; }
    std::vector<Options> none;
    CHECK(!capture::manifest(dir + "/blue-bad.txt", normal, none, why) && none.empty());
  }
  // --venezia and --gateway (docs/DriveStarts.md): exactly --pose x z yaw
  // --demo, one start per run, inherited by manifest lines, valid with the
  // track, the free eye and every capture mode.
  {
    using capture::Options;
    using capture::parse;
    auto ok = [](std::vector<std::string> a) {
      Options o;
      return parse(a, o);
    };
    Options v, vp, g, gp;
    CHECK(parse({"--venezia"}, v) && parse({"--pose", "-638.58", "-730.6", "180", "--demo"}, vp));
    CHECK(parse({"--gateway"}, g) && parse({"--pose", "-1264.1", "-179.92", "37", "--demo"}, gp));
    CHECK(v.pose && v.demo && v.start.p.x == vp.start.p.x && v.start.p.z == vp.start.p.z &&
          v.start.yaw == vp.start.yaw && v.start.p.y == vp.start.p.y);
    CHECK(g.pose && g.demo && g.start.p.x == gp.start.p.x && g.start.p.z == gp.start.p.z &&
          g.start.yaw == gp.start.yaw && !g.tour && !g.lens);
    CHECK(ok({"--venezia", "--shot", "a.png", "--track", "t.txt", "--show-car"}));
    CHECK(ok({"--gateway", "--video", "a.mp4", "--seconds", "30", "--fps", "30", "--track", "t.txt"}));
    CHECK(ok({"--venezia", "--benchmark", "60"}) && ok({"--gateway", "--shots", "m.txt"}));
    CHECK(ok({"--venezia", "--eye", "1", "2", "3", "0", "0", "--show-car"}));
    CHECK(!ok({"--venezia", "--gateway"}) && !ok({"--gateway", "--pose", "1", "2", "3"}));
    CHECK(!ok({"--pose", "1", "2", "3", "--venezia"}) && !ok({"--venezia", "--tour"}));
    CHECK(!ok({"--causeway", "--gateway"}) && !ok({"--venezia", "--arrival"}));
    CHECK(!ok({"--shot", "a.png", "--track", "t.txt", "--venezia", "--camera", "chase"}));
    Options base;
    CHECK(parse({"--shots", dir + "/start-shots.txt", "--track", "t.txt"}, base));
    { std::ofstream f(dir + "/start-shots.txt"); f << "a.png --venezia --time 4\nb.png\nc.png --gateway\n"; }
    std::vector<Options> shots;
    std::string why;
    CHECK(capture::manifest(dir + "/start-shots.txt", base, shots, why) && shots.size() == 3);
    CHECK(shots.size() == 3 && shots[0].demo && shots[0].start.p.x == vp.start.p.x &&
          shots[0].timeOffset == 4 && !shots[1].pose && !shots[1].demo && shots[2].demo &&
          shots[2].start.yaw == gp.start.yaw && shots[2].track == "t.txt");
    { std::ofstream f(dir + "/start-bad.txt"); f << "x.png --gateway --venezia\n"; }
    std::vector<Options> none;
    CHECK(!capture::manifest(dir + "/start-bad.txt", base, none, why) && none.empty());
  }
  if (failures) {
    std::fprintf(stderr, "%d camera track check(s) failed\n", failures);
    return 1;
  }
  return 0;
}
