#include "CaptureOptions.hpp"
#include <cassert>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>
using namespace pearl;
using namespace pearl::capture;
int main(int argc, char **argv) {
  assert(argc == 2);
  Options o;
  assert(parse(
      {"--size", "640", "360", "--shots", argv[1], "--vfov", "73", "--tour"},
      o));
  assert(o.demo && o.tour && o.width == 640 && o.height == 360 && o.vfov == 73);
  Options bad;
  assert(!parse({"--vfov", "14.99"}, bad));
  assert(!parse({"--vfov", "100.1"}, bad));
  assert(!parse({"--vfov", "nan"}, bad));
  assert(!parse({"--shots", "x", "--video", "v"}, bad));
  assert(!parse({"--audio", "a"}, bad));
  Options empty;
  assert(!parse({"--shot", ""}, empty));
  Options defaults;
  assert(parse({}, defaults) && defaults.vfov == 50 && !defaults.showCar);
  Options car;
  assert(parse({"--eye", "1", "2", "3", "45", "-10", "--pose", "4", "5", "90",
                "--show-car"},
               car) &&
         car.eye && car.pose && car.showCar && !car.demo);
  Options haze;
  assert(parse({}, haze) && !haze.haze);
  assert(parse({"--haze", "--sun", "1", "1", "0"}, haze) && haze.haze && haze.sunSet);
  Options night;
  assert(parse({}, night) && !night.night);
  assert(parse({"--night", "--haze", "--arrival"}, night) && night.night && night.haze);
  Options edge;
  assert(parse({"--vfov", "15"}, edge));
  assert(parse({"--vfov", "100"}, edge));
  {
    std::ofstream f(argv[1]);
    f << "# comment\nfirst.png --pose 1 2 90 --time 1 --camera chase\n"
         "second.png --eye 1 2 3 45 -10 --look 5 2 --vfov 20 --show-car\n";
  }
  std::vector<Options> shots;
  std::string error;
  assert(manifest(argv[1], o, shots, error));
  assert(shots.size() == 2);
  assert(shots[0].width == 640 && shots[0].height == 360 &&
         shots[0].vfov == 73 && shots[0].tour);
  assert(shots[0].pose && std::abs(shots[0].start.yaw - pi / 2) < .00001f &&
         shots[0].timeOffset == 1 && shots[0].camera == 1);
  assert(!shots[0].showCar && shots[1].showCar);
  assert(shots[1].eye && shots[1].vfov == 20 &&
         std::abs(shots[1].lookYaw - pi / 36) < .00001f);
  {
    std::ofstream f(argv[1]);
    f << "clear.png --pose 1 2 90\nopale.png --pose 1 2 90 --haze\n";
  }
  assert(manifest(argv[1], o, shots, error) && shots.size() == 2 &&
         !shots[0].haze && shots[1].haze);
  {
    std::ofstream f(argv[1]);
    f << "dusk.png --pose 1 2 90 --haze\nlate.png --pose 1 2 90 --night\ndawn.png --pose 1 2 90\n";
  }
  assert(manifest(argv[1], o, shots, error) && shots.size() == 3);
  assert(!shots[0].night && shots[0].haze && shots[1].night && !shots[1].haze &&
         !shots[2].night && !shots[2].haze);
  Options dark = o;
  dark.night = true;
  assert(manifest(argv[1], dark, shots, error) && shots[0].night && shots[1].night && shots[2].night);
  Options hazy = o;
  hazy.haze = true;
  assert(manifest(argv[1], hazy, shots, error) && shots[0].haze && shots[1].haze);
  {
    std::ofstream f(argv[1]);
    f << "first.png\nsecond.png --show-car\n";
  }
  assert(manifest(argv[1], o, shots, error) && shots.size() == 2);
  {
    std::ofstream f(argv[1]);
    f << "one.png --size 1 2\n";
  }
  assert(!manifest(argv[1], o, shots, error));
  assert(shots.size() ==
         2); // Parsing fails before replacing the caller's shots.
  // Stills overwrite, so a manifest or video name must never pass as an output.
  Options still;
  assert(parse({"--shot", "a.png"}, still) && parse({"--shot", "dir/A.PNG"}, still));
  for (const char *name : {"shots.txt", "a.png.txt", "png", "a.mp4"})
    assert(!parse({"--shot", name}, still));
  {
    std::ofstream f(argv[1]);
    f << "first.PNG\n" << argv[1] << " --demo\n";
  }
  assert(!manifest(argv[1], o, shots, error) && shots.size() == 2 &&
         error.find("invalid manifest line 2") == 0);
  // Two names for one output, before either file exists. The folder decides, not the spelling.
  assert(sameOutput("out.mp4", "./out.mp4") && sameOutput("out.mp4", "OUT.mp4"));
  assert(!sameOutput("out.mp4", "out.wav") && !sameOutput("out.mp4", "") && !sameOutput("", ""));
  assert(!sameOutput("out.mp4", "../out.mp4") && !sameOutput("no-such-folder/a", "a"));
}
