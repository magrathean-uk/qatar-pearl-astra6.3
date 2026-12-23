// Street and district names (src/AppPlaces.hpp): the rules on a small map, then
// the starts on the shipped one.
#include "AppPlaces.hpp"
#include "DriveStarts.hpp"
#include "Map.hpp"
#include <cstdio>
#include <cstdlib>
using namespace pearl;
using namespace pearl::appplaces;
static int failures;
static void check(bool ok, const char *label) {
  if (!ok) {
    std::fprintf(stderr, "FAIL %s\n", label);
    ++failures;
  }
}
static constexpr float kDegree = 3.14159265358979323846f / 180;

static Way road(std::vector<Vec3> pts, const char *english, const char *name) {
  Way w;
  w.pts = std::move(pts);
  w.tags["pearl"] = "road";
  if (*english)
    w.tags["name:en"] = english;
  if (*name)
    w.tags["name"] = name;
  return w;
}
static Way place(Vec3 p, const char *type, const char *name) {
  Way w;
  w.pts = {p};
  w.tags = {{"pearl", "place"}, {"place", type}, {"name", name}};
  return w;
}

static void rules() {
  MapData map;
  map.ways = {road({{0, 0, 500}, {0, 0, -500}}, "North Road", "\xD8\xB4"),
              road({{-500, 0, 0}, {500, 0, 0}}, "", "Cross Road"),
              road({{20, 0, 500}, {20, 0, 100}}, "", "\xD8\xB4\xD8\xA7"),
              road({{22, 0, 500}, {22, 0, 100}}, "", ""),
              place({100, 0, 100}, "quarter", "East"),
              place({120, 0, 100}, "quarter", "East again"),
              place({0, 0, 90}, "A street, Doha", "Shop"),
              place({-600, 0, 0}, "suburb", "West")};
  Index index;
  check(title(index.at({}, 0)) == "The Pearl Qatar", "an empty index falls back to the game's name");
  index.build(map);
  check(index.at({2, 0, 300}, 0).street == "North Road", "the English name of the nearest road");
  check(index.at({21, 0, 300}, 0).street == "North Road", "roads without a readable name are passed over");
  check(index.at({2, 0, 1}, 0).street == "North Road" && index.at({2, 0, 1}, 180 * kDegree).street == "North Road" &&
            index.at({2, 0, 1}, 90 * kDegree).street == "Cross Road",
        "a junction keeps the street the car drives on");
  check(index.at({59, 0, 300}, 0).street == "North Road" && index.at({61, 0, 300}, 0).street.empty(),
        "a road far away gives no name");
  check(index.at({-59, 0, -300}, 0).street == "North Road", "the grid holds west and north of the origin");
  check(index.at({110, 0, 100}, 0).district == "East", "of two names for one place the first stays");
  check(index.at({0, 0, 90}, 0).district == "East", "a shop is no district");
  check(index.at({-400, 0, 0}, 0).district == "West" && index.at({5000, 0, 0}, 0).district.empty(), "nearest district");
  index.build(map);
  check(index.at({110, 0, 100}, 0).district == "East", "building again starts afresh");

  check(title({"Street 201", "Qanat Quartier"}) == "Street 201, Qanat Quartier", "street and district");
  check(title({"Street 201", ""}) == "Street 201" && title({"", "East"}) == "East" && title({"East", "East"}) == "East",
        "one name alone");
  check(pictureName({"Street 201", "East"}, "2026-12-23 14.05.09", 1) == "Street 201 2026-12-23 14.05.09.png" &&
            pictureName({"Street 201", "East"}, "2026-12-23 14.05.09", 3) == "Street 201 2026-12-23 14.05.09 3.png",
        "picture names, also for a name that is taken");
  check(pictureName({}, "x", 1) == "The Pearl Qatar x.png" && pictureName({"A/B: C", ""}, "x", 1) == "A-B- C x.png",
        "no folder separators in a picture name");
}

static void shipped(const char *path) {
  Index index;
  index.build(loadMap(path));
  struct {
    float x, z, degrees;
    const char *title;
  } const starts[] = {
      {-386.56f, -753.32f, 13.31f, "Street 201, Qanat Quartier"},
      {-2316.39f, -381.94f, 94.57f, "Pearl Boulevard, Abraj Quartier"},
      {-1010.15f, -323.66f, 229.10f, "Hayr Al Khirregana, Porto Arabia"},
      {108.12f, 130.61f, 207.00f, "Andalucia Way, Medina Centrale"},
      {755.87f, -103.55f, 76.89f, "Viva Bahriya Drive, Viva Bahriya"},
      {-658.12f, -804.43f, 334.21f, "Corso Venezia, Qanat Quartier"},
      {-284.11f, -631.53f, 77.48f, "Street 202, Marsa Malaz"},
      {1645.92f, 1004.67f, 137.87f, "Fasht Al Heraif"},
      {-2110.00f, -310.00f, 106.00f, "Al Safliya Street, Abraj Quartier"},
      {968.23f, -235.50f, -67.41f, "Street 182, Viva Bahriya"},
  };
  for (const auto &s : starts) {
    const std::string got = title(index.at({s.x, 0, s.z}, s.degrees * kDegree));
    if (got != s.title)
      std::fprintf(stderr, "%.2f %.2f: \"%s\", expected \"%s\"\n", s.x, s.z, got.c_str(), s.title);
    check(got == s.title, "a known place on the shipped map");
  }
  for (const auto &s : drivestarts::all)
    check(!index.at({std::strtof(s.x, nullptr), 0, std::strtof(s.z, nullptr)}, std::strtof(s.yaw, nullptr) * kDegree)
               .street.empty(),
          "every measured drive starts on a named street");
}

int main(int argc, char **argv) {
  if (argc != 2)
    return 2;
  rules();
  shipped(argv[1]);
  std::printf("App places failures %d\n", failures);
  return failures ? 1 : 0;
}
