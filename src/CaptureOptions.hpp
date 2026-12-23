#pragma once
#include "CameraTrack.hpp"
#include "DriveStarts.hpp"
#include "Pearl.hpp"
#include "Tour.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace pearl::capture {
constexpr float pi = 3.14159265358979323846f;
// True if two output names lead to one file, also before it exists: same folder and same name. Mac volumes usually ignore
// case, so the name does too.
inline bool sameOutput(const std::string &a, const std::string &b) {
  if (a.empty() || b.empty())
    return false;
  const auto split = [](const std::string &name) {
    const auto slash = name.rfind('/');
    return slash == std::string::npos
               ? std::pair<std::string, std::string>{".", name}
               : std::pair{name.substr(0, slash + 1), name.substr(slash + 1)};
  };
  const auto x = split(a), y = split(b);
  std::error_code failed;
  if (!std::filesystem::equivalent(x.first, y.first, failed) || failed)
    return false;
  const auto lower = [](unsigned char c) { return c >= 'A' && c <= 'Z' ? c + 32 : int(c); };
  return std::equal(x.second.begin(), x.second.end(), y.second.begin(), y.second.end(),
                    [&](char p, char q) { return lower(p) == lower(q); });
}
struct Options {
  int width = 1280, height = 720, frames = 0, fps = 30, seconds = 10,
      liveFps = 60, camera = 0;
  bool demo = false, tour = false, pose = false, eye = false, showCar = false;
  // lens: --eye, --look, --vfov or --camera given (these conflict with --track).
  bool lens = false, sunSet = false;
  Vec3 sun{}; // normalised direction towards the sun when sunSet
  Pose start;
  Camera freeCamera;
  float timeOffset = 0, lookYaw = 0, lookPitch = 0, vfov = 50;
  std::string shot, shots, video, audio, track;
  bool causeway = false, arrival = false;
  // --haze: optional marine haze lighting (Frame.haze, docs/Haze.md); a
  // manifest line inherits it from the command line or sets it for itself.
  bool haze = false;
  bool night = false;
  // --blue-sky: optional cloudless daylight sky (Frame.blueSky,
  // docs/BlueSky.md), inherited by manifest lines like --haze.
  bool blueSky = false;
  // --venezia, --gateway or --eastbound (src/DriveStarts.hpp): the id of the measured start
  // that set pose and demo, 0 for none. Only used to reject conflicts.
  int driveStart = 0;
  // --size and --30fps or --60fps given: they win over the remembered window and rate.
  bool sizeGiven = false, rateGiven = false;

  // Called on a key press as well as on each physics tick, so a short
  // brake or reverse tap releases guidance before the next step.
  bool takeOver(const Controls &manual) {
    if (!demo || !pearl::tour::takeover(manual))
      return false;
    demo = tour = causeway = arrival = false;
    return true;
  }
};
inline bool number(const std::string &s, float &v) {
  char *end = nullptr;
  v = std::strtof(s.c_str(), &end);
  return !s.empty() && end && *end == '\0' && std::isfinite(v);
}
inline bool integer(const std::string &s, int &v) {
  char *end = nullptr;
  long n = std::strtol(s.c_str(), &end, 10);
  if (s.empty() || !end || *end || n <= 0 || n > 16384)
    return false;
  v = int(n);
  return true;
}
// Stills replace an existing file, so only a PNG name is accepted. A manifest
// or any other file named by mistake is left alone.
inline bool pngName(const std::string &s) {
  if (s.size() < 4)
    return false;
  std::string end = s.substr(s.size() - 4);
  for (char &c : end)
    if (c >= 'A' && c <= 'Z')
      c += 'a' - 'A';
  return end == ".png";
}
// The --pose words: x and z in metres, yaw in degrees.
inline bool posePoint(const std::string &x, const std::string &z,
                      const std::string &yaw, Pose &start) {
  if (!number(x, start.p.x) || !number(z, start.p.z) || !number(yaw, start.yaw))
    return false;
  start.yaw *= pi / 180;
  return true;
}
// The pose a measured start shares with "--pose x z yaw".
inline Pose startPose(const drivestarts::Start &s) {
  Pose p;
  posePoint(s.x, s.z, s.yaw, p);
  return p;
}
inline bool parse(const std::vector<std::string> &args, Options &o,
                  bool line = false) {
  for (size_t i = 0; i < args.size(); ++i) {
    const auto &a = args[i];
    if (a == "--demo")
      o.demo = true;
    else if (a == "--tour" && !line) {
      o.tour = true;
      o.demo = true;
    } else if (a == "--causeway" && !line) {
      o.causeway = true;
      o.demo = true;
    } else if (a == "--arrival" && !line) {
      o.arrival = true;
      o.demo = true;
    } else if (a == "--pose" && i + 3 < args.size()) {
      // A measured start owns its pose, also when inherited by a manifest line.
      if (o.driveStart)
        return false;
      o.pose = true;
      if (!posePoint(args[i + 1], args[i + 2], args[i + 3], o.start))
        return false;
      i += 3;
    } else if (const auto *s = drivestarts::byFlag(a)) {
      // Exactly "--pose x z yaw --demo"; repeating the same start is harmless.
      if (o.pose && o.driveStart != s->id)
        return false;
      o.start = startPose(*s);
      o.pose = o.demo = true;
      o.driveStart = s->id;
    } else if (a == "--eye" && i + 5 < args.size()) {
      o.eye = o.lens = true;
      auto &c = o.freeCamera;
      if (!number(args[++i], c.p.x) || !number(args[++i], c.p.y) ||
          !number(args[++i], c.p.z) || !number(args[++i], c.yaw) ||
          !number(args[++i], c.pitch))
        return false;
      c.yaw *= pi / 180;
      c.pitch *= pi / 180;
    } else if (a == "--show-car")
      o.showCar = true;
    else if (a == "--haze")
      o.haze = true;
    else if (a == "--night")
      o.night = true;
    else if (a == "--blue-sky")
      o.blueSky = true;
    else if (a == "--look" && i + 2 < args.size()) {
      o.lens = true;
      if (!number(args[++i], o.lookYaw) || !number(args[++i], o.lookPitch))
        return false;
      o.lookYaw *= pi / 180;
      o.lookPitch *= pi / 180;
    } else if (a == "--vfov" && i + 1 < args.size()) {
      o.lens = true;
      if (!number(args[++i], o.vfov) || o.vfov < 15 || o.vfov > 100)
        return false;
    } else if (a == "--camera" && i + 1 < args.size()) {
      o.lens = true;
      const auto &c = args[++i];
      if (c == "cockpit")
        o.camera = 0;
      else if (c == "chase")
        o.camera = 1;
      else if (c == "bonnet")
        o.camera = 2;
      else
        return false;
    } else if (a == "--time" && i + 1 < args.size()) {
      if (!number(args[++i], o.timeOffset) || o.timeOffset < 0 ||
          o.timeOffset > 600)
        return false;
    } else if (a == "--sun" && i + 3 < args.size()) {
      Vec3 s;
      if (!number(args[++i], s.x) || !number(args[++i], s.y) ||
          !number(args[++i], s.z) || !film::sunDirection(s, o.sun))
        return false;
      o.sunSet = true;
    } else if (!line && a == "--track" && i + 1 < args.size()) {
      o.track = args[++i];
      if (o.track.empty())
        return false;
    } else if (!line && a == "--size" && i + 2 < args.size()) {
      if (!integer(args[++i], o.width) || !integer(args[++i], o.height))
        return false;
      o.sizeGiven = true;
    } else if (!line && a == "--benchmark" && i + 1 < args.size()) {
      if (!integer(args[++i], o.frames))
        return false;
    } else if (!line && a == "--seconds" && i + 1 < args.size()) {
      if (!integer(args[++i], o.seconds) || o.seconds > 600)
        return false;
    } else if (!line && a == "--fps" && i + 1 < args.size()) {
      if (!integer(args[++i], o.fps) || o.fps > 120)
        return false;
    } else if (!line && (a == "--30fps" || a == "--60fps")) {
      o.liveFps = a == "--30fps" ? 30 : 60;
      o.rateGiven = true;
    } else if (!line && a == "--shot" && i + 1 < args.size()) {
      o.shot = args[++i];
      if (!pngName(o.shot))
        return false;
    } else if (!line && a == "--shots" && i + 1 < args.size()) {
      o.shots = args[++i];
      if (o.shots.empty())
        return false;
    } else if (!line && a == "--video" && i + 1 < args.size()) {
      o.video = args[++i];
      if (o.video.empty())
        return false;
    } else if (!line && a == "--audio" && i + 1 < args.size()) {
      o.audio = args[++i];
      if (o.audio.empty())
        return false;
    } else
      return false;
  }
  // Both destination drives own their start, also on inherited manifest lines.
  if ((o.causeway || o.arrival) && (o.tour || o.pose || (o.arrival && o.causeway)))
    return false;
  if (o.driveStart && o.tour)
    return false;
  if (!line && ((!o.audio.empty() && o.video.empty()) ||
                (!o.shots.empty() && (!o.shot.empty() || !o.video.empty() ||
                                      !o.audio.empty() || o.frames))))
    return false;
  // A track drives an offline capture only and owns the lens entirely.
  if (!line && !o.track.empty() &&
      (o.lens || (o.shot.empty() && o.shots.empty() && o.video.empty() &&
                  !o.frames)))
    return false;
  return true;
}
inline bool manifest(const std::string &path, const Options &base,
                     std::vector<Options> &shots, std::string &error) {
  std::ifstream in(path);
  if (!in) {
    error = "cannot open manifest: " + path;
    return false;
  }
  std::vector<Options> pending;
  std::string line;
  unsigned lineNo = 0;
  while (std::getline(in, line)) {
    ++lineNo;
    auto hash = line.find('#');
    if (hash != std::string::npos)
      line.resize(hash);
    std::istringstream s(line);
    std::vector<std::string> tokens;
    std::string word;
    while (s >> word)
      tokens.push_back(word);
    if (tokens.empty())
      continue;
    Options o = base;
    o.shots.clear();
    o.shot = tokens[0];
    if (o.shot.empty() || o.shot[0] == '-' ||
        !parse({tokens.begin() + 1, tokens.end()}, o, true) ||
        (!o.track.empty() && o.lens)) {
      error = "invalid manifest line " + std::to_string(lineNo);
      return false;
    }
    if (!pngName(o.shot)) {
      error = "invalid manifest line " + std::to_string(lineNo) +
              ": the output name must end in .png";
      return false;
    }
    pending.push_back(o);
  }
  if (in.bad() || pending.empty()) {
    error = "manifest is empty or unreadable: " + path;
    return false;
  }
  shots = std::move(pending);
  return true;
}
} // namespace pearl::capture
