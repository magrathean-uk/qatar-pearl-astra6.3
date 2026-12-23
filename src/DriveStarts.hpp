#pragma once
// Five measured hands-free starts (docs/DriveStarts.md): the single source of
// their keys, flags and points. CaptureOptions.hpp turns a start into exactly
// the Options of "--pose x z yaw --demo"; AppCommands.hpp gives them their letters.
#include <string_view>

namespace pearl::drivestarts {
struct Start {
  int id;              // 1-based; 0 in Options::driveStart means none
  const char *flag;    // command line and --shots manifest lines
  const char *name;
  unsigned short key;  // macOS virtual key code (ANSI layout)
  // The literal --pose words: x metres, z metres, yaw degrees. Parsed by the
  // same code as --pose, so the two routes give bit-identical poses.
  const char *x, *z, *yaw;
};
// V: Corso Venezia southbound, over the canal under the Nobili link and right
// at the gold disc.
inline constexpr Start venezia{1, "--venezia", "Venezia", 9, "-638.58", "-730.6", "180"};
// G: from the Porto garden east along the slip over the merge.
inline constexpr Start gateway{2, "--gateway", "Gateway", 5, "-1264.1", "-179.92", "37"};
// E: east past the coral corner, the paired speed signs and the gardens into
// the Viva Bahriya circle.
inline constexpr Start eastbound{3, "--eastbound", "Eastbound", 14, "39.25", "-163.41", "108"};
// F: Street 100 east along the long park and the Floresta sign into its circle.
inline constexpr Start floresta{4, "--floresta", "Floresta", 3, "795.37", "-200.93", "100.2"};
// K: kiosks at the Al Safliya entrance as in the calibrated Q_12720 photograph, ahead
// through the Abraj towers (0 starts past the booths, 2 is the parallel underpass).
inline constexpr Start safliya{5, "--safliya", "Kiosks", 40, "-2253.0791", "-348.2090", "99.549"};
inline constexpr Start all[]{venezia, gateway, eastbound, floresta, safliya};

inline const Start *byFlag(std::string_view flag) {
  for (const auto &s : all)
    if (flag == s.flag)
      return &s;
  return nullptr;
}
inline const Start *byKey(unsigned key) {
  for (const auto &s : all)
    if (key == s.key)
      return &s;
  return nullptr;
}
} // namespace pearl::drivestarts
