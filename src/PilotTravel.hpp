#pragma once
#include <array>

namespace pearl {
// Part of the driver's resettable state. Only actual junction crossings
// enter the history. The route walker can look ahead without consuming it.
struct PilotTravel {
  static constexpr int capacity = 32;
  std::array<int, capacity> turns{};
  int count = 0;
  int inner = -1, outer = -1;  // valid only on the parallel approach
  int detour = 0;  // expires with the history that prompted it

  void diverted() { detour = capacity; }

  void took(int turn) {
    if (detour > 0) --detour;
    if (count < capacity) ++count;
    for (int i = count - 1; i > 0; --i) turns[i] = turns[i - 1];
    turns[0] = turn;
  }
  int age(int turn) const {
    for (int i = 0; i < count; ++i) if (turns[i] == turn) return i;
    return capacity;
  }
};
}  // namespace pearl
