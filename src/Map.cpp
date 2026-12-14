// Reader for assets/pearl.map. Format spec in docs/map.md.
#include "Map.hpp"
#include "RegisDrive.hpp"
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
namespace pearl {
namespace {
constexpr double kPi = 3.14159265358979323846;
[[noreturn]] void fail(size_t line, const std::string& why) {
  throw std::runtime_error("pearl.map line " + std::to_string(line) + ": " + why);
}
struct Cursor {
  std::string_view s; size_t pos = 0, line = 0;
  bool next(std::string_view& out) {
    if (pos >= s.size()) return false;
    size_t e = s.find('\n', pos);
    if (e == std::string_view::npos) e = s.size();
    out = s.substr(pos, e - pos);
    if (!out.empty() && out.back() == '\r') out.remove_suffix(1);
    pos = e + 1; ++line; return true;
  }
  std::string_view need(const char* what) {
    std::string_view l;
    if (!next(l)) fail(line, std::string("unexpected end of file, expected ") + what);
    return l;
  }
};
std::vector<std::string_view> split(std::string_view l, char sep) {
  std::vector<std::string_view> f; size_t b = 0;
  for (size_t i = 0; i <= l.size(); ++i)
    if (i == l.size() || l[i] == sep) { if (i > b || sep == '\t') f.push_back(l.substr(b, i - b)); b = i + 1; }
  return f;
}
long long toInt(std::string_view t, size_t line) {
  std::string s(t); char* e = nullptr; errno = 0;
  long long v = std::strtoll(s.c_str(), &e, 10);
  if (s.empty() || *e || errno) fail(line, "bad integer '" + s + "'");
  return v;
}
std::string unescape(std::string_view t, size_t line) {
  std::string o; o.reserve(t.size());
  for (size_t i = 0; i < t.size(); ++i) {
    if (t[i] != '\\') { o += t[i]; continue; }
    if (++i >= t.size()) fail(line, "dangling escape");
    switch (t[i]) { case '\\': o += '\\'; break; case 't': o += '\t'; break; case 'n': o += '\n'; break;
      default: fail(line, "bad escape"); }
  }
  return o;
}
}  // namespace

double mapMetresPerDegLat() { double p = kMapOriginLat * kPi / 180; return 111132.92 - 559.82 * std::cos(2 * p) + 1.175 * std::cos(4 * p); }
double mapMetresPerDegLon() { double p = kMapOriginLat * kPi / 180; return 111412.84 * std::cos(p) - 93.5 * std::cos(3 * p); }
Vec3 lonLatToWorld(double lon, double lat) {
  return {float((lon - kMapOriginLon) * mapMetresPerDegLon()), 0.f, float(-(lat - kMapOriginLat) * mapMetresPerDegLat())};
}
void worldToLonLat(Vec3 p, double& lon, double& lat) {
  lon = kMapOriginLon + p.x / mapMetresPerDegLon();
  lat = kMapOriginLat - p.z / mapMetresPerDegLat();
}

MapData parseMap(std::string_view text) {
  Cursor c{text};
  std::string_view l = c.need("header");
  if (l.size() >= 3 && (unsigned char)l[0] == 0xEF) l.remove_prefix(3);  // BOM
  if (l.substr(0, 9) != "PEARLMAP ") fail(c.line, "missing PEARLMAP header");
  if (toInt(l.substr(9), c.line) != 1) fail(c.line, "unsupported version");
  MapData m; long long expected = -1; bool ended = false;
  while (c.next(l)) {
    if (l.empty() || l[0] == '#') continue;
    auto f = split(l, ' ');
    if (f.empty()) continue;
    if (f[0] == "origin") {
      if (f.size() != 3) fail(c.line, "bad origin");
      if (std::fabs(std::strtod(std::string(f[1]).c_str(), nullptr) - kMapOriginLon) > 1e-6 ||
          std::fabs(std::strtod(std::string(f[2]).c_str(), nullptr) - kMapOriginLat) > 1e-6)
        fail(c.line, "origin differs from contract");
    } else if (f[0] == "count") {
      if (f.size() != 2) fail(c.line, "bad count");
      expected = toInt(f[1], c.line);
      if (expected < 0) fail(c.line, "negative count");
      m.ways.reserve(size_t(expected));
    } else if (f[0] == "END") { ended = true; break; }
    else if (f[0] == "W") {
      if (f.size() != 5) fail(c.line, "way header needs W id closed npts ntags");
      Way w; w.id = toInt(f[1], c.line);
      long long cl = toInt(f[2], c.line), np = toInt(f[3], c.line), nt = toInt(f[4], c.line);
      if ((cl != 0 && cl != 1) || np < 1 || nt < 0 || np > 10000000 || nt > 10000) fail(c.line, "bad way header");
      w.closed = cl == 1;
      std::string_view pl = c.need("points");
      if (pl.size() < 2 || pl[0] != 'P' || pl[1] != ' ') fail(c.line, "expected P line");
      std::string buf(pl.substr(2));
      const char* s = buf.c_str(); w.pts.reserve(size_t(np));
      for (long long i = 0; i < np; ++i) {
        char* e = nullptr; double x = std::strtod(s, &e);
        if (e == s) fail(c.line, "short point list");
        s = e;
        double z = std::strtod(s, &e);
        if (e == s) fail(c.line, "short point list");
        s = e;
        if (!std::isfinite(x) || !std::isfinite(z) || std::fabs(x) > 1e6 || std::fabs(z) > 1e6) fail(c.line, "non-finite point");
        w.pts.push_back({float(x), 0.f, float(z)});
      }
      while (*s == ' ') ++s;
      if (*s) fail(c.line, "extra data after points");
      if (w.closed && w.pts.size() < 3) fail(c.line, "ring with fewer than 3 points");
      for (long long i = 0; i < nt; ++i) {
        std::string_view tl = c.need("tag");
        size_t tab = tl.find('\t');
        if (tab == std::string_view::npos || tab == 0) fail(c.line, "tag line needs key<TAB>value");
        w.tags[unescape(tl.substr(0, tab), c.line)] = unescape(tl.substr(tab + 1), c.line);
      }
      m.ways.push_back(std::move(w));
    } else fail(c.line, "unknown record '" + std::string(f[0]) + "'");
  }
  if (!ended) fail(c.line, "missing END (truncated file?)");
  if (expected >= 0 && size_t(expected) != m.ways.size())
    fail(c.line, "count " + std::to_string(expected) + " but read " + std::to_string(m.ways.size()));
  return m;
}

MapData loadMap(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) throw std::runtime_error("pearl.map: cannot open " + path);
  std::ostringstream ss; ss << in.rdbuf();
  if (in.bad()) throw std::runtime_error("pearl.map: read error " + path);
  MapData map=parseMap(ss.str());
  // The mapped drop-off ring runs into the hotel. Move only its three
  // shared mouths with it, preserving the node count and routing order.
  Way *ring=nullptr, *arrival=nullptr, *west=nullptr, *east=nullptr;
  for (auto& w:map.ways) {
    if (w.id==regis::court) ring=&w;
    if (w.id==regis::drive) arrival=&w;
    if (w.id==regis::link) west=&w;
    if (w.id==regis::east) east=&w;
  }
  auto touches=[&](const Way* w,int i) {
    return w && !w->pts.empty() && length(w->pts.back()-ring->pts[i])<.001f;
  };
  if (ring && ring->closed && ring->pts.size()==14 && touches(arrival,0) && touches(west,13) && touches(east,11)
      && length(ring->pts[0]-Vec3{-608.77f,0,57.33f})<.01f) {
    for (int i=0;i<14;++i) ring->pts[i]=regis::courtNode(i);
    arrival->pts.back()=ring->pts[0];
    west->pts.back()=ring->pts[13];
    east->pts.back()=ring->pts[11];
  }
  return map;
}

MapStats mapStats(const MapData& m) {
  MapStats s; bool first = true;
  for (auto& w : m.ways) {
    ++s.ways; s.points += w.pts.size(); s.closed += w.closed;
    ++s.byKind[w.get("pearl")];
    for (auto& p : w.pts) {
      if (first) { s.minX = s.maxX = p.x; s.minZ = s.maxZ = p.z; first = false; }
      s.minX = std::min(s.minX, p.x); s.maxX = std::max(s.maxX, p.x);
      s.minZ = std::min(s.minZ, p.z); s.maxZ = std::max(s.maxZ, p.z);
    }
  }
  return s;
}

std::vector<std::string> validateMap(const MapData& m, size_t maxErrors) {
  std::vector<std::string> e;
  auto bad = [&](const Way& w, const std::string& why) {
    if (e.size() < maxErrors) e.push_back("way " + std::to_string(w.id) + " (" + w.get("pearl") + "): " + why);
  };
  for (auto& w : m.ways) {
    if (w.get("pearl").empty()) bad(w, "no pearl kind");
    if (w.pts.empty()) bad(w, "no points");
    for (auto& p : w.pts) if (!std::isfinite(p.x) || !std::isfinite(p.z) || p.y != 0) { bad(w, "bad point"); break; }
    if (w.closed) {
      if (w.pts.size() < 3) bad(w, "ring < 3 points");
      else if (w.pts.front().x == w.pts.back().x && w.pts.front().z == w.pts.back().z) bad(w, "repeated closing vertex");
    }
    for (size_t i = 1; i < w.pts.size(); ++i)
      if (w.pts[i].x == w.pts[i - 1].x && w.pts[i].z == w.pts[i - 1].z) { bad(w, "duplicate consecutive vertex"); break; }
    std::string k = w.get("pearl");
    if (k == "road") {
      if (w.pts.size() < 2) bad(w, "road with < 2 points");
      if (tagFloat(w, "pearl:width", -1) <= 0 || tagFloat(w, "pearl:lanes", -1) < 1) bad(w, "road without width/lanes");
      std::string o = w.get("oneway");
      if (o == "-1") bad(w, "oneway=-1 not normalised");
    }
    if ((k == "building" || k == "buildingpart" || k == "skyline") &&
        (!w.closed || tagFloat(w, "pearl:height", -1) <= tagFloat(w, "pearl:min_height", 0))) bad(w, "building without ring/height");
    if (k == "land" && !w.closed) bad(w, "land not closed");
  }
  return e;
}

bool pointInRing(const std::vector<Vec3>& r, float x, float z) {
  bool in = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) in = !in;
  }
  return in;
}
bool isLand(const MapData& m, float x, float z) {
  for (auto& w : m.ways) if (w.closed && w.get("pearl") == "land" && pointInRing(w.pts, x, z)) return true;
  return false;
}
float tagFloat(const Way& w, const std::string& key, float fallback) {
  auto t = w.tags.find(key);
  if (t == w.tags.end() || t->second.empty()) return fallback;
  char* e = nullptr; float v = std::strtof(t->second.c_str(), &e);
  return (e == t->second.c_str() || !std::isfinite(v)) ? fallback : v;
}
WayHit nearestWay(const MapData& m, float x, float z, const std::string& kind) {
  WayHit h;
  for (size_t wi = 0; wi < m.ways.size(); ++wi) {
    auto& w = m.ways[wi];
    if (w.pts.size() < 2 || w.get("pearl") != kind) continue;
    size_t n = w.closed ? w.pts.size() : w.pts.size() - 1;
    for (size_t i = 0; i < n; ++i) {
      Vec3 a = w.pts[i], b = w.pts[(i + 1) % w.pts.size()];
      float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
      float t = l2 > 0 ? std::clamp(((x - a.x) * dx + (z - a.z) * dz) / l2, 0.f, 1.f) : 0.f;
      float px = a.x + t * dx, pz = a.z + t * dz, d = std::hypot(px - x, pz - z);
      if (d < h.dist) { h.dist = d; h.way = int(wi); h.seg = int(i); h.p = {px, 0, pz}; h.yaw = std::atan2(dx, -dz); }
    }
  }
  return h;
}
}  // namespace pearl
