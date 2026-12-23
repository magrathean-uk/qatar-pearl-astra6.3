// Traffic glass tags (included by Vehicles.cpp inside pearl::vehicles' anonymous namespace, after VehiclesVan.inl).
// Portable C++23. Marks the clear near-trim glass of every style except the LC300 so TrafficGlass.metal.h can draw
// an analytic cabin behind it. Geometry is untouched; only the UVs of the clear panes change. See docs/TrafficGlass.md.

// Pane of one triangle from its centroid and face normal, using the shared cabin table.
int tgPane(const Spec& S, Vec3 c, Vec3 n) {
  const float* k = traffic::kCabins[S.style % kCarStyles];
  const float zH = k[4], zR0 = k[5], zB = k[7];
  if (S.kind == 2) {   // shuttle: side panes are flat flanks, the screen and rear glass face along z
    if (std::fabs(n.x) > 0.6f) return c.z < zB ? 1 : 2;
    return c.z < 0 ? 0 : 3;
  }
  if (c.z < zH) return 0;
  if (c.z > zR0) return 3;
  return c.z < zB ? 1 : 2;
}

// Tag clear windows in a near trim mesh, before tintGlass. Returns the number of tagged vertices.
size_t tagTrafficGlass(Mesh& m, const Spec& S) {
  if (S.style % kCarStyles == 1) return 0;   // the LC300 keeps PassengerGlass
  auto clear = [&](const Vertex& v) {
    if (v.mat != Glass) return false;
    auto same = [](Color a, Color b) { return std::fabs(a.x - b.x) < 1e-5f && std::fabs(a.y - b.y) < 1e-5f && std::fabs(a.z - b.z) < 1e-5f; };
    return same(v.c, kGlass) || (S.kind == 2 && same(v.c, kVanSideGlass));
  };
  const size_t nt = m.i.size() / 3;
  std::vector<int> pane(nt, -1), parent(nt);
  std::vector<float> area(nt, 0.f);
  for (size_t t = 0; t < nt; t++) {
    parent[t] = int(t);
    const Vertex &a = m.v[m.i[3 * t]], &b = m.v[m.i[3 * t + 1]], &c = m.v[m.i[3 * t + 2]];
    if (!clear(a) || !clear(b) || !clear(c)) continue;
    Vec3 n = cross(b.p - a.p, c.p - a.p);
    if (length(n) < 1e-10f) continue;
    pane[t] = tgPane(S, (a.p + b.p + c.p) / 3.f, unit(n));
    area[t] = length(n);
  }
  // Openings: clear triangles joined through shared corner positions (1 mm grid). One pane per opening, taken from its
  // largest triangle, so a curved screen or wrapped backlight never splits between two slots.
  std::function<int(int)> find = [&](int x) { while (parent[x] != x) x = parent[x] = parent[parent[x]]; return x; };
  std::unordered_map<uint64_t, int> seen;
  for (size_t t = 0; t < nt; t++) {
    if (pane[t] < 0) continue;
    for (int j = 0; j < 3; j++) {
      Vec3 p = m.v[m.i[3 * t + j]].p;
      uint64_t key = (uint64_t(uint32_t(std::lround(p.x * 1000) + 100000)) * 1000003ull ^ uint64_t(uint32_t(std::lround(p.y * 1000) + 100000))) * 1000003ull ^
                     uint64_t(uint32_t(std::lround(p.z * 1000) + 100000));
      auto [it, fresh] = seen.emplace(key, int(t));
      if (!fresh) { int x = find(int(t)), y = find(it->second); if (x != y) parent[x] = y; }
    }
  }
  std::unordered_map<int, std::pair<float, int>> major;
  for (size_t t = 0; t < nt; t++) {
    if (pane[t] < 0) continue;
    auto [it, fresh] = major.emplace(find(int(t)), std::pair<float, int>{area[t], pane[t]});
    if (!fresh && area[t] > it->second.first) it->second = {area[t], pane[t]};
  }
  for (size_t t = 0; t < nt; t++) if (pane[t] >= 0) pane[t] = major[find(int(t))].second;
  struct Box { float u0 = 1e9f, u1 = -1e9f, v0 = 1e9f, v1 = -1e9f; };
  std::unordered_map<int, Box> boxes;
  auto across = [](int p, Vec3 q) { return p == 1 || p == 2 ? q.z : q.x; };
  for (size_t t = 0; t < nt; t++) {
    if (pane[t] < 0) continue;
    Box& b = boxes[find(int(t))];
    for (int j = 0; j < 3; j++) {
      Vec3 q = m.v[m.i[3 * t + j]].p;
      b.u0 = std::min(b.u0, across(pane[t], q)); b.u1 = std::max(b.u1, across(pane[t], q));
      b.v0 = std::min(b.v0, q.y); b.v1 = std::max(b.v1, q.y);
    }
  }
  // Loft and fan vertices are per primitive, but give a shared vertex a single value just in case.
  std::vector<char> done(m.v.size(), 0);
  size_t tagged = 0;
  const float base = traffic::kTagBase + 8.f * float(S.style % kCarStyles);
  for (size_t t = 0; t < nt; t++) {
    if (pane[t] < 0) continue;
    const Box& b = boxes[find(int(t))];
    for (int j = 0; j < 3; j++) {
      uint32_t id = m.i[3 * t + j];
      if (done[id]) continue;
      done[id] = 1; tagged++;
      Vertex& v = m.v[id];
      float u = clampf((across(pane[t], v.p) - b.u0) / std::max(1e-4f, b.u1 - b.u0), 0.f, 1.f);
      v.u = base + 2.f * float(pane[t]) + u;
      v.v = clampf((b.v1 - v.p.y) / std::max(1e-4f, b.v1 - b.v0), 0.f, 1.f);
    }
  }
  return tagged;
}
