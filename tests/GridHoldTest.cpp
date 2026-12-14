// Grid hold (docs/MergeGrid.md): eligibility geometry and the committed hold, real map.
// "geometry": every pair of approaches into one junction node that the convergence test admits, with the figures it
// uses (end heading difference, end distance, closest centreline approach of the two routes), and a census of how many
// same-node approach pairs it admits against how many it refuses.
// "probe": the committed-hold state rules on the recorded key 2 arrangement (owner, liveness, reused ids, stale pairs).
// Built with -fno-access-control: scenes are placed through Motion's private state.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wsubobject-linkage"
#endif
#include "Motion.cpp"
#include <cstdio>
#include <string>

namespace {
using namespace pearl;
using Sim = Motion::Impl;
}  // namespace

int main(int argc, char** argv) {
  Motion m;
  m.init(loadMap("assets/pearl.map"));
  Sim& s = *m.m;
  const std::string mode = argc > 1 ? argv[1] : "geometry";
  if (mode == "geometry") {
    // Every junction node with two or more approach lanes: convergent or not, and the lane pairs that make it so.
    std::vector<int> nodes;
    for (const auto& p : s.paths) if (p.conn && std::find(nodes.begin(), nodes.end(), p.node) == nodes.end()) nodes.push_back(p.node);
    int convergent = 0;
    for (int n : nodes) {
      const bool v = s.mergeGridConvergent(n);
      convergent += v;
      if (!v && n != s.paths[6583].node) continue;
      std::vector<int> lanes;
      for (const auto& p : s.paths) if (p.conn && p.node == n && std::find(lanes.begin(), lanes.end(), p.from) == lanes.end()) lanes.push_back(p.from);
      const V2 at = sampleAt(s.paths[lanes[0]], s.paths[lanes[0]].len).p;
      std::printf("node %d (%.0f,%.0f) convergent %d lanes %zu\n", n, at.x, at.z, int(v), lanes.size());
      for (size_t i = 0; i < lanes.size(); ++i)
        for (size_t j = i + 1; j < lanes.size(); ++j) {
          const Sim::MergeGridShape g = s.mergeGridShape(lanes[i], lanes[j]);
          if (g.beside) std::printf("  lane %d (edge %d) vs %d (edge %d): angle %.1f deg ends %.2f m spacing %.2f m crosses %d\n", lanes[i],
                                    s.paths[lanes[i]].edge, lanes[j], s.paths[lanes[j]].edge, g.angle * 57.2958f, g.ends, g.spacing, int(g.crosses));
        }
    }
    std::printf("census: %zu junction nodes, %d convergent\n", nodes.size(), convergent);
    return s.mergeGridConvergent(s.paths[6583].node) ? 0 : 1;
  }
  return 2;
}
