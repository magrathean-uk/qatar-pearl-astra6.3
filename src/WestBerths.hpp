#pragma once
// Private to the StreetLife layer: the measured western berths of Porto Arabia on Pier A (way 1056573586) and Pier B
// (way 1056573585). Source: docs/WestBerths.md and docs/ref/WestBerths.csv (aerial survey, 37 stern-to yachts and 12
// launches); the six small craft alongside the top of Pier B are read from west-k15n.jpg. Placement rules: docs/PierAB.md.
// The table only applies while both outlines match the recorded map exactly; otherwise the generic berths stay.
// Portable C++20.
#include "Pearl.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
namespace pearl::streetlife::westberths {
constexpr int64_t kPierA = 1056573586, kPierB = 1056573585;
enum Row : int { A, BWest, BEast, BSmall, BTop, RowCount };
// Stern-to rows (A, BWest, BEast): x, z are the transom centre, heading the bow (clockwise degrees from north).
// BSmall: x, z are the north end of the hull, the boat lies along the edge. BTop: start of the hull along segment 11
// (west end), alongside the north face; no survey point. seg is 1-based (segment k runs from point k-1 to point k),
// along is metres from the start of that segment; len is the hull length in metres.
struct Berth { int row, seg; float along, x, z, heading, len; };
inline const Berth kBerths[] = {
    {BWest, 30, 5.65f, -1030.83f, 50.67f, 92.7f, 29.3f},
    {BWest, 30, 16.87f, -1032.10f, 61.86f, 92.5f, 31.8f},
    {BWest, 30, 27.37f, -1032.73f, 72.35f, 90.0f, 26.7f},
    {BWest, 31, 4.87f, -1032.73f, 82.15f, 88.7f, 31.8f},
    {BWest, 31, 14.67f, -1032.10f, 91.94f, 86.8f, 24.8f},
    {BWest, 31, 25.84f, -1034.00f, 103.13f, 84.0f, 26.8f},
    {BWest, 32, 22.84f, -1029.55f, 129.71f, 88.2f, 22.9f},
    {BWest, 33, 8.42f, -1028.92f, 140.90f, 85.3f, 25.5f},
    {BWest, 34, 4.16f, -1027.01f, 161.19f, 79.6f, 34.9f},
    {BWest, 35, 12.73f, -1018.11f, 186.37f, 75.0f, 27.0f},
    {BWest, 36, 1.03f, -1016.84f, 196.86f, 77.3f, 25.4f},
    {BWest, 36, 16.37f, -1012.40f, 211.55f, 71.7f, 33.5f},
    {A, 1, 10.79f, -1006.04f, 224.14f, 65.8f, 30.7f},
    {A, 2, 16.76f, -999.68f, 246.53f, 67.1f, 26.9f},
    {A, 3, 9.34f, -993.96f, 256.32f, 67.1f, 26.9f},
    {A, 4, 4.30f, -987.61f, 270.31f, 63.3f, 24.9f},
    {A, 4, 17.14f, -981.25f, 281.50f, 64.3f, 22.6f},
    {A, 5, 9.83f, -974.90f, 292.69f, 59.8f, 26.5f},
    {A, 6, 1.61f, -970.45f, 301.79f, 63.8f, 26.9f},
    {A, 7, 5.59f, -966.00f, 312.28f, 63.8f, 33.3f},
    {A, 8, 6.18f, -959.01f, 324.87f, 59.8f, 39.0f},
    {A, 9, 0.05f, -950.11f, 335.36f, 62.4f, 28.7f},
    {A, 10, 3.14f, -945.03f, 345.16f, 66.5f, 33.3f},
    {A, 11, 1.17f, -936.13f, 355.65f, 63.6f, 36.2f},
    {A, 11, 13.25f, -927.87f, 364.74f, 61.8f, 26.7f},
    {BEast, 28, 14.80f, -875.12f, 65.36f, -85.6f, 36.3f},
    {BEast, 28, 0.11f, -876.39f, 80.05f, -91.6f, 24.8f},
    {BEast, 27, 13.40f, -875.12f, 88.44f, -94.4f, 36.3f},
    {BEast, 26, 19.13f, -871.94f, 110.83f, -99.4f, 25.8f},
    {BEast, 26, 6.49f, -870.67f, 123.42f, -106.4f, 29.8f},
    {BEast, 25, 22.84f, -866.86f, 132.51f, -107.1f, 28.6f},
    {BEast, 25, 2.09f, -862.41f, 152.80f, -111.8f, 45.2f},
    {BEast, 24, 16.01f, -859.23f, 165.39f, -107.1f, 33.3f},
    {BEast, 23, 11.36f, -852.24f, 183.57f, -114.4f, 32.1f},
    {BEast, 22, 18.38f, -848.43f, 196.16f, -110.9f, 31.3f},
    {BEast, 22, 8.62f, -843.35f, 204.56f, -115.3f, 39.4f},
    {BEast, 21, 15.14f, -839.53f, 215.05f, -115.6f, 32.4f},
    {BSmall, 12, 5.15f, -864.95f, 58.37f, 180.0f, 14.7f},
    {BSmall, 12, 23.34f, -866.22f, 76.55f, 176.5f, 10.5f},
    {BSmall, 13, 12.76f, -864.32f, 92.64f, 169.0f, 10.0f},
    {BSmall, 14, 8.38f, -861.14f, 108.73f, 167.2f, 5.7f},
    {BSmall, 14, 23.10f, -859.87f, 123.42f, 166.4f, 10.8f},
    {BSmall, 15, 13.68f, -856.06f, 140.90f, 158.7f, 10.5f},
    {BSmall, 16, 3.98f, -851.61f, 155.59f, 160.7f, 9.6f},
    {BSmall, 16, 18.45f, -847.79f, 169.58f, 166.1f, 7.9f},
    {BSmall, 17, 3.86f, -842.71f, 180.08f, 155.6f, 9.2f},
    {BSmall, 18, 2.17f, -837.63f, 191.97f, 163.2f, 8.8f},
    {BSmall, 18, 16.99f, -832.54f, 205.96f, 150.0f, 8.9f},
    {BSmall, 19, 10.08f, -828.73f, 218.55f, 148.8f, 7.4f},
    {BTop, 11, 90.75f, NAN, NAN, 0.f, 12.5f},
    {BTop, 11, 107.75f, NAN, NAN, 0.f, 11.5f},
    {BTop, 11, 122.3f, NAN, NAN, 0.f, 10.4f},
    {BTop, 11, 136.1f, NAN, NAN, 0.f, 10.8f},
    {BTop, 11, 149.7f, NAN, NAN, 0.f, 9.6f},
    {BTop, 11, 161.5f, NAN, NAN, 0.f, 7.0f},
};
constexpr int kBerthCount = int(sizeof(kBerths) / sizeof(kBerths[0]));
inline bool sternTo(int row) { return row == A || row == BWest || row == BEast; }
// Recorded outlines (x, z pairs in metres, map order). Any edit to a way disables the table for that pier.
inline const float kOutlineB[] = {
    -1015.11f, 216.37f, -1020.9f, 197.43f, -1026.77f, 175.2f, -1030.59f, 157.18f,
    -1034.45f, 132.79f, -1038.36f, 106.46f, -1045.73f, 106.71f, -1046.99f, 77.47f,
    -1045.47f, 54.29f, -1036.98f, 55.1f, -1036.31f, 39.54f, -865.92f, 53.21f,
    -866.05f, 79.97f, -864.59f, 100.76f, -860.67f, 127.98f, -854.09f, 152.24f,
    -845.56f, 177.09f, -839.86f, 190.62f, -831.52f, 208.42f, -823.12f, 221.99f,
    -828.13f, 225.84f, -837.06f, 211.13f, -845.56f, 193.03f, -851.52f, 179.67f,
    -860.19f, 154.39f, -866.48f, 129.36f, -870.57f, 101.54f, -872.19f, 80.14f,
    -872.3f, 60.22f, -1031.67f, 45.0f, -1032.46f, 77.27f, -1032.08f, 107.01f,
    -1029.46f, 132.46f, -1025.5f, 156.63f, -1021.88f, 174.2f, -1016.07f, 195.59f,
    -1010.97f, 214.47f,
};
inline const float kOutlineA[] = {
    -1010.97f, 214.47f, -1004.96f, 230.51f, -997.18f, 247.52f, -988.72f, 266.07f,
    -979.89f, 284.22f, -970.75f, 300.08f, -966.94f, 306.32f, -959.85f, 318.11f,
    -949.37f, 334.85f, -945.26f, 341.6f, -937.01f, 354.82f, -928.01f, 369.35f,
    -915.84f, 389.13f, -903.48f, 409.37f, -908.79f, 410.25f, -953.39f, 338.43f,
    -959.31f, 342.44f, -970.94f, 323.85f, -981.37f, 306.85f, -975.09f, 302.58f,
    -984.25f, 286.74f, -993.51f, 268.8f, -1002.44f, 250.12f, -1009.51f, 232.78f,
    -1015.11f, 216.37f,
};
inline bool matches(const Way& w) {
  const float* ref = w.id == kPierB ? kOutlineB : w.id == kPierA ? kOutlineA : nullptr;
  const size_t n = w.id == kPierB ? sizeof(kOutlineB) / sizeof(float) / 2 : sizeof(kOutlineA) / sizeof(float) / 2;
  if (!ref || w.pts.size() != n || w.get("man_made") != "pier" || w.get("floating") != "yes") return false;
  for (size_t i = 0; i < n; i++)
    if (std::fabs(w.pts[i].x - ref[2 * i]) > 0.02f || std::fabs(w.pts[i].z - ref[2 * i + 1]) > 0.02f) return false;
  return true;
}
// Continuous arc-length sampling of a way's surface edge, so a hull spanning several short mapped segments follows
// the chord of the real edge instead of one local segment.
struct Edge {
  std::vector<Vec3> p; std::vector<float> cum;
  explicit Edge(const std::vector<Vec3>& pts) : p(pts) {
    for (auto& q : p) q.y = 0;
    cum.assign(p.size(), 0.f);
    for (size_t i = 1; i < p.size(); i++) cum[i] = cum[i - 1] + std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z);
  }
  float length() const { return cum.empty() ? 0.f : cum.back(); }
  float s(int seg, float along) const { return cum[size_t(std::clamp(seg, 1, int(p.size()) - 1) - 1)] + along; }
  Vec3 at(float s) const {
    s = std::clamp(s, 0.f, length());
    size_t i = size_t(std::upper_bound(cum.begin(), cum.end(), s) - cum.begin());
    i = std::clamp<size_t>(i, 1, p.size() - 1);
    float l = cum[i] - cum[i - 1], t = l > 1e-6f ? (s - cum[i - 1]) / l : 0.f;
    return p[i - 1] + (p[i] - p[i - 1]) * t;
  }
  Vec3 dir(float s, float span) const { return unit(at(s + span) - at(s - span)); }  // chord direction over +-span
};
inline float wrapPi(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
}  // namespace pearl::streetlife::westberths
