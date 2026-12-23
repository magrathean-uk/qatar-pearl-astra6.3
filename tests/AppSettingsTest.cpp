// Remembered settings and the size of the live picture (src/AppSettings.hpp),
// without Cocoa.
#include "AppSettings.hpp"
#include <cstdio>
#include <cstring>
using namespace pearl;
using namespace pearl::appsettings;
static int failures;
static void check(bool ok, const char *label) {
  if (!ok) {
    std::fprintf(stderr, "FAIL %s\n", label);
    ++failures;
  }
}
static capture::Options launch(const std::vector<std::string> &args) {
  capture::Options o;
  check(capture::parse(args, o), "launch options parse");
  return o;
}

static void values() {
  const Settings plain;
  const capture::Options o;
  check(plain.camera == o.camera && plain.rate == o.liveFps && float(plain.angle) == o.vfov && !plain.light &&
            !plain.night && !plain.haze && !plain.blueSky && !plain.muted,
        "the defaults are those of a launch without stored values");
  for (const auto &f : fields) {
    check(allowed(f, plain.*f.value) && !allowed(f, -1) && !allowed(f, 9999), "only offered values count");
    for (const auto &g : fields)
      check(&f == &g || (f.value != g.value && std::strcmp(f.name, g.name)), "each value has its own name");
  }
}

static void options() {
  Settings kept;
  kept.camera = 1;
  kept.light = 2;
  kept.haze = 1;
  kept.muted = 1;
  kept.rate = 30;
  kept.angle = 60;
  kept.height = 0;

  capture::Options o = launch({});
  Settings s = apply(kept, o);
  check(!o.sizeGiven && o.camera == 1 && o.vfov == 60 && o.haze && !o.night && !o.blueSky && o.liveFps == 30,
        "a plain launch takes the stored values");
  check(s.light == 2 && s.muted && !s.height, "and hands on what has no option");

  o = launch({"--60fps", "--size", "1280", "720"});
  apply(kept, o);
  check(o.liveFps == 60 && o.sizeGiven && o.camera == 1, "--60fps and --size win although they name the defaults");

  for (const auto &light : {std::vector<std::string>{"--night"}, {"--haze"}, {"--blue-sky"}, {"--sun", "0", "1", "1"}}) {
    o = launch(light);
    const capture::Options asked = o;
    s = apply(kept, o);
    check(!s.light && o.night == asked.night && o.haze == asked.haze && o.blueSky == asked.blueSky &&
              s.night == int(o.night) && s.haze == int(o.haze) && s.blueSky == int(o.blueSky),
          "an option about the light describes all of it");
  }
  for (const auto &view : {std::vector<std::string>{"--camera", "cockpit"}, {"--vfov", "40"},
                           {"--eye", "1", "2", "3", "4", "5"}, {"--look", "10", "0"}}) {
    o = launch(view);
    const capture::Options asked = o;
    s = apply(kept, o);
    check(o.camera == asked.camera && o.vfov == asked.vfov && s.camera == o.camera && o.haze,
          "an option about the view describes all of it");
  }
}

static void size() {
  auto is = [](Pixels p, int w, int h) { return p.width == w && p.height == h; };
  check(is(drawn(2560, 1440, 1440), 2560, 1440), "the standard window at 2x keeps its size");
  check(is(drawn(1280, 720, 1440), 1280, 720), "a small window is never enlarged");
  check(is(drawn(3840, 2160, 1440), 2560, 1440) && is(drawn(5120, 2880, 1440), 2560, 1440), "4K and 5K are capped");
  check(is(drawn(3840, 2160, 1080), 1920, 1080), "the lower choice");
  check(is(drawn(5120, 2880, 0), 5120, 2880), "full resolution");
  for (double width : {3456., 5120., 6016.})
    for (double height : {900., 2234., 3384.}) {
      const Pixels p = drawn(width, height, 1440);
      check(double(p.width) * p.height <= 2560. * 1440 && std::fabs(p.width / width - p.height / height) < .002,
            "any shape stays under the limit and keeps its proportions");
    }
  check(is(drawn(0, 0, 1440), 1, 1), "an empty view still has a size");
}

int main() {
  values();
  options();
  size();
  std::printf("App settings failures %d\n", failures);
  return failures ? 1 : 0;
}
