// Sealed roundabout lanes (docs/RingAccess.md). Included inside Motion::Impl.
//
// Some mapped two-lane roundabouts give their inside lane no diverging
// connector (Al Safliya by the Pearl entrance clock: lanes 185, 187, 189,
// 4562, 4564, 4566, 4568 and 4570). The lanes and their ring connectors form a
// strongly connected set with no way out. The pilot leaves such a lane by its
// travel transfer (docs/CircleFlow.md); traffic has no transfer, so a car that
// turns in circulates for good, and enough of them keep every entry waiting on
// ringFull or an occupied ring connector. mainNet cannot see this: the sealed
// set is large enough to seed it.
//
// ringTrap marks the sealed sets themselves and every path from which all
// routes end in one. Dead-end spurs and every other outcome stay as they were.
// Traffic draws among the open turns when a fork offers both, and spawns are
// not placed on a trapped path. The pilot, the graph and mainNet are untouched.
mutable std::vector<uint8_t> ringTrap;    // 1: every route from here ends circling a sealed ring
mutable std::vector<uint8_t> ringSealed;  // 1: member of a sealed ring set
bool ringAccessOff = false;               // tests only: the unguarded baseline

void buildRingAccess() const {
  const int n = int(paths.size());
  ringTrap.assign(n, 0); ringSealed.assign(n, 0);
  auto succ = [&](int p, std::vector<int>& o) {
    o.clear();
    if (paths[p].conn) { if (paths[p].to >= 0) o.push_back(paths[p].to); }
    else o = paths[p].nexts;
  };
  // Iterative Tarjan.
  std::vector<int> index(n, -1), low(n, 0), comp(n, -1), st, tmp; std::vector<uint8_t> on(n, 0);
  std::vector<std::pair<int, size_t>> call; std::vector<std::vector<int>> out(n);
  for (int p = 0; p < n; p++) { succ(p, tmp); out[p] = tmp; }
  int counter = 0, comps = 0;
  for (int r = 0; r < n; r++) {
    if (index[r] >= 0) continue;
    call.push_back({r, 0}); index[r] = low[r] = counter++; st.push_back(r); on[r] = 1;
    while (!call.empty()) {
      auto& [p, i] = call.back();
      if (i < out[p].size()) {
        int q = out[p][i++];
        if (index[q] < 0) { index[q] = low[q] = counter++; st.push_back(q); on[q] = 1; call.push_back({q, 0}); }
        else if (on[q]) low[p] = std::min(low[p], index[q]);
        continue;
      }
      if (low[p] == index[p]) {
        int q;
        do { q = st.back(); st.pop_back(); on[q] = 0; comp[q] = comps; } while (q != p);
        comps++;
      }
      int done = p; call.pop_back();
      if (!call.empty()) low[call.back().first] = std::min(low[call.back().first], low[done]);
    }
  }
  // A sealed set: a cycle made only of ring lanes and ring connectors with no
  // successor outside it.
  std::vector<int> size(comps, 0); std::vector<uint8_t> allRing(comps, 1), leaves(comps, 0), selfLoop(comps, 0);
  for (int p = 0; p < n; p++) {
    size[comp[p]]++;
    if (!paths[p].ring) allRing[comp[p]] = 0;
    for (int q : out[p]) { if (comp[q] != comp[p]) leaves[comp[p]] = 1; if (q == p) selfLoop[comp[p]] = 1; }
  }
  auto sealed = [&](int c) { return (size[c] > 1 || selfLoop[c]) && allRing[c] && !leaves[c]; };
  // Open: outside every sealed set and able to reach a dead end or a cycle that
  // is not sealed. Everything else can only end in a sealed set.
  std::vector<std::vector<int>> pred(n);
  for (int p = 0; p < n; p++) for (int q : out[p]) pred[q].push_back(p);
  std::vector<uint8_t> open(n, 0); std::vector<int> stack;
  for (int p = 0; p < n; p++) {
    int c = comp[p];
    if (sealed(c)) { ringSealed[p] = 1; continue; }
    if (out[p].empty() || size[c] > 1 || selfLoop[c]) { open[p] = 1; stack.push_back(p); }
  }
  while (!stack.empty()) {
    int p = stack.back(); stack.pop_back();
    for (int q : pred[p]) if (!open[q] && !ringSealed[q]) { open[q] = 1; stack.push_back(q); }
  }
  for (int p = 0; p < n; p++) ringTrap[p] = !open[p];
}
bool ringTrapped(int p) const {
  if (ringAccessOff || p < 0) return false;
  if (ringTrap.size() != paths.size()) buildRingAccess();
  return ringTrap[p] != 0;
}
// A fork that offers both a trapped and an open turn.
bool ringAccessFork(int path) const {
  if (ringAccessOff || path < 0 || paths[path].conn || paths[path].nexts.size() < 2) return false;
  bool trap = false, open = false;
  for (int c : paths[path].nexts) (ringTrapped(c) ? trap : open) = true;
  return trap && open;
}
// chooseRandom with the trapped turns given no weight: the same single draw
// and the same weights for every open turn.
int chooseOpenRandom(int path) {
  const Path& P_ = paths[path];
  float tot = 0, w[16]; int n = std::min<int>(16, int(P_.nexts.size())), last = -1;
  for (int i = 0; i < n; i++) {
    float t = paths[P_.nexts[i]].turn;
    w[i] = ringTrapped(P_.nexts[i]) ? 0.0f : std::fabs(t) < 0.45f ? 6.0f : (t > 0 ? 2.5f : 2.0f);
    tot += w[i]; if (w[i] > 0) last = i;
  }
  float r = rng.f() * tot;
  for (int i = 0; i < n; i++) { if (w[i] <= 0) continue; r -= w[i]; if (r <= 0) return P_.nexts[i]; }
  return P_.nexts[last >= 0 ? last : n - 1];
}
